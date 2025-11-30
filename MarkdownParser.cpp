#include "MarkdownParser.h"
#include <iostream>
#include <algorithm>
#include <cctype>

using namespace std;

MarkdownParser::MarkdownParser() {
}

MarkdownParser::~MarkdownParser() {
}

string MarkdownParser::convertLinesToHtml(const vector<string>& lines) {
    string html;
    int index = 0;
    while (index < lines.size()) {
        const string& currentLine = lines[index];

        if (isEmptyLine(currentLine)) {
            index++;
            continue;
        }

        if (isHeadingLine(currentLine)) {
            html += parseHeading(currentLine);
            index++;
        } else if (currentLine.substr(0, 3) == "```") {
            index++;
            string codeHtml = "<pre><code>";
            while (index < lines.size() && lines[index].substr(0, 3) != "```") {
                codeHtml += lines[index] + "\n";
                index++;
            }
            if (index < lines.size()) index++;
            codeHtml += "</code></pre>\n";
            html += codeHtml;
        } else if (currentLine[0] == '>') {
            string quoteHtml = "<blockquote>\n";
            while (index < lines.size() && !isEmptyLine(lines[index])) {
                const string& quoteLine = lines[index];
                size_t start = 0;
                if (quoteLine[0] == '>') start = 1;
                while (start < quoteLine.size() && isspace(quoteLine[start])) start++;
                string text = quoteLine.substr(start);
                text = parseInlineElements(text);
                quoteHtml += text + "\n";
                index++;
            }
            quoteHtml += "</blockquote>\n";
            html += quoteHtml;
        } else if (isHorizontalRule(currentLine)) {
            html += "<hr>\n";
            index++;
        } else if (isListItem(currentLine)) {
            bool isOrdered = false;
            size_t dotPos = currentLine.find('.');
            if (dotPos != string::npos && dotPos < 3) {
                for (size_t i = 0; i < dotPos; i++) {
                    if (!isdigit(static_cast<unsigned char>(currentLine[i]))) {
                        isOrdered = false;
                        break;
                    }
                }
                if (dotPos + 1 < currentLine.size() && isspace(static_cast<unsigned char>(currentLine[dotPos + 1]))) {
                    isOrdered = true;
                }
            }

            // 处理列表
            string listHtml;
            while (index < lines.size() && !isEmptyLine(lines[index])) {
                const string& listLine = lines[index];
                if (!isListItem(listLine)) break;

                // 计算当前列表项的缩进级别
                size_t indent = 0;
                while (indent < listLine.size() && isspace(static_cast<unsigned char>(listLine[indent]))) {
                    indent++;
                }

                // 判断当前列表项的类型
                bool currentIsOrdered = false;
                size_t dotPos = listLine.find('.');
                if (dotPos != string::npos && dotPos < indent + 3) { // 点应该在缩进后的前几个字符
                    bool allDigits = true;
                    for (size_t i = indent; i < dotPos; i++) {
                        if (!isdigit(static_cast<unsigned char>(listLine[i]))) {
                            allDigits = false;
                            break;
                        }
                    }
                    if (allDigits && dotPos + 1 < listLine.size() && isspace(static_cast<unsigned char>(listLine[dotPos + 1]))) {
                        currentIsOrdered = true;
                    }
                }

                // 解析列表项的内容
                size_t start = indent;
                if (currentIsOrdered) {
                    while (start < listLine.size() && (isdigit(listLine[start]) || listLine[start] == '.')) start++;
                } else {
                    while (start < listLine.size() && (listLine[start] == '*' || listLine[start] == '-' || listLine[start] == '+')) start++;
                }
                while (start < listLine.size() && isspace(static_cast<unsigned char>(listLine[start]))) start++;

                string text = listLine.substr(start);
                text = parseInlineElements(text);

                // 检查下一行是否是子项
                while (index + 1 < lines.size() && !isEmptyLine(lines[index + 1])) {
                    const string& nextLine = lines[index + 1];
                    size_t nextIndent = 0;
                    while (nextIndent < nextLine.size() && isspace(static_cast<unsigned char>(nextLine[nextIndent]))) {
                        nextIndent++;
                    }
                    if (nextIndent <= indent || !isListItem(nextLine)) break;

                    // 下一行是子项，递归处理子列表
                    index++;
                    bool nextIsOrdered = false;
                    size_t nextDotPos = nextLine.find('.');
                    if (nextDotPos != string::npos && nextDotPos < nextIndent + 3) {
                        bool allDigits = true;
                        for (size_t i = nextIndent; i < nextDotPos; i++) {
                            if (!isdigit(static_cast<unsigned char>(nextLine[i]))) {
                                allDigits = false;
                                break;
                            }
                        }
                        if (allDigits && nextDotPos + 1 < nextLine.size() && isspace(static_cast<unsigned char>(nextLine[nextDotPos + 1]))) {
                            nextIsOrdered = true;
                        }
                    }

                    string subListHtml = nextIsOrdered ? "<ol>\n" : "<ul>\n";
                    while (index < lines.size() && !isEmptyLine(lines[index])) {
                        const string& subListLine = lines[index];
                        size_t subIndent = 0;
                        while (subIndent < subListLine.size() && isspace(static_cast<unsigned char>(subListLine[subIndent]))) {
                            subIndent++;
                        }
                        if (subIndent <= indent || !isListItem(subListLine)) break;

                        size_t subStart = subIndent;
                        bool subIsOrdered = false;
                        size_t subDotPos = subListLine.find('.');
                        if (subDotPos != string::npos && subDotPos < subIndent + 3) {
                            bool allDigits = true;
                            for (size_t i = subIndent; i < subDotPos; i++) {
                                if (!isdigit(static_cast<unsigned char>(subListLine[i]))) {
                                    allDigits = false;
                                    break;
                                }
                            }
                            if (allDigits && subDotPos + 1 < subListLine.size() && isspace(static_cast<unsigned char>(subListLine[subDotPos + 1]))) {
                                subIsOrdered = true;
                            }
                        }

                        if (subIsOrdered) {
                            while (subStart < subListLine.size() && (isdigit(subListLine[subStart]) || subListLine[subStart] == '.')) subStart++;
                        } else {
                            while (subStart < subListLine.size() && (subListLine[subStart] == '*' || subListLine[subStart] == '-' || subListLine[subStart] == '+')) subStart++;
                        }
                        while (subStart < subListLine.size() && isspace(static_cast<unsigned char>(subListLine[subStart]))) subStart++;

                        string subText = subListLine.substr(subStart);
                        subText = parseInlineElements(subText);
                        subListHtml += "<li>" + subText + "</li>\n";
                        index++;
                    }
                    subListHtml += nextIsOrdered ? "</ol>\n" : "</ul>\n";
                    text += subListHtml;
                }

                // 如果是列表的第一个项，确定列表类型
                if (listHtml.empty()) {
                    listHtml = currentIsOrdered ? "<ol>\n" : "<ul>\n";
                }

                listHtml += "<li>" + text + "</li>\n";
                if (index < lines.size() && !isEmptyLine(lines[index])) {
                    index++; // 手动递增index，确保循环能够前进
                }
                if (index < lines.size() && isEmptyLine(lines[index])) {
                    index++; // 跳过空行
                }
            }
            // 关闭列表
            if (!listHtml.empty()) {
                if (listHtml.substr(0, 4) == "<ol>") {
                    listHtml += "</ol>\n";
                } else {
                    listHtml += "</ul>\n";
                }
                html += listHtml;
            }
        } else {
            vector<string> paragraphLines;
            while (index < lines.size() && !isEmptyLine(lines[index])) {
                paragraphLines.push_back(lines[index]);
                index++;
            }
            string paragraph = "<p>";
            for (size_t i = 0; i < paragraphLines.size(); i++) {
                if (i > 0) paragraph += " ";
                paragraph += parseInlineElements(paragraphLines[i]);
            }
            paragraph += "</p>\n";
            html += paragraph;
        }
    }
    return html;
}

bool MarkdownParser::convertFile(const string& inputPath, const string& outputPath) {
    ifstream inputFile(inputPath);
    if (!inputFile.is_open()) {
        cerr << "无法打开输入文件: " << inputPath << endl;
        return false;
    }

    string line;
    vector<string> lines;
    while (getline(inputFile, line)) {
        lines.push_back(line);
    }
    inputFile.close();

    string html = "<!DOCTYPE html>\n<html>\n<head>\n<title>Markdown to HTML</title>\n";
    html += "<style>\n";
    html += "body { font-family: Arial, sans-serif; margin: 40px; line-height: 1.6; }\n";
    html += "h1 { font-size: 2.5em; }\n";
    html += "h2 { font-size: 2em; }\n";
    html += "h3 { font-size: 1.75em; }\n";
    html += "h4 { font-size: 1.5em; }\n";
    html += "h5 { font-size: 1.25em; }\n";
    html += "h6 { font-size: 1em; }\n";
    html += "blockquote { border-left: 4px solid #ddd; padding-left: 15px; margin-left: 0; color: #666; }\n";
    html += "code { background-color: #f4f4f4; padding: 2px 4px; border-radius: 4px; font-family: monospace; }\n";
    html += "pre { background-color: #f4f4f4; padding: 10px; border-radius: 4px; overflow-x: auto; }\n";
    html += "pre code { background-color: transparent; padding: 0; }\n";
    html += "ul, ol { margin-left: 20px; }\n";
    html += "hr { border: none; border-top: 2px solid #ddd; margin: 20px 0; }\n";
    html += "</style>\n";
    html += "</head>\n<body>\n";

    html += convertLinesToHtml(lines);

    html += "</body>\n</html>\n";

    ofstream outputFile(outputPath);
    if (!outputFile.is_open()) {
        cerr << "无法打开输出文件: " << outputPath << endl;
        return false;
    }

    outputFile << html;
    outputFile.close();

    return true;
}

string MarkdownParser::convertString(const string& markdown) {
    vector<string> lines;
    size_t pos = 0;
    size_t nextPos;

    while ((nextPos = markdown.find('\n', pos)) != string::npos) {
        lines.push_back(markdown.substr(pos, nextPos - pos));
        pos = nextPos + 1;
    }
    if (pos < markdown.size()) {
        lines.push_back(markdown.substr(pos));
    }

    string html = "<!DOCTYPE html>\n<html>\n<head>\n<title>Markdown to HTML</title>\n";
    html += "<style>\n";
    html += "body { font-family: Arial, sans-serif; margin: 40px; line-height: 1.6; }\n";
    html += "h1 { font-size: 2.5em; }\n";
    html += "h2 { font-size: 2em; }\n";
    html += "h3 { font-size: 1.75em; }\n";
    html += "h4 { font-size: 1.5em; }\n";
    html += "h5 { font-size: 1.25em; }\n";
    html += "h6 { font-size: 1em; }\n";
    html += "blockquote { border-left: 4px solid #ddd; padding-left: 15px; margin-left: 0; color: #666; }\n";
    html += "code { background-color: #f4f4f4; padding: 2px 4px; border-radius: 4px; font-family: monospace; }\n";
    html += "pre { background-color: #f4f4f4; padding: 10px; border-radius: 4px; overflow-x: auto; }\n";
    html += "pre code { background-color: transparent; padding: 0; }\n";
    html += "ul, ol { margin-left: 20px; }\n";
    html += "hr { border: none; border-top: 2px solid #ddd; margin: 20px 0; }\n";
    html += "</style>\n";
    html += "</head>\n<body>\n";

    html += convertLinesToHtml(lines);

    html += "</body>\n</html>\n";

    return html;
}

string MarkdownParser::parseHeading(const string& line) {
    int level = 0;
    size_t i = 0;
    while (i < line.size() && line[i] == '#' && level < 6) {
        level++;
        i++;
    }

    while (i < line.size() && isspace(line[i])) {
        i++;
    }

    string text = line.substr(i);
    text = parseInlineElements(text);

    return "<h" + to_string(level) + ">" + text + "</h" + to_string(level) + ">\n";
}

string MarkdownParser::parseInlineElements(const string& text) {
    string result = text;

    // 解析图片
    size_t pos = 0;
    while ((pos = result.find("![", pos)) != string::npos) {
        size_t endBracket = result.find(']', pos + 2);
        if (endBracket == string::npos) break;
        size_t startParen = result.find('(', endBracket + 1);
        if (startParen == string::npos || startParen != endBracket + 1) {
            pos = endBracket + 1;
            continue;
        }
        size_t endParen = result.find(')', startParen + 1);
        if (endParen == string::npos) break;

        string altText = result.substr(pos + 2, endBracket - pos - 2);
        string url = result.substr(startParen + 1, endParen - startParen - 1);
        string imgTag = "<img src=\"" + url + "\" alt=\"" + altText + "\" />";
        result.replace(pos, endParen - pos + 1, imgTag);
        pos += imgTag.size();
    }

    // 解析链接
    pos = 0;
    while ((pos = result.find('[', pos)) != string::npos) {
        size_t endBracket = result.find(']', pos + 1);
        if (endBracket == string::npos) break;
        size_t startParen = result.find('(', endBracket + 1);
        if (startParen == string::npos || startParen != endBracket + 1) {
            pos = endBracket + 1;
            continue;
        }
        size_t endParen = result.find(')', startParen + 1);
        if (endParen == string::npos) break;

        string linkText = result.substr(pos + 1, endBracket - pos - 1);
        string url = result.substr(startParen + 1, endParen - startParen - 1);
        string linkTag = "<a href=\"" + url + "\">" + linkText + "</a>";
        result.replace(pos, endParen - pos + 1, linkTag);
        pos += linkTag.size();
    }

    // 解析行内代码（只解析单个反引号，跳过三个反引号）
    pos = 0;
    while ((pos = result.find('`', pos)) != string::npos) {
        // 检查是否是三个反引号的开始
        if (pos + 2 < result.size() && result[pos + 1] == '`' && result[pos + 2] == '`') {
            pos += 3;
            continue;
        }

        size_t endPos = result.find('`', pos + 1);
        if (endPos == string::npos) break;

        // 检查结束反引号是否是三个反引号的一部分
        if (endPos + 2 < result.size() && result[endPos + 1] == '`' && result[endPos + 2] == '`') {
            pos = endPos + 3;
            continue;
        }

        string code = result.substr(pos + 1, endPos - pos - 1);
        string codeTag = "<code>" + code + "</code>";
        result.replace(pos, endPos - pos + 1, codeTag);
        pos += codeTag.size();
    }

    // 解析粗体
    pos = 0;
    while ((pos = result.find("**", pos)) != string::npos) {
        size_t endPos = result.find("**", pos + 2);
        if (endPos == string::npos) break;
        string boldText = result.substr(pos + 2, endPos - pos - 2);
        string boldTag = "<strong>" + boldText + "</strong>";
        result.replace(pos, endPos - pos + 2, boldTag);
        pos += boldTag.size();
    }

    // 解析斜体
    pos = 0;
    while ((pos = result.find('*', pos)) != string::npos) {
        size_t endPos = result.find('*', pos + 1);
        if (endPos == string::npos) break;
        string italicText = result.substr(pos + 1, endPos - pos - 1);
        string italicTag = "<em>" + italicText + "</em>";
        result.replace(pos, endPos - pos + 1, italicTag);
        pos += italicTag.size();
    }

    return result;
}

bool MarkdownParser::isEmptyLine(const string& line) {
    for (char c : line) {
        if (!isspace(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

bool MarkdownParser::isHeadingLine(const string& line) {
    int count = 0;
    for (char c : line) {
        if (c == '#') {
            count++;
        } else if (isspace(static_cast<unsigned char>(c))) {
            return count >= 1 && count <= 6;
        } else {
            return false;
        }
    }
    return false;
}

bool MarkdownParser::isListItem(const string& line) {
    if (line.empty()) return false;

    size_t pos = 0;
    // 跳过行首的空格
    while (pos < line.size() && isspace(static_cast<unsigned char>(line[pos]))) {
        pos++;
    }

    if (pos >= line.size()) return false;

    // 检查无序列表项
    if (line[pos] == '*' || line[pos] == '-' || line[pos] == '+') {
        if (pos + 1 < line.size() && isspace(static_cast<unsigned char>(line[pos + 1]))) {
            return true;
        }
    }

    // 检查有序列表项
    size_t dotPos = line.find('.', pos);
    if (dotPos != string::npos && dotPos < pos + 3) { // 数字部分不超过两位
        for (size_t i = pos; i < dotPos; i++) {
            if (!isdigit(static_cast<unsigned char>(line[i]))) {
                return false;
            }
        }
        if (dotPos + 1 < line.size() && isspace(static_cast<unsigned char>(line[dotPos + 1]))) {
            return true;
        }
    }

    return false;
}

bool MarkdownParser::isHorizontalRule(const string& line) {
    string trimmed = line;
    size_t start = 0;
    while (start < trimmed.size() && isspace(static_cast<unsigned char>(trimmed[start]))) {
        start++;
    }
    size_t end = trimmed.size();
    while (end > start && isspace(static_cast<unsigned char>(trimmed[end - 1]))) {
        end--;
    }
    trimmed = trimmed.substr(start, end - start);

    if (trimmed.size() < 3) return false;

    char firstChar = trimmed[0];
    if (firstChar != '-' && firstChar != '*') return false;

    for (char c : trimmed) {
        if (c != firstChar && !isspace(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}
