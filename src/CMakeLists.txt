configure_file("${CMAKE_CURRENT_SOURCE_DIR}/earthshine/version.h.in"
               "${PROJECT_BINARY_DIR}/include/earthshine/version.h" @ONLY)

set(EARTHSHINE_SPRING2008_DATA "${PROJECT_SOURCE_DIR}/data/earthshine_spring.txt")
set(EARTHSHINE_SPRING2008_SOURCE "${PROJECT_BINARY_DIR}/generated/spring2008_data.cpp")
set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS "${EARTHSHINE_SPRING2008_DATA}")
file(READ "${EARTHSHINE_SPRING2008_DATA}" spring2008_bytes HEX)
string(LENGTH "${spring2008_bytes}" spring2008_hex_length)
math(EXPR spring2008_size "${spring2008_hex_length} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," spring2008_bytes "${spring2008_bytes}")
string(REGEX REPLACE "((0x[0-9a-f][0-9a-f],){32})" "\\1\n" spring2008_bytes
                     "${spring2008_bytes}")
file(
    CONFIGURE
    OUTPUT "${EARTHSHINE_SPRING2008_SOURCE}"
    CONTENT
        "#include <cstddef>

extern \"C\" {
extern const unsigned char earthshine_spring2008_data[];
extern const std::size_t earthshine_spring2008_data_size;
const unsigned char earthshine_spring2008_data[] = {
${spring2008_bytes}0x00
};
const std::size_t earthshine_spring2008_data_size = ${spring2008_size};
}
"
    @ONLY)

add_library(
    earthshine STATIC
    earthshine/dataset.cpp
    earthshine/embedded_data.cpp
    earthshine/geometry.cpp
    earthshine/integrate.cpp
    earthshine/land_fraction.cpp
    earthshine/model.cpp
    earthshine/phase.cpp
    "${EARTHSHINE_SPRING2008_SOURCE}")
add_library(earthshine::earthshine ALIAS earthshine)
target_include_directories(earthshine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
                                             "${PROJECT_BINARY_DIR}/include")
target_compile_features(earthshine PUBLIC cxx_std_17)
target_link_libraries(earthshine PRIVATE earthshine_warnings)
set_target_properties(earthshine PROPERTIES POSITION_INDEPENDENT_CODE ON)
