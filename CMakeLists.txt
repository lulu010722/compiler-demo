cmake_minimum_required(VERSION 3.28.3)
project(compiler)

add_executable(compiler src/main.cc)

target_include_directories(compiler PRIVATE include)