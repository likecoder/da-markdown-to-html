#include "markdown_converter.h"
#include <iostream>
#include <string>

void printHelp() {
    std::cout << "Markdown转HTML转换器" << std::endl;
    std::cout << "用法: markdown2html <输入文件路径> <输出文件路径>" << std::endl;
    std::cout << "例如: markdown2html input.md output.html" << std::endl;
}

int main(int argc, char* argv[]) {
    // 检查命令行参数
    if (argc != 3) {
        printHelp();
        return 1;
    }
    
    std::string inputPath = argv[1];
    std::string outputPath = argv[2];
    
    // 创建转换器实例
    MarkdownConverter converter;
    
    // 执行转换
    bool success = converter.convertFile(inputPath, outputPath);
    
    if (success) {
        std::cout << "转换成功! 结果已保存到: " << outputPath << std::endl;
        return 0;
    } else {
        std::cout << "转换失败!" << std::endl;
        return 1;
    }
}