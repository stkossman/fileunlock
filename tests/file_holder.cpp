#include "windows_test_support.hpp"

#include <cstdlib>
#include <iostream>

namespace {

using namespace fileunlock::test;

UniqueHandle open_event(const wchar_t* name, DWORD access) {
    UniqueHandle event{OpenEventW(access, FALSE, name)};
    if (!event) {
        throw_win32_error("OpenEventW");
    }
    return event;
}

void hold_file(const wchar_t* path, HANDLE ready, HANDLE release, HANDLE stop) {
    {
        const HANDLE file_handle =
            CreateFileW(path, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file_handle == INVALID_HANDLE_VALUE) {
            throw_win32_error("CreateFileW");
        }
        const UniqueHandle file{file_handle};
        signal_event(ready);

        const HANDLE events[]{release, stop};
        const DWORD wait = WaitForMultipleObjects(2, events, FALSE, event_timeout_ms);
        if (wait == WAIT_OBJECT_0 + 1) {
            return;
        }
        if (wait == WAIT_FAILED) {
            throw_win32_error("WaitForMultipleObjects");
        }
        require(wait == WAIT_OBJECT_0, "Timed out waiting to release the file.");
    }

    signal_event(ready);
    const DWORD wait = WaitForSingleObject(stop, event_timeout_ms);
    if (wait == WAIT_FAILED) {
        throw_win32_error("WaitForSingleObject");
    }
    require(wait == WAIT_OBJECT_0, "Timed out waiting to exit.");
}

} // namespace

int wmain(int argc, wchar_t* argv[]) {
    try {
        require(argc == 5, "Expected a file path and three event names.");
        const auto ready = open_event(argv[2], EVENT_MODIFY_STATE);
        const auto release = open_event(argv[3], SYNCHRONIZE);
        const auto stop = open_event(argv[4], SYNCHRONIZE);
        hold_file(argv[1], ready.get(), release.get(), stop.get());
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "File holder: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
