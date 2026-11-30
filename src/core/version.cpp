#include "fileunlock/version.hpp"

namespace fileunlock {

std::string_view version() noexcept {
    return FILEUNLOCK_VERSION;
}

} // namespace fileunlock
