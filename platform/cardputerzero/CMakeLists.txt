cmake_minimum_required(VERSION 3.20)

project(m8c_cardputerzero_prep LANGUAGES C)

include(CTest)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(M8C_CP0_APP_MANIFEST
  "${CMAKE_CURRENT_SOURCE_DIR}/../../app-builder.json"
)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${M8C_CP0_APP_MANIFEST}"
)
file(READ "${M8C_CP0_APP_MANIFEST}" M8C_CP0_APP_MANIFEST_JSON)
string(JSON M8C_CP0_APP_VERSION GET
  "${M8C_CP0_APP_MANIFEST_JSON}" version
)
if(NOT M8C_CP0_APP_VERSION)
  message(FATAL_ERROR "Missing version in ${M8C_CP0_APP_MANIFEST}")
endif()

add_library(m8c_cp0_prep STATIC
  src/dirty_rects.c
  src/evdev_input.c
  src/frame.c
  src/hud.c
  src/ili9341.c
  src/keymap.c
  src/linux_fbdev.c
  src/linux_ili9341.c
  src/linux_serial.c
  src/mock_display.c
  src/serial_state.c
  src/slip_decoder.c
  src/stream_shadow.c
  src/stream_renderer.c
  src/sysfs_gpio.c
  src/system_telemetry.c
)

target_include_directories(m8c_cp0_prep
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(m8c_cp0_prep PRIVATE
  _DEFAULT_SOURCE
  M8C_CP0_APP_VERSION="${M8C_CP0_APP_VERSION}"
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_prep PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
  set(cp0_test_sources
    test_dirty_rects
    test_evdev_input
    test_frame
    test_hud
    test_ili9341
    test_keymap
    test_linux_fbdev
    test_linux_ili9341_config
    test_linux_serial
    test_serial_state
    test_slip_decoder
    test_stream_shadow
    test_stream_renderer
    test_sysfs_gpio
    test_system_telemetry
  )

  foreach(test_name IN LISTS cp0_test_sources)
    add_executable(${test_name}
      ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/cardputerzero/${test_name}.c
    )
    target_link_libraries(${test_name} PRIVATE m8c_cp0_prep)
    if(test_name STREQUAL "test_linux_serial")
      target_link_libraries(${test_name} PRIVATE util)
    endif()
    target_include_directories(${test_name} PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/cardputerzero
    )
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
      target_compile_options(${test_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
  endforeach()
endif()

add_executable(m8c_cp0_stream_replay
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_stream_replay.c
)
target_link_libraries(m8c_cp0_stream_replay PRIVATE m8c_cp0_prep)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_stream_replay PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

add_executable(m8c_cp0_hud_probe
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_hud_probe.c
)
target_link_libraries(m8c_cp0_hud_probe PRIVATE m8c_cp0_prep)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_hud_probe PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

add_executable(m8c_cp0_ili9341_probe
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_ili9341_probe.c
)
target_link_libraries(m8c_cp0_ili9341_probe PRIVATE m8c_cp0_prep)
target_compile_definitions(m8c_cp0_ili9341_probe PRIVATE _DEFAULT_SOURCE)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_ili9341_probe PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

add_executable(m8c_cp0_live_probe
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_live_probe.c
)
target_link_libraries(m8c_cp0_live_probe PRIVATE m8c_cp0_prep)
target_compile_definitions(m8c_cp0_live_probe PRIVATE _DEFAULT_SOURCE)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_live_probe PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

add_executable(m8c_cp0_internal_hud_probe
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_internal_hud_probe.c
)
target_link_libraries(m8c_cp0_internal_hud_probe PRIVATE m8c_cp0_prep)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_internal_hud_probe PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

add_executable(m8c_cp0_doctor
  ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_doctor.c
)
target_link_libraries(m8c_cp0_doctor PRIVATE m8c_cp0_prep)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(m8c_cp0_doctor PRIVATE
    -Wall -Wextra -Wpedantic
  )
endif()

if(BUILD_TESTING)
  add_test(NAME m8c_cp0_stream_replay_sample COMMAND m8c_cp0_stream_replay)
  add_test(NAME m8c_cp0_hud_probe COMMAND m8c_cp0_hud_probe)
endif()

option(M8C_CP0_BUILD_SDL_PROBE "Build the SDL3 offscreen rendering probe" ON)
if(M8C_CP0_BUILD_SDL_PROBE)
  find_package(SDL3 CONFIG QUIET)
  if(TARGET SDL3::SDL3)
    add_executable(m8c_cp0_offscreen_probe
      ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/m8c_cp0_offscreen_probe.c
    )
    target_link_libraries(m8c_cp0_offscreen_probe PRIVATE
      SDL3::SDL3
      m8c_cp0_prep
    )
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
      target_compile_options(m8c_cp0_offscreen_probe PRIVATE
        -Wall -Wextra -Wpedantic
      )
    endif()
  else()
    message(STATUS "SDL3 not found; offscreen probe will not be built")
  endif()
endif()
