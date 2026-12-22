project(unicode_and_endianness LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ASSETS_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/assets")
set(ASSETS_LINK "${CMAKE_CURRENT_BINARY_DIR}/assets")
file (CREATE_LINK ${ASSETS_DIR} ${ASSETS_LINK} SYMBOLIC)

set(CXX_WARNINGS "-Wall" "-Wextra" "-Wconversion" "-Wnrvo" "-Werror")

add_executable(little_endian
    "source/little_endian.cpp")
target_include_directories(little_endian
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_compile_options(little_endian
    PRIVATE ${CXX_WARNINGS})
target_link_libraries(little_endian
    PRIVATE impatterns)

add_executable(big_endian
    "source/big_endian.cpp")
target_include_directories(big_endian
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_compile_options(big_endian
    PRIVATE ${CXX_WARNINGS})
target_link_libraries(big_endian
    PRIVATE impatterns)

add_executable(byte_order_mark
    "source/byte_order_mark.cpp")
target_include_directories(byte_order_mark
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_compile_options(byte_order_mark
    PRIVATE ${CXX_WARNINGS})
target_link_libraries(byte_order_mark
    PRIVATE impatterns)

add_executable(make_samples
    "source/make_samples.cpp")
target_include_directories(make_samples
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_compile_options(make_samples
    PRIVATE ${CXX_WARNINGS})