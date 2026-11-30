#pragma once

#include <Windows.h>

#include <memory>
#include <stdexcept>
#include <system_error>

namespace fileunlock::test {

inline constexpr DWORD event_timeout_ms = 30'000;

struct CloseHandleDeleter {
    void operator()(HANDLE handle) const noexcept {
        CloseHandle(handle);
    }
};

using UniqueHandle = std::unique_ptr<void, CloseHandleDeleter>;

[[noreturn]] inline void throw_win32_error(const char* operation) {
    const auto code = static_cast<int>(GetLastError());
    throw std::system_error(code, std::system_category(), operation);
}

inline void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

inline void signal_event(HANDLE event) {
    if (!SetEvent(event)) {
        throw_win32_error("SetEvent");
    }
}

} // namespace fileunlock::test
