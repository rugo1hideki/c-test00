cmake_minimum_required(VERSION 3.20)
project(RingConController C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Cross-compiling with cmake/arm-none-eabi-toolchain.cmake builds the firmware.
# A plain host configure builds the C/C++ logic tests (CTest + GoogleTest).
if(CMAKE_CROSSCOMPILING)
    set(MCU_FLAGS
        -mcpu=cortex-m3
        -mthumb
        -mfloat-abi=soft
    )

    add_executable(firmware.elf
        firmware/Core/main.c
        firmware/Core/ring_input.cpp
        firmware/Core/ring_rep.cpp
        firmware/Core/ring_game.cpp
        firmware/Core/ring_motion.cpp
        firmware/Core/ring_history.cpp
        firmware/Drivers/stm32f103_hal_bare.c
        firmware/Drivers/i2c1.c
        firmware/Drivers/ssd1306.c
        firmware/Drivers/mpu6050.c
        startup_stm32f103xb.s
    )

    target_include_directories(firmware.elf PRIVATE
        firmware/Core
        firmware/Drivers
    )

    target_compile_options(firmware.elf PRIVATE
        ${MCU_FLAGS}
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -ffreestanding
        -ffunction-sections
        -fdata-sections
        -Og
        -g3
        # C++ is only used for pure logic: no exceptions, RTTI or hidden
        # runtime tables, so the firmware still links with -nostdlib.
        $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-unwind-tables>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-asynchronous-unwind-tables>
    )

    target_link_options(firmware.elf PRIVATE
        ${MCU_FLAGS}
        -T${CMAKE_SOURCE_DIR}/linker.ld
        -nostdlib
        -Wl,--gc-sections
        -Wl,-Map=${CMAKE_BINARY_DIR}/firmware.map
    )

    add_custom_command(TARGET firmware.elf POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:firmware.elf> ${CMAKE_BINARY_DIR}/firmware.bin
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:firmware.elf> ${CMAKE_BINARY_DIR}/firmware.hex
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:firmware.elf>
        COMMENT "Generated firmware.bin / firmware.hex and printed section sizes"
    )
else()
    enable_testing()
    # Optional sanitizer build for host tests: cmake -DRING_SANITIZE=ON ...
    option(RING_SANITIZE "Build host tests with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
    if(RING_SANITIZE)
        add_compile_options(
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-sanitize-recover=all
        )
        add_link_options(-fsanitize=address,undefined)
    endif()
    add_subdirectory(tests)
endif()
