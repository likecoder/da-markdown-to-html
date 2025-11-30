cmake_minimum_required(VERSION 3.10)
project(markdown-to-html)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(markdown-to-html main.cpp MarkdownConverter.cpp)

install(TARGETS markdown-to-html DESTINATION bin)
