#include "fileunlock/scanner.hpp"
#include "windows_test_support.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <utility>

namespace {

namespace fs = std::filesystem;
using namespace fileunlock;
using namespace fileunlock::test;

class TemporaryDirectory {
public:
    TemporaryDirectory()
        : path_(fs::current_path() / (L"fileunlock-test-" + std::to_wstring(GetCurrentProcessId()) +
                                     L"-" + std::to_wstring(GetTickCount64()))) {
        require(fs::create_directory(path_), "Test directory already exists.");
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    ~TemporaryDirectory() {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

void create_test_file(const fs::path& path) {
    std::ofstream output{path};
    output << "FileUnlock test file\n";
    output.close();
    require(output.good(), "Could not write the test file.");
}

std::vector<ProcessInfo> scan(const fs::path& path) {
    auto result = scan_file(path);
    if (!result) {
        const auto& [kind, operation, native_error] = result.error();
        std::cerr << "Scan error kind " << static_cast<int>(kind) << ", operation "
                  << static_cast<int>(operation) << ", native error " << native_error.value()
                  << " (" << native_error.message() << ")\n";
        throw std::runtime_error("Expected scan to succeed.");
    }
    return std::move(*result);
}

void expect_error(const fs::path& path, ScanErrorKind kind, ScanOperation operation,
                  const std::error_code& native_error = {}) {
    const auto result = scan_file(path);
    require(!result, "Expected scan to fail.");
    require(result.error().kind == kind, "Unexpected scan error kind.");
    require(result.error().operation == operation, "Unexpected failed scan operation.");
    require(result.error().native_error == native_error, "Unexpected native error code.");
}

void test_paths() {
    const TemporaryDirectory directory;
    const auto file = directory.path() / L"file unlock \u03A9.txt";
    create_test_file(file);

    expect_error({}, ScanErrorKind::empty_path, ScanOperation::validate_path);
    expect_error(directory.path() / L"missing.txt", ScanErrorKind::missing_file,
                 ScanOperation::get_file_attributes, {ERROR_FILE_NOT_FOUND, std::system_category()});
    expect_error(directory.path(), ScanErrorKind::directory, ScanOperation::validate_path);
    expect_error(file.native() + L":stream", ScanErrorKind::unsupported_path,
                 ScanOperation::validate_path);
    expect_error(L"\\\\?\\" + file.native(), ScanErrorKind::unsupported_path,
                 ScanOperation::validate_path);

    require(scan(file).empty(), "Expected the unused file to have no reported processes.");
    const auto relative = directory.path().filename() / file.filename();
    require(scan(relative).empty(), "Expected the relative path to the unused file to scan empty.");

    // Exceed the Restart Manager limit of 64 simultaneous sessions to detect leaked sessions.
    for (int scan_number = 0; scan_number < 65; ++scan_number) {
        scan(file);
    }
}

UniqueHandle create_event(const std::wstring& name, bool manual_reset) {
    UniqueHandle event{CreateEventW(nullptr, manual_reset, FALSE, name.c_str())};
    if (!event) {
        throw_win32_error("CreateEventW");
    }
    require(GetLastError() != ERROR_ALREADY_EXISTS, "Test event already exists.");
    return event;
}

class FileHolder {
public:
    FileHolder(const fs::path& executable, const fs::path& file, const std::wstring& event_prefix)
        : ready_(create_event(event_prefix + L"-ready", false)),
          release_(create_event(event_prefix + L"-release", true)),
          stop_(create_event(event_prefix + L"-stop", true)) {
        auto command = L"\"" + executable.native() + L"\" \"" + file.native() + L"\" " +
                       event_prefix + L"-ready " + event_prefix + L"-release " + event_prefix + L"-stop";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                            nullptr, &startup, &process)) {
            throw_win32_error("CreateProcessW");
        }
        const UniqueHandle thread{process.hThread};
        process_.reset(process.hProcess);
        pid_ = process.dwProcessId;
    }

    ~FileHolder() {
        SetEvent(stop_.get());
        WaitForSingleObject(process_.get(), event_timeout_ms);
    }

    void wait_for_ready() const {
        const HANDLE handles[]{process_.get(), ready_.get()};
        const DWORD wait = WaitForMultipleObjects(2, handles, FALSE, event_timeout_ms);
        if (wait == WAIT_FAILED) {
            throw_win32_error("WaitForMultipleObjects");
        }
        require(wait != WAIT_OBJECT_0, "The file holder exited before signaling readiness.");
        require(wait == WAIT_OBJECT_0 + 1, "Timed out waiting for the file holder.");
    }

    void release_file() const {
        signal_event(release_.get());
        wait_for_ready();
    }

    void finish() const {
        signal_event(stop_.get());
        const DWORD wait = WaitForSingleObject(process_.get(), event_timeout_ms);
        if (wait == WAIT_FAILED) {
            throw_win32_error("WaitForSingleObject");
        }
        require(wait == WAIT_OBJECT_0, "Timed out waiting for the file holder to exit.");
        DWORD exit_code = 0;
        if (!GetExitCodeProcess(process_.get(), &exit_code)) {
            throw_win32_error("GetExitCodeProcess");
        }
        require(exit_code == EXIT_SUCCESS, "The file holder returned an error.");
    }

    ProcessIdentity identity() const {
        FILETIME creation{}, exit{}, kernel{}, user{};
        if (!GetProcessTimes(process_.get(), &creation, &exit, &kernel, &user)) {
            throw_win32_error("GetProcessTimes");
        }
        SYSTEMTIME utc{};
        if (!FileTimeToSystemTime(&creation, &utc)) {
            throw_win32_error("FileTimeToSystemTime");
        }
        using namespace std::chrono;
        constexpr std::uint64_t ticks_per_millisecond = 10'000;
        const auto ticks = (static_cast<std::uint64_t>(creation.dwHighDateTime) << 32) |
                           creation.dwLowDateTime;
        const auto fraction = ProcessCreationTime::duration{ticks % ticks_per_millisecond};
        const auto day = sys_days{year{utc.wYear} / utc.wMonth / utc.wDay};
        return {pid_, day + hours{utc.wHour} + minutes{utc.wMinute} + seconds{utc.wSecond} +
                          milliseconds{utc.wMilliseconds} + fraction};
    }

private:
    UniqueHandle ready_;
    UniqueHandle release_;
    UniqueHandle stop_;
    UniqueHandle process_;
    DWORD pid_{};
};

void test_process(const fs::path& helper) {
    const TemporaryDirectory directory;
    const auto file = directory.path() / L"held file \u03A9.txt";
    create_test_file(file);

    const FileHolder holder{helper, file, L"Local\\" + directory.path().filename().native()};
    holder.wait_for_ready();
    const auto identity = holder.identity();
    const auto processes = scan(file);
    require(std::ranges::find(processes, identity, &ProcessInfo::identity) != processes.end(),
            "Restart Manager did not report the file holder's PID and creation time.");

    holder.release_file();
    const auto after_release = scan(file);
    require(std::ranges::none_of(after_release, [identity](const ProcessInfo& process) {
                return process.identity.pid == identity.pid;
            }),
            "Restart Manager still reported the helper after it released the file.");
    holder.finish();
}

} // namespace

int wmain(int argc, wchar_t* argv[]) {
    try {
        if (argc == 2 && std::wstring_view{argv[1]} == L"paths") {
            test_paths();
        } else if (argc == 3 && std::wstring_view{argv[1]} == L"process") {
            test_process(argv[2]);
        } else {
            throw std::runtime_error("Expected 'paths' or 'process' with the helper executable.");
        }
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
