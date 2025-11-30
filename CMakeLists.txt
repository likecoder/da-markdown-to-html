cmake_minimum_required(VERSION 3.10)
project(MarkdownToHTML)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 收集源文件
set(SOURCES
    main.cpp
    markdown_converter.cpp
)

set(HEADERS
    markdown_converter.h
)

# 创建可执行文件
add_executable(markdown2html ${SOURCES} ${HEADERS})

# 设置输出目录
set_target_properties(markdown2html PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 安装配置
install(TARGETS markdown2html
    RUNTIME DESTINATION bin
)

# 构建类型设置
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# 编译选项
if(MSVC)
    # Windows平台特定选项
    target_compile_options(markdown2html PRIVATE /W4)
else()
    # Linux/Unix平台特定选项
    target_compile_options(markdown2html PRIVATE -Wall -Wextra -pedantic)
endif()