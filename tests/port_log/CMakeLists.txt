# Headless unit tests of the ssb64.log writer (port/port_log.c, port/port_log_writer.cpp): no ROM, no window.
# The stalled disk is a full POSIX pipe, so the target does not exist on Windows.
# One command: cmake --build <build> --target run_port_log_tests
if (UNIX)
    find_package(Threads REQUIRED)
    add_executable(port_log_tests EXCLUDE_FROM_ALL
        test_port_log.cpp
        ${CMAKE_SOURCE_DIR}/port/port_log.c
        ${CMAKE_SOURCE_DIR}/port/port_log_writer.cpp
    )
    target_include_directories(port_log_tests PRIVATE ${CMAKE_SOURCE_DIR}/port)
    target_link_libraries(port_log_tests PRIVATE Threads::Threads)
    set_target_properties(port_log_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

    add_custom_target(run_port_log_tests
        COMMAND port_log_tests
        DEPENDS port_log_tests
        COMMENT "Running the log writer unit tests"
    )
endif()
