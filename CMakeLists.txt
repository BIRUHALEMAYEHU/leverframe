cmake_minimum_required(VERSION 3.16)
project(leverframe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(leverframe
  src/timer_wheel.cc
  src/layout_table.cc
  src/track_circuit.cc
  src/train_describer.cc
  src/aspect_graph.cc
  src/approach_lock.cc
  src/point_machine.cc
  src/timetable_slot.cc
  src/telegram_codec.cc
  src/session.cc
)
target_include_directories(leverframe PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

option(LEVERFRAME_BUILD_FUZZERS "Build libFuzzer harnesses" ON)

if(LEVERFRAME_BUILD_FUZZERS)
  function(lf_fuzzer name)
    add_executable(${name} fuzz/${name}.cc)
    target_link_libraries(${name} PRIVATE leverframe)
    target_compile_options(${name} PRIVATE -fsanitize=address,fuzzer-no-link -fno-omit-frame-pointer)
    target_link_options(${name} PRIVATE -fsanitize=address,fuzzer)
  endfunction()

  lf_fuzzer(telegram_fuzzer)
  lf_fuzzer(route_interlock_fuzzer)
  lf_fuzzer(occupancy_fuzzer)
  lf_fuzzer(panel_replay_fuzzer)
endif()

add_executable(lf_poc_runner tools/poc_runner.cc)
target_link_libraries(lf_poc_runner PRIVATE leverframe)
target_compile_options(lf_poc_runner PRIVATE -fsanitize=address -fno-omit-frame-pointer)
target_link_options(lf_poc_runner PRIVATE -fsanitize=address)

# ASan on the library itself so plants are detectable.
target_compile_options(leverframe PRIVATE -fsanitize=address -fno-omit-frame-pointer)
target_link_options(leverframe PRIVATE -fsanitize=address)
