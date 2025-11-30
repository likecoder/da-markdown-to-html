#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "MarkdownConverter.h"

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "用法: markdown-to-html <源文件路径> <目标文件路径>" << endl;
        return 1;
    }

    string inputPath = argv[1];
    string outputPath = argv[2];

    MarkdownConverter converter;
    if (!converter.convertFile(inputPath, outputPath)) {
        cerr << "转换失败!" << endl;
        return 1;
    }

    cout << "转换成功!" << endl;
    return 0;
}
