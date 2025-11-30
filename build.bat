@echo off

rem 创建构建目录
if not exist build mkdir build
cd build

rem 使用CMake生成Visual Studio解决方案
cmake -G "Visual Studio 16 2019" -A x64 ..

rem 构建项目
cmake --build . --config Release

rem 复制可执行文件到根目录
copy bin\Release\markdown2html.exe ..\

echo 构建完成！
echo 可执行文件位置: ..\markdown2html.exe
cd ..