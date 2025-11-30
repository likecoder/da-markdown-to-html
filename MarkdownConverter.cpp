#include "MarkdownConverter.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace std;

MarkdownConverter::MarkdownConverter() {
}

MarkdownConverter::~MarkdownConverter() {
}

bool MarkdownConverter::convertFile(const string& inputPath, const string& outputPath) {
    ifstream inputFile(inputPath);
    if (!inputFile.is_open()) {
        cerr << "无法打开输入文件: " << inputPath << endl;
        return false;
    }

    stringstream buffer;
    buffer << inputFile.rdbuf();
    string markdown = buffer.str();
    inputFile.close();

    string html = convertString(markdown);

    ofstream outputFile(outputPath);
    if (!outputFile.is_open()) {
        cerr << "无法打开输出文件: " << outputPath << endl;
        return false;
    }

    outputFile << html;
    outputFile.close();

    return true;
}

string MarkdownConverter::convertString(const string& markdown) {
    stringstream ss(markdown);
    string line;
    vector<vector<string>> blocks;
    vector<string> currentBlock;
    BlockType currentBlockType = BlockType::EMPTY;

    while (getline(ss, line)) {
        BlockType type = determineBlockType(line);

        if (type == BlockType::EMPTY) {
            if (!currentBlock.empty()) {
                blocks.push_back(currentBlock);
                currentBlock.clear();
                currentBlockType = BlockType::EMPTY;
            }
        } else {
            // 如果当前块是HEADING，并且新行是列表项，则结束当前HEADING块，并开始一个新的列表块
            if (currentBlockType == BlockType::HEADING && (type == BlockType::UNORDERED_LIST || type == BlockType::ORDERED_LIST)) {
                blocks.push_back(currentBlock);
                currentBlock.clear();
                currentBlock.push_back(line);
                currentBlockType = type;
            } else if (currentBlock.empty() || currentBlockType == type || 
                (type == BlockType::UNORDERED_LIST || type == BlockType::ORDERED_LIST) || 
                (currentBlockType == BlockType::UNORDERED_LIST || currentBlockType == BlockType::ORDERED_LIST)) {
                // 如果当前块是空的，或者当前块的类型与新行的类型相同，或者新行是列表项（支持嵌套）
                currentBlock.push_back(line);
                if (currentBlock.empty()) {
                    currentBlockType = type;
                }
            } else {
                // 否则，结束当前块，并开始一个新的块
                blocks.push_back(currentBlock);
                currentBlock.clear();
                currentBlock.push_back(line);
                currentBlockType = type;
            }
        }
    }

    if (!currentBlock.empty()) {
        blocks.push_back(currentBlock);
    }

    // 调试信息：输出块的数量和每个块的类型
    cout << "块的数量：" << blocks.size() << endl;
    for (size_t i = 0; i < blocks.size(); i++) {
        const auto& block = blocks[i];
        if (block.empty()) continue;
        BlockType type = determineBlockType(block[0]);
        cout << "块 " << i + 1 << " 的类型：";
        switch (type) {
            case BlockType::HEADING:
                cout << "HEADING";
                break;
            case BlockType::PARAGRAPH:
                cout << "PARAGRAPH";
                break;
            case BlockType::CODE_BLOCK:
                cout << "CODE_BLOCK";
                break;
            case BlockType::UNORDERED_LIST:
                cout << "UNORDERED_LIST";
                break;
            case BlockType::ORDERED_LIST:
                cout << "ORDERED_LIST";
                break;
            case BlockType::QUOTE:
                cout << "QUOTE";
                break;
            case BlockType::HORIZONTAL_RULE:
                cout << "HORIZONTAL_RULE";
                break;
            default:
                cout << "UNKNOWN";
                break;
        }
        cout << "，包含 " << block.size() << " 行" << endl;
    }

    stringstream html;
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "<meta charset=\"UTF-8\">\n";
    html << "<title>Markdown 转换结果</title>\n";
    html << "<style>\n";
    html << "body { font-family: Arial, sans-serif; margin: 40px; line-height: 1.6; }\n";
    html << "code { background-color: #f4f4f4; padding: 2px 6px; border-radius: 4px; }\n";
    html << "pre { background-color: #f4f4f4; padding: 12px; border-radius: 4px; overflow-x: auto; }\n";
    html << "blockquote { border-left: 4px solid #ccc; padding-left: 16px; margin: 0; color: #666; }\n";
    html << "hr { border: none; border-top: 2px solid #ccc; margin: 24px 0; }\n";
    html << "ul, ol { margin: 12px 0; }\n";
    html << "li { margin: 6px 0; }\n";
    html << "</style>\n";
    html << "</head>\n";
    html << "<body>\n";

    for (const auto& block : blocks) {
        if (block.empty()) continue;
        BlockType type = determineBlockType(block[0]);
        html << processBlock(block, type);
    }

    html << "</body>\n";
    html << "</html>\n";

    return html.str();
}

MarkdownConverter::BlockType MarkdownConverter::determineBlockType(const string& line) {
    if (line.empty()) return BlockType::EMPTY;

    size_t pos = 0;
    while (pos < line.size() && isspace(line[pos])) pos++;
    if (pos >= line.size()) return BlockType::EMPTY;

    // 检查是否为无序列表项（支持缩进）
    if (line[pos] == '*' || line[pos] == '+' || line[pos] == '-') {
        if (pos + 1 < line.size() && isspace(line[pos + 1])) {
            return BlockType::UNORDERED_LIST;
        }
    }

    // 检查是否为有序列表项（支持缩进）
    size_t digitCount = 0;
    size_t tempPos = pos;
    while (tempPos < line.size() && isdigit(line[tempPos])) {
        digitCount++;
        tempPos++;
    }
    if (digitCount > 0 && tempPos < line.size() && line[tempPos] == '.' && (tempPos + 1 >= line.size() || isspace(line[tempPos + 1]))) {
        return BlockType::ORDERED_LIST;
    }

    // 检查是否为标题（支持#到######）
    size_t hashCount = 0;
    tempPos = pos;
    while (tempPos < line.size() && line[tempPos] == '#') {
        hashCount++;
        tempPos++;
    }
    if (hashCount >= 1 && hashCount <= 6 && (tempPos >= line.size() || isspace(line[tempPos]))) {
        return BlockType::HEADING;
    }

    if (line.substr(pos, 3) == "```") {
        return BlockType::CODE_BLOCK;
    }

    if (line[pos] == '-' || line[pos] == '*' || line[pos] == '_') {
        size_t count = 0;
        char c = line[pos];
        while (pos < line.size() && (line[pos] == c || isspace(line[pos]))) {
            if (line[pos] == c) count++;
            pos++;
        }
        if (count >= 3 && pos >= line.size()) {
            return BlockType::HORIZONTAL_RULE;
        }
    }

    if (line[pos] == '>' && (pos + 1 >= line.size() || isspace(line[pos + 1]) || line[pos + 1] == '>')) {
        return BlockType::QUOTE;
    }

    return BlockType::PARAGRAPH;
}

string MarkdownConverter::processBlock(const vector<string>& block, BlockType type) {
    switch (type) {
        case BlockType::HEADING:
            return processHeading(block[0]);
        case BlockType::PARAGRAPH:
            return processParagraph(block);
        case BlockType::CODE_BLOCK:
            return processCodeBlock(block);
        case BlockType::UNORDERED_LIST:
            return processUnorderedList(block);
        case BlockType::ORDERED_LIST:
            return processOrderedList(block);
        case BlockType::QUOTE:
            return processQuote(block);
        case BlockType::HORIZONTAL_RULE:
            return "<hr>\n";
        default:
            return "";
    }
}

string MarkdownConverter::processHeading(const string& line) {
    size_t pos = 0;
    while (pos < line.size() && line[pos] == '#') pos++;
    int level = min(static_cast<int>(pos), 6);

    while (pos < line.size() && isspace(line[pos])) pos++;
    string text = line.substr(pos);

    return "<h" + to_string(level) + ">" + processInline(text) + "</h" + to_string(level) + ">\n";
}

string MarkdownConverter::processParagraph(const vector<string>& lines) {
    string text;
    for (size_t i = 0; i < lines.size(); i++) {
        if (i > 0) text += " ";
        text += lines[i];
    }
    return "<p>" + processInline(text) + "</p>\n";
}

string MarkdownConverter::processCodeBlock(const vector<string>& lines) {
    string code;
    for (size_t i = 1; i < lines.size(); i++) {
        if (lines[i] == "```") break;
        code += escapeHtml(lines[i]) + "\n";
    }
    return "<pre><code>" + code + "</code></pre>\n";
}

string MarkdownConverter::processUnorderedList(const vector<string>& lines) {
    string html = "<ul>\n";
    vector<string> nestedLines;
    bool inNestedList = false;

    for (const string& line : lines) {
        size_t pos = 0;
        // 计算缩进量
        int indent = 0;
        while (pos < line.size() && isspace(line[pos])) {
            indent++;
            pos++;
        }

        // 检查是否为列表项
        if (pos < line.size() && (line[pos] == '*' || line[pos] == '+' || line[pos] == '-')) {
            // 如果之前有嵌套列表，先处理它
            if (inNestedList) {
                html += processUnorderedList(nestedLines);
                nestedLines.clear();
                inNestedList = false;
            }

            // 处理当前列表项
            pos++;
            while (pos < line.size() && isspace(line[pos])) pos++;
            string text = line.substr(pos);
            html += "<li>" + processInline(text) + "</li>\n";
        } else if (indent >= 4) {
            // 如果缩进量大于等于4个空格，视为嵌套列表项
            nestedLines.push_back(line);
            inNestedList = true;
        } else {
            // 否则，视为普通文本
            if (inNestedList) {
                html += processUnorderedList(nestedLines);
                nestedLines.clear();
                inNestedList = false;
            }
            html += processInline(line) + "\n";
        }
    }

    // 处理最后一个嵌套列表
    if (inNestedList) {
        html += processUnorderedList(nestedLines);
    }

    html += "</ul>\n";
    return html;
}

string MarkdownConverter::processOrderedList(const vector<string>& lines) {
    string html = "<ol>\n";
    vector<string> nestedLines;
    bool inNestedList = false;

    for (const string& line : lines) {
        size_t pos = 0;
        // 计算缩进量
        int indent = 0;
        while (pos < line.size() && isspace(line[pos])) {
            indent++;
            pos++;
        }

        // 检查是否为有序列表项
        if (pos < line.size() && isdigit(line[pos])) {
            // 如果之前有嵌套列表，先处理它
            if (inNestedList) {
                html += processOrderedList(nestedLines);
                nestedLines.clear();
                inNestedList = false;
            }

            // 处理当前列表项
            while (pos < line.size() && isdigit(line[pos])) pos++;
            if (pos < line.size() && line[pos] == '.') pos++;
            while (pos < line.size() && isspace(line[pos])) pos++;
            string text = line.substr(pos);
            html += "<li>" + processInline(text) + "</li>\n";
        } else if (indent >= 4) {
            // 如果缩进量大于等于4个空格，视为嵌套列表项
            nestedLines.push_back(line);
            inNestedList = true;
        } else {
            // 否则，视为普通文本
            if (inNestedList) {
                html += processOrderedList(nestedLines);
                nestedLines.clear();
                inNestedList = false;
            }
            html += processInline(line) + "\n";
        }
    }

    // 处理最后一个嵌套列表
    if (inNestedList) {
        html += processOrderedList(nestedLines);
    }

    html += "</ol>\n";
    return html;
}

string MarkdownConverter::processQuote(const vector<string>& lines) {
    string html = "<blockquote>\n";
    for (const string& line : lines) {
        size_t pos = 0;
        while (pos < line.size() && (line[pos] == '>' || isspace(line[pos]))) {
            pos++;
        }
        string text = line.substr(pos);
        html += processInline(text) + "\n";
    }
    html += "</blockquote>\n";
    return html;
}

string MarkdownConverter::processInline(const string& text) {
    string result;
    size_t i = 0;
    const size_t n = text.size();

    while (i < n) {
        if (i + 1 < n && text[i] == '*' && text[i + 1] == '*') {
            i += 2;
            size_t end = i;
            while (end + 1 < n && !(text[end] == '*' && text[end + 1] == '*')) {
                end++;
            }
            string content = text.substr(i, end - i);
            result += "<strong>" + processInline(content) + "</strong>";
            i = end + 2;
        } else if (text[i] == '*' || text[i] == '_') {
            char delimiter = text[i];
            i++;
            size_t end = i;
            while (end < n && text[end] != delimiter) {
                end++;
            }
            string content = text.substr(i, end - i);
            result += "<em>" + processInline(content) + "</em>";
            i = end + 1;
        } else if (text[i] == '`') {
            i++;
            size_t end = i;
            while (end < n && text[end] != '`') {
                end++;
            }
            string content = text.substr(i, end - i);
            result += "<code>" + escapeHtml(content) + "</code>";
            i = end + 1;
        } else if (i + 1 < n && text[i] == '[' && text[i + 1] != '!') {
            i++;
            size_t endLink = i;
            while (endLink < n && text[endLink] != ']') {
                endLink++;
            }
            string linkText = text.substr(i, endLink - i);
            i = endLink + 1;

            if (i < n && text[i] == '(') {
                i++;
                size_t endUrl = i;
                while (endUrl < n && text[endUrl] != ')') {
                    endUrl++;
                }
                string url = text.substr(i, endUrl - i);
                result += "<a href=\"" + escapeHtml(url) + "\">" + processInline(linkText) + "</a>";
                i = endUrl + 1;
            } else {
                result += "[" + linkText + "]";
            }
        } else if (i + 2 < n && text[i] == '[' && text[i + 1] == '!' && text[i + 2] == '[') {
            i += 3;
            size_t endAlt = i;
            while (endAlt < n && text[endAlt] != ']') {
                endAlt++;
            }
            string altText = text.substr(i, endAlt - i);
            i = endAlt + 1;

            if (i < n && text[i] == '(') {
                i++;
                size_t endUrl = i;
                while (endUrl < n && text[endUrl] != ')') {
                    endUrl++;
                }
                string url = text.substr(i, endUrl - i);
                result += "<img src=\"" + escapeHtml(url) + "\" alt=\"" + escapeHtml(altText) + "\" />";
                i = endUrl + 1;
            } else {
                result += "![" + altText + "]";
            }
        } else {
            result += escapeHtml(string(1, text[i]));
            i++;
        }
    }

    return result;
}

string MarkdownConverter::escapeHtml(const string& text) {
    string result;
    for (char c : text) {
        switch (c) {
            case '<':
                result += "&lt;";
                break;
            case '>':
                result += "&gt;";
                break;
            case '&':
                result += "&amp;";
                break;
            case '"':
                result += "&quot;";
                break;
            case '\'':
                result += "&#039;";
                break;
            default:
                result += c;
                break;
        }
    }
    return result;
}
