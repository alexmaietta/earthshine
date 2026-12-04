#include "earthshine/embedded_data.h"

#include <cstddef>

extern "C" {
extern const unsigned char earthshine_spring2008_data[];
extern const std::size_t earthshine_spring2008_data_size;
}

namespace earthshine::detail {

std::string_view EmbeddedSpring2008Text() {
    return {reinterpret_cast<const char*>(earthshine_spring2008_data),
            earthshine_spring2008_data_size};
}

} // namespace earthshine::detail
