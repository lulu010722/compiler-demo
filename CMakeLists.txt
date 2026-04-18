cmake_minimum_required(VERSION 3.28.3)
project(compiler)

add_library(compiler_lib
    src/compiler/Lexer.cc
    src/compiler/Parser.cc
    src/compiler/SemanticAnalyzer.cc
    src/compiler/IR.cc
    src/compiler/CodeGenerator.cc
)

target_include_directories(compiler_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(compiler src/main.cc)
target_link_libraries(compiler compiler_lib)