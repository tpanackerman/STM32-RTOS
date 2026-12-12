cmake_minimum_required(VERSION 3.16)

option(BUILD_HOST_SIM "Build the native Linux simulation" OFF)

if(BUILD_HOST_SIM)
    project(stm32_rtos LANGUAGES CXX)
    set(app_target host_sim)
    add_executable(host_sim src/main.cpp)
    target_compile_definitions(host_sim PRIVATE BUILD_HOST_SIM=1)
    find_package(Threads REQUIRED)
    target_link_libraries(host_sim PRIVATE Threads::Threads)

    enable_testing()
    add_test(NAME host_sim_smoke COMMAND host_sim --smoke)

    add_executable(moving_average_test tests/moving_average_test.cpp)
    target_include_directories(moving_average_test PRIVATE src)
    target_compile_features(moving_average_test PRIVATE cxx_std_17)
    target_compile_options(moving_average_test PRIVATE -Wall -Wextra)
    add_test(NAME moving_average_filter COMMAND moving_average_test)
else()
    if("${CMAKE_TOOLCHAIN_FILE}" STREQUAL "")
        set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake")
    endif()
    project(stm32_rtos LANGUAGES C CXX)
    set(app_target firmware)
    add_executable(firmware src/main.cpp src/hal/startup.c src/hal/uart.c src/kernel/rtos.c)
    set_target_properties(firmware PROPERTIES SUFFIX ".elf" C_STANDARD 11)

    set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/stm32f103c8t6.ld")
    set_property(TARGET firmware APPEND PROPERTY LINK_DEPENDS "${linker_script}")
    target_compile_options(firmware PRIVATE -ffreestanding -ffunction-sections -fdata-sections)
    target_link_options(firmware PRIVATE -nostdlib "LINKER:-T,${linker_script}" "LINKER:--gc-sections")
    # Aggregate assignments in StaticQueue can emit calls to memcpy or memset.
    target_link_libraries(firmware PRIVATE c gcc)
endif()

set_target_properties(${app_target} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
target_compile_options(${app_target} PRIVATE
    -Wall -Wextra
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-threadsafe-statics>"
)
