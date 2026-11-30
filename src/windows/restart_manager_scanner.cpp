#include "fileunlock/scanner.hpp"

#include <Windows.h>
#include <restartmanager.h>

#include <utility>

namespace fileunlock {
namespace {

constexpr int max_list_retries = 4;
constexpr UINT max_process_count = 4096;

std::error_code windows_error(DWORD code) {
    return {static_cast<int>(code), std::system_category()};
}

std::unexpected<ScanError> restart_manager_error(ScanOperation operation, DWORD code) {
    return std::unexpected(ScanError{ScanErrorKind::restart_manager_error, operation,
                                     windows_error(code)});
}

std::expected<std::filesystem::path, ScanError> validate_path(const std::filesystem::path& path) {
    if (path.empty()) {
        return std::unexpected(ScanError{ScanErrorKind::empty_path, ScanOperation::validate_path, {}});
    }

    const auto unsupported = std::unexpected(
        ScanError{ScanErrorKind::unsupported_path, ScanOperation::validate_path, {}});
    const auto root_name = path.root_name().native();
    if (path.native().find(L'\0') != std::wstring::npos ||
        (!root_name.empty() && (root_name.size() != 2 || root_name[1] != L':')) ||
        path.native().find(L':', root_name.size()) != std::wstring::npos) {
        return unsupported;
    }

    std::error_code error;
    auto absolute = path.is_absolute() ? path : std::filesystem::absolute(path, error);
    if (error) {
        return std::unexpected(ScanError{ScanErrorKind::filesystem_error,
                                         ScanOperation::make_absolute, error});
    }
    absolute.make_preferred();
    const auto absolute_root_name = absolute.root_name().native();
    if (absolute_root_name.size() != 2 || absolute_root_name[1] != L':' ||
        GetDriveTypeW(absolute.root_path().c_str()) == DRIVE_REMOTE) {
        return unsupported;
    }

    const DWORD attributes = GetFileAttributesW(absolute.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        const auto kind = code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND
                              ? ScanErrorKind::missing_file
                              : ScanErrorKind::filesystem_error;
        return std::unexpected(
            ScanError{kind, ScanOperation::get_file_attributes, windows_error(code)});
    }
    if (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DEVICE)) {
        return unsupported;
    }
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
        return std::unexpected(
            ScanError{ScanErrorKind::directory, ScanOperation::validate_path, {}});
    }
    return absolute;
}

class RestartManagerSession {
public:
    explicit RestartManagerSession(DWORD handle) noexcept : handle_(handle) {}

    RestartManagerSession(const RestartManagerSession&) = delete;
    RestartManagerSession& operator=(const RestartManagerSession&) = delete;

    ~RestartManagerSession() { close(); }

    DWORD close() noexcept {
        const auto handle = std::exchange(handle_, std::nullopt);
        return handle ? RmEndSession(*handle) : ERROR_SUCCESS;
    }

private:
    std::optional<DWORD> handle_;
};

ApplicationType application_type(RM_APP_TYPE type) {
    switch (type) {
    case RmMainWindow:
        return ApplicationType::main_window;
    case RmOtherWindow:
        return ApplicationType::other_window;
    case RmService:
        return ApplicationType::service;
    case RmExplorer:
        return ApplicationType::explorer;
    case RmConsole:
        return ApplicationType::console;
    case RmCritical:
        return ApplicationType::critical;
    default:
        return ApplicationType::unknown;
    }
}

ProcessCreationTime creation_time(FILETIME time) {
    using namespace std::chrono;
    constexpr auto windows_epoch = sys_days{year{1601} / January / 1};
    const auto ticks = (static_cast<std::uint64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
    return windows_epoch + ProcessCreationTime::duration{static_cast<std::int64_t>(ticks)};
}

ProcessInfo process_info(const RM_PROCESS_INFO& native) {
    ProcessInfo process{
        {native.Process.dwProcessId, creation_time(native.Process.ProcessStartTime)},
        native.strAppName,
        std::nullopt,
        application_type(native.ApplicationType),
        native.bRestartable != FALSE,
    };
    if (native.ApplicationType == RmService && native.strServiceShortName[0] != L'\0') {
        process.service_short_name.emplace(native.strServiceShortName);
    }
    return process;
}

std::expected<std::vector<ProcessInfo>, ScanError> get_process_list(DWORD handle) {
    std::vector<RM_PROCESS_INFO> buffer;
    UINT needed = 0;
    UINT count = 0;
    DWORD reboot_reasons = 0;
    DWORD code = RmGetList(handle, &needed, &count, nullptr, &reboot_reasons);
    for (int retry = 0;
         retry < max_list_retries && code == ERROR_MORE_DATA && needed != 0 &&
         needed <= max_process_count;
         ++retry) {
        if (needed > buffer.size()) {
            buffer.resize(needed);
        }
        count = static_cast<UINT>(buffer.size());
        code = RmGetList(handle, &needed, &count, buffer.data(), &reboot_reasons);
    }
    if (code != ERROR_SUCCESS) {
        return restart_manager_error(ScanOperation::get_process_list, code);
    }

    std::vector<ProcessInfo> processes;
    processes.reserve(count);
    for (UINT index = 0; index < count; ++index) {
        processes.push_back(process_info(buffer[index]));
    }
    return processes;
}

} // namespace

std::expected<std::vector<ProcessInfo>, ScanError> scan_file(const std::filesystem::path& path) {
    const auto absolute = validate_path(path);
    if (!absolute) {
        return std::unexpected(absolute.error());
    }

    DWORD handle = 0;
    WCHAR session_key[CCH_RM_SESSION_KEY + 1]{};
    const DWORD start_code = RmStartSession(&handle, 0, session_key);
    if (start_code != ERROR_SUCCESS) {
        return restart_manager_error(ScanOperation::start_session, start_code);
    }
    RestartManagerSession session{handle};

    LPCWSTR filenames[]{absolute->c_str()};
    const DWORD register_code = RmRegisterResources(handle, 1, filenames, 0, nullptr, 0, nullptr);
    if (register_code != ERROR_SUCCESS) {
        return restart_manager_error(ScanOperation::register_file, register_code);
    }

    auto processes = get_process_list(handle);
    const DWORD close_code = session.close();
    if (processes && close_code != ERROR_SUCCESS) {
        return restart_manager_error(ScanOperation::end_session, close_code);
    }
    return processes;
}

} // namespace fileunlock
