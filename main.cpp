#include <iostream>
#include <string>
#include "MarkdownParser.h"

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "用法: markdown-to-html <输入文件路径> <输出文件路径>" << endl;
        return 1;
    }

    string inputPath = argv[1];
    string outputPath = argv[2];

    MarkdownParser parser;
    if (parser.convertFile(inputPath, outputPath)) {
        cout << "转换成功！HTML文件已生成: " << outputPath << endl;
        return 0;
    } else {
        cerr << "转换失败！" << endl;
        return 1;
    }
}
