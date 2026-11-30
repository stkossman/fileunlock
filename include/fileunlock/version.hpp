#pragma once

#include <string_view>

namespace fileunlock {

[[nodiscard]] std::string_view version() noexcept;

} // namespace fileunlock
