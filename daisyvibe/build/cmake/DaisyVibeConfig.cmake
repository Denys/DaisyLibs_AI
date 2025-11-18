# DaisyVibe CMake Configuration
# ==============================
# Include this in your CMakeLists.txt:
#   include(${DAISYVIBE_PATH}/build/cmake/DaisyVibeConfig.cmake)

cmake_minimum_required(VERSION 3.14)

# DaisyVibe directories
set(DAISYVIBE_DIR ${CMAKE_CURRENT_LIST_DIR}/../..)
set(DAISYVIBE_CORE_DIR ${DAISYVIBE_DIR}/core)
set(DAISYVIBE_COMPONENTS_DIR ${DAISYVIBE_DIR}/components)
set(DAISYVIBE_VIBECODING_DIR ${DAISYVIBE_DIR}/vibecoding)

# Collect all DaisyVibe source files
file(GLOB_RECURSE DAISYVIBE_SOURCES
    ${DAISYVIBE_CORE_DIR}/*.cpp
    ${DAISYVIBE_COMPONENTS_DIR}/**/*.cpp
    ${DAISYVIBE_VIBECODING_DIR}/*.cpp
)

# Header-only for now, but prepared for source files
set(DAISYVIBE_HEADERS
    ${DAISYVIBE_DIR}/DaisyVibe.h
)

# Include directories
set(DAISYVIBE_INCLUDE_DIRS
    ${DAISYVIBE_DIR}
    ${DAISYVIBE_CORE_DIR}
    ${DAISYVIBE_COMPONENTS_DIR}
    ${DAISYVIBE_VIBECODING_DIR}
)

# Function to create a DaisyVibe project
function(daisyvibe_project PROJECT_NAME)
    # Parse arguments
    cmake_parse_arguments(
        DAISYVIBE_PROJECT
        ""
        "PLATFORM"
        "SOURCES"
        ${ARGN}
    )

    # Default platform
    if(NOT DAISYVIBE_PROJECT_PLATFORM)
        set(DAISYVIBE_PROJECT_PLATFORM "seed")
    endif()

    # Create executable
    add_executable(${PROJECT_NAME}
        ${DAISYVIBE_PROJECT_SOURCES}
        ${DAISYVIBE_SOURCES}
    )

    # Include directories
    target_include_directories(${PROJECT_NAME} PRIVATE
        ${DAISYVIBE_INCLUDE_DIRS}
        ${LIBDAISY_INCLUDE_DIRS}
        ${DAISYSP_INCLUDE_DIRS}
    )

    # Compile definitions
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        USE_HAL_DRIVER
        STM32H750xx
        HSE_VALUE=16000000
        CORE_CM7
    )

    # Platform-specific definitions
    string(TOUPPER ${DAISYVIBE_PROJECT_PLATFORM} PLATFORM_UPPER)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        DAISY_${PLATFORM_UPPER}
    )

    # Link libraries
    target_link_libraries(${PROJECT_NAME}
        libDaisy
        DaisySP
    )

    # Output settings
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME ${PROJECT_NAME}
        SUFFIX ".elf"
    )

    # Generate binary files
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>
    )
endfunction()

# Function to add VibeCoding support
function(daisyvibe_add_vibecoding TARGET VIBE_FILE)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}_vibe.cpp
        COMMAND python3 ${DAISYVIBE_DIR}/tools/vibecoder.py
            ${VIBE_FILE}
            -o ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}_vibe.cpp
        DEPENDS ${VIBE_FILE}
        COMMENT "Generating code from VibeCoding description"
    )

    target_sources(${TARGET} PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}_vibe.cpp
    )
endfunction()

message(STATUS "DaisyVibe framework configured")
message(STATUS "  DaisyVibe dir: ${DAISYVIBE_DIR}")
message(STATUS "  Include dirs: ${DAISYVIBE_INCLUDE_DIRS}")
