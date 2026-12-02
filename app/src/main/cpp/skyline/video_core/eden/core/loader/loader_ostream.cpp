#include <ostream>
#include "core/loader/loader.h"

namespace Loader {
std::ostream& operator<<(std::ostream& os, ResultStatus status) {
    return os << static_cast<int>(status);
}
}
