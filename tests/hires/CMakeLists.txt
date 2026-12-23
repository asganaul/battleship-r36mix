# Headless unit tests of the texture pack decode queue (port/hires/HiResDecodeQueue.cpp): no ROM, no window, no pack.
# One command: cmake --build <build> --target run_hires_tests
find_package(Threads REQUIRED)
add_executable(hires_tests EXCLUDE_FROM_ALL
    test_decode_queue.cpp
    ${CMAKE_SOURCE_DIR}/port/hires/HiResDecodeQueue.cpp
)
target_include_directories(hires_tests PRIVATE ${CMAKE_SOURCE_DIR}/port)
target_link_libraries(hires_tests PRIVATE Threads::Threads)
set_target_properties(hires_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

add_custom_target(run_hires_tests
    COMMAND hires_tests
    DEPENDS hires_tests
    COMMENT "Running the texture pack decode queue unit tests"
)
