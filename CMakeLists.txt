cmake_minimum_required(VERSION 3.28.3)
project(compiler)

include(FetchContent)
FetchContent_Declare(
    gflags
    GIT_REPOSITORY https://github.com/gflags/gflags.git
    GIT_TAG v2.2.2
    GIT_SHALLOW TRUE
)
FetchContent_Declare(
    glog
    GIT_REPOSITORY https://github.com/google/glog.git
    GIT_TAG v0.6.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gflags glog)

add_library(compiler_lib
    src/compiler/Lexer.cc
    src/compiler/Parser.cc
    src/compiler/SemanticAnalyzer.cc
    src/compiler/IR.cc
    src/compiler/CodeGenerator.cc
)

target_include_directories(compiler_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(compiler src/main.cc)
target_link_libraries(compiler compiler_lib gflags glog::glog)