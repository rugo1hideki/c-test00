include(FetchContent)

# GoogleTest is downloaded once into build_host/_deps (needs internet on the
# first configure). It is used only for host tests, never for the firmware.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

set(CORE_DIR    ${PROJECT_SOURCE_DIR}/firmware/Core)
set(DRIVERS_DIR ${PROJECT_SOURCE_DIR}/firmware/Drivers)

# Warning-clean is required for our own code. GoogleTest headers are SYSTEM
# includes, so their warnings do not leak into -Werror.
set(RING_WARNINGS -Wall -Wextra -Wpedantic -Werror)

function(add_ring_test name)
    add_executable(test_${name} ${ARGN})
    target_include_directories(test_${name} PRIVATE ${CORE_DIR} ${DRIVERS_DIR})
    target_compile_options(test_${name} PRIVATE ${RING_WARNINGS})
endfunction()

# Existing plain-C logic tests (self-contained assert-based executables).
add_ring_test(ring_input test_ring_input.c ${CORE_DIR}/ring_input.c)
add_ring_test(ring_rep   test_ring_rep.c   ${CORE_DIR}/ring_rep.c)
add_ring_test(ring_game  test_ring_game.c  ${CORE_DIR}/ring_game.c)
add_ring_test(ssd1306    test_ssd1306.c    ${DRIVERS_DIR}/ssd1306.c)

foreach(c_test ring_input ring_rep ring_game ssd1306)
    add_test(NAME ${c_test} COMMAND test_${c_test})
endforeach()

# C++20 logic modules with GoogleTest: every TEST(...) becomes a CTest case.
add_ring_test(ring_queue test_ring_queue.cpp)
target_compile_options(test_ring_queue PRIVATE -Wconversion)
target_link_libraries(test_ring_queue PRIVATE GTest::gtest_main)
gtest_discover_tests(test_ring_queue)

# ring_motion.cpp is the real firmware module (also linked into firmware.elf).
add_ring_test(ring_motion test_ring_motion.cpp ${CORE_DIR}/ring_motion.cpp)
target_compile_options(test_ring_motion PRIVATE -Wconversion)
target_link_libraries(test_ring_motion PRIVATE GTest::gtest_main)
gtest_discover_tests(test_ring_motion)
