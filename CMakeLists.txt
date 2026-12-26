cmake_minimum_required(VERSION 3.10)
project(kyro CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(kyro
    src/main.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/Value.cpp
    src/Interpreter.cpp)

# Windows has a small default stack; give recursion more room.
if(MINGW)
    target_link_options(kyro PRIVATE -static -Wl,--stack,16777216)
elseif(MSVC)
    target_link_options(kyro PRIVATE /STACK:16777216)
endif()
