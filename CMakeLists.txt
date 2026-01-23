cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(BOARD xiao_esp32c6/esp32c6/hpcore)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ds_decoding_tool C)

target_include_directories(app PRIVATE inc)
target_sources(app PRIVATE src/main.c)
