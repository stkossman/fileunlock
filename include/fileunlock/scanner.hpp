#pragma once

#include <chrono>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <ratio>
#include <string>
#include <system_error>
#include <vector>

namespace fileunlock {

using ProcessCreationTime =
    std::chrono::sys_time<std::chrono::duration<std::int64_t, std::ratio<1, 10'000'000>>>;

struct ProcessIdentity {
    std::uint32_t pid;
    ProcessCreationTime creation_time;

    bool operator==(const ProcessIdentity&) const = default;
};

enum class ApplicationType {
    unknown,
    main_window,
    other_window,
    service,
    explorer,
    console,
    critical,
};

struct ProcessInfo {
    ProcessIdentity identity;
    std::wstring display_name;
    std::optional<std::wstring> service_short_name;
    ApplicationType application_type;
    bool restartable;
};

enum class ScanErrorKind {
    empty_path,
    missing_file,
    directory,
    unsupported_path,
    filesystem_error,
    restart_manager_error,
};

enum class ScanOperation {
    validate_path,
    make_absolute,
    get_file_attributes,
    start_session,
    register_file,
    get_process_list,
    end_session,
};

struct ScanError {
    ScanErrorKind kind;
    ScanOperation operation;
    std::error_code native_error;
};

[[nodiscard]] std::expected<std::vector<ProcessInfo>, ScanError>
scan_file(const std::filesystem::path& path);

} // namespace fileunlock
