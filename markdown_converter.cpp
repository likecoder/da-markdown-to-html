#include "markdown_converter.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cctype>
#include <algorithm>

MarkdownConverter::MarkdownConverter() {
}

MarkdownConverter::~MarkdownConverter() {
}

bool MarkdownConverter::convertFile(const std::string& inputPath, const std::string& outputPath) {
    // 读取输入文件
    std::ifstream inputFile(inputPath);
    if (!inputFile.is_open()) {
        std::cerr << "无法打开输入文件: " << inputPath << std::endl;
        return false;
    }
    
    std::stringstream buffer;
    buffer << inputFile.rdbuf();
    std::string markdownContent = buffer.str();
    inputFile.close();
    
    // 转换Markdown为HTML
    std::string htmlContent = convertString(markdownContent);
    
    // 写入输出文件
    std::ofstream outputFile(outputPath);
    if (!outputFile.is_open()) {
        std::cerr << "无法打开输出文件: " << outputPath << std::endl;
        return false;
    }
    
    outputFile << htmlContent;
    outputFile.close();
    
    return true;
}

std::string MarkdownConverter::convertString(const std::string& markdownContent) {
    // 添加HTML头部和尾部
    std::string html = "<!DOCTYPE html>\n";
    html += "<html lang=\"zh-CN\">\n";
    html += "<head>\n";
    html += "<meta charset=\"UTF-8\">\n";
    html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    html += "<title>Markdown转换结果</title>\n";
    html += "</head>\n";
    html += "<body>\n";
    
    // 解析Markdown内容
    html += parseMarkdown(markdownContent);
    
    html += "</body>\n";
    html += "</html>\n";
    
    return html;
}

std::string MarkdownConverter::parseMarkdown(const std::string& markdownContent) {
    std::stringstream ss(markdownContent);
    std::string line;
    std::vector<std::string> lines;
    
    // 将内容按行分割
    while (std::getline(ss, line)) {
        lines.push_back(line);
    }
    
    std::string html;
    std::vector<std::string> currentBlock;
    bool inCodeBlock = false;
    
    // 按行处理Markdown内容
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string& currentLine = lines[i];
        
        // 处理代码块内的内容
        if (inCodeBlock) {
            currentBlock.push_back(currentLine);
            // 检查代码块是否结束
            if (currentLine.find("```") == 0) {
                html += parseCodeBlock(currentBlock);
                currentBlock.clear();
                inCodeBlock = false;
            }
            continue;
        }
        
        // 检查是否是代码块开始
        if (currentLine.find("```") == 0) {
            // 先处理之前积累的块
            if (!currentBlock.empty()) {
                html += processContentBlock(currentBlock);
                currentBlock.clear();
            }
            // 开始新的代码块
            currentBlock.push_back(currentLine);
            inCodeBlock = true;
            continue;
        }
        
        // 检查是否是水平分割线
        if (isHorizontalRule(currentLine)) {
            // 先处理之前积累的块
            if (!currentBlock.empty()) {
                html += processContentBlock(currentBlock);
                currentBlock.clear();
            }
            // 添加水平分割线
            html += "<hr>\n";
            continue;
        }
        
        // 检查是否是空行
        if (isEmptyLine(currentLine)) {
            // 处理当前块
            if (!currentBlock.empty()) {
                // 检查是否是引用块
                if (currentBlock[0][0] == '>') {
                    html += parseBlockquote(currentBlock);
                } else {
                    // 处理为普通内容块
                    html += processContentBlock(currentBlock);
                }
                currentBlock.clear();
            }
            continue;
        }
        
        // 检查是否是新的块类型（引用块、列表、标题等）
        bool isNewBlockType = false;
        if (!currentBlock.empty()) {
            // 如果当前行是引用块，而之前不是引用块
            if (currentLine[0] == '>' && currentBlock[0][0] != '>') {
                isNewBlockType = true;
            }
            // 如果当前行是列表，而之前不是列表
            else if ((currentLine.size() >= 2 && (currentLine[0] == '-' || currentLine[0] == '*') && currentLine[1] == ' ') ||
                    (std::isdigit(currentLine[0]) && currentLine.find('.') != std::string::npos && currentLine[currentLine.find('.') + 1] == ' ')) {
                // 检查之前的行是否也是列表
                bool previousIsList = false;
                for (const auto& blockLine : currentBlock) {
                    if ((blockLine.size() >= 2 && (blockLine[0] == '-' || blockLine[0] == '*') && blockLine[1] == ' ') ||
                        (std::isdigit(blockLine[0]) && blockLine.find('.') != std::string::npos && blockLine[blockLine.find('.') + 1] == ' ')) {
                        previousIsList = true;
                        break;
                    }
                }
                if (!previousIsList) {
                    isNewBlockType = true;
                }
            }
        }
        
        if (isNewBlockType) {
            // 处理之前的块
            html += processContentBlock(currentBlock);
            currentBlock.clear();
        }
        
        // 将当前行添加到块中
        currentBlock.push_back(currentLine);
    }
    
    // 处理最后一个块
    if (!currentBlock.empty()) {
        if (inCodeBlock) {
            html += parseCodeBlock(currentBlock);
        } else if (currentBlock[0][0] == '>') {
            html += parseBlockquote(currentBlock);
        } else {
            html += processContentBlock(currentBlock);
        }
    }
    
    return html;
}

std::string MarkdownConverter::processContentBlock(const std::vector<std::string>& block) {
    std::string html;
    
    size_t i = 0;
    while (i < block.size()) {
        const std::string& line = block[i];
        
        // 检查是否为标题
        if (!line.empty() && line[0] == '#') {
            html += parseHeading(line) + "\n";
            i++;
        }
        // 检查是否为列表项
        else if (line.size() >= 2 && (line[0] == '-' || line[0] == '*') && line[1] == ' ') {
            // 收集连续的列表项
            std::vector<std::string> listItems;
            while (i < block.size()) {
                const std::string& listLine = block[i];
                if ((listLine.size() >= 2 && (listLine[0] == '-' || listLine[0] == '*') && listLine[1] == ' ') ||
                    (std::isdigit(listLine[0]) && listLine.find('.') != std::string::npos && listLine[listLine.find('.') + 1] == ' ')) {
                    listItems.push_back(listLine);
                    i++;
                } else {
                    break;
                }
            }
            html += parseList(listItems);
        }
        // 检查是否为有序列表项
        else if (std::isdigit(line[0])) {
            size_t dotPos = line.find('.');
            if (dotPos != std::string::npos && dotPos < line.size() - 1 && line[dotPos + 1] == ' ') {
                // 收集连续的列表项
                std::vector<std::string> listItems;
                while (i < block.size()) {
                    const std::string& listLine = block[i];
                    if ((listLine.size() >= 2 && (listLine[0] == '-' || listLine[0] == '*') && listLine[1] == ' ') ||
                        (std::isdigit(listLine[0]) && listLine.find('.') != std::string::npos && listLine[listLine.find('.') + 1] == ' ')) {
                        listItems.push_back(listLine);
                        i++;
                    } else {
                        break;
                    }
                }
                html += parseList(listItems);
            } else {
                // 不是有效的有序列表项，作为段落处理
                std::vector<std::string> paraLines;
                paraLines.push_back(line);
                i++;
                // 收集连续的段落行
                while (i < block.size() && !block[i].empty() && block[i][0] != '#' &&
                       !(block[i].size() >= 2 && (block[i][0] == '-' || block[i][0] == '*') && block[i][1] == ' ') &&
                       !(std::isdigit(block[i][0]) && block[i].find('.') != std::string::npos && block[i][block[i].find('.') + 1] == ' ')) {
                    paraLines.push_back(block[i]);
                    i++;
                }
                html += parseParagraph(paraLines);
            }
        }
        // 普通段落
        else {
            std::vector<std::string> paraLines;
            paraLines.push_back(line);
            i++;
            // 收集连续的段落行
            while (i < block.size() && !block[i].empty() && block[i][0] != '#' &&
                   !(block[i].size() >= 2 && (block[i][0] == '-' || block[i][0] == '*') && block[i][1] == ' ') &&
                   !(std::isdigit(block[i][0]) && block[i].find('.') != std::string::npos && block[i][block[i].find('.') + 1] == ' ')) {
                paraLines.push_back(block[i]);
                i++;
            }
            html += parseParagraph(paraLines);
        }
    }
    
    return html;
}

std::string MarkdownConverter::parseHeading(const std::string& line) {
    size_t hashes = 0;
    while (hashes < line.size() && line[hashes] == '#') {
        hashes++;
    }
    
    if (hashes > 0 && hashes <= 6 && line[hashes] == ' ') {
        std::string content = line.substr(hashes + 1);
        content = parseInlineElements(content);
        return "<h" + std::to_string(hashes) + ">" + content + "</h" + std::to_string(hashes) + ">";
    }
    
    return line;
}

std::string MarkdownConverter::parseParagraph(const std::vector<std::string>& paragraphLines) {
    std::string content;
    for (size_t i = 0; i < paragraphLines.size(); ++i) {
        content += paragraphLines[i];
        if (i < paragraphLines.size() - 1) {
            content += " ";
        }
    }
    
    content = parseInlineElements(content);
    return "<p>" + content + "</p>\n";
}

std::string MarkdownConverter::parseInlineElements(const std::string& text) {
    std::string result = text;
    
    // 先解析图片（因为图片语法复杂，先处理避免冲突）
    result = parseImage(result);
    
    // 解析链接
    result = parseLink(result);
    
    // 解析行内代码
    result = parseInlineCode(result);
    
    // 解析粗体（先处理**）
    size_t pos = 0;
    while ((pos = result.find("**", pos)) != std::string::npos) {
        size_t end = result.find("**", pos + 2);
        if (end != std::string::npos) {
            std::string boldText = result.substr(pos + 2, end - pos - 2);
            result.replace(pos, end - pos + 2, "<strong>" + boldText + "</strong>");
        } else {
            break;
        }
    }
    
    // 解析斜体（处理*）
    pos = 0;
    while ((pos = result.find("*", pos)) != std::string::npos) {
        size_t end = result.find("*", pos + 1);
        if (end != std::string::npos) {
            // 确保不是粗体的一部分（即不是**的情况）
            if ((pos > 0 && result[pos-1] == '*') || (end < result.size()-1 && result[end+1] == '*')) {
                pos = end + 1;
                continue;
            }
            std::string italicText = result.substr(pos + 1, end - pos - 1);
            result.replace(pos, end - pos + 1, "<em>" + italicText + "</em>");
        } else {
            break;
        }
    }
    
    return result;
}

std::string MarkdownConverter::parseLink(const std::string& text) {
    std::string result = text;
    size_t pos = 0;
    
    while ((pos = result.find("[", pos)) != std::string::npos) {
        size_t textEnd = result.find("]", pos + 1);
        if (textEnd != std::string::npos && result[textEnd + 1] == '(') {
            size_t urlStart = textEnd + 2;
            size_t urlEnd = result.find(")", urlStart);
            if (urlEnd != std::string::npos) {
                std::string linkText = result.substr(pos + 1, textEnd - pos - 1);
                std::string url = result.substr(urlStart, urlEnd - urlStart);
                
                // 检查是否有title属性
                size_t titleStart = url.find("\"");
                std::string title = "";
                if (titleStart != std::string::npos) {
                    size_t titleEnd = url.find("\"", titleStart + 1);
                    if (titleEnd != std::string::npos) {
                        title = url.substr(titleStart + 1, titleEnd - titleStart - 1);
                        url = url.substr(0, titleStart);
                        // 去除URL末尾的空格
                        url = trim(url);
                    }
                }
                
                std::string replacement = "<a href=\"" + url + "\"";
                if (!title.empty()) {
                    replacement += " title=\"" + title + "\"";
                }
                replacement += ">" + linkText + "</a>";
                
                result.replace(pos, urlEnd - pos + 1, replacement);
            }
        }
        pos++;
    }
    
    return result;
}

std::string MarkdownConverter::parseImage(const std::string& text) {
    std::string result = text;
    size_t pos = 0;
    
    while ((pos = result.find("![", pos)) != std::string::npos) {
        size_t altEnd = result.find("]", pos + 2);
        if (altEnd != std::string::npos && result[altEnd + 1] == '(') {
            size_t urlStart = altEnd + 2;
            size_t urlEnd = result.find(")", urlStart);
            if (urlEnd != std::string::npos) {
                std::string altText = result.substr(pos + 2, altEnd - pos - 2);
                std::string url = result.substr(urlStart, urlEnd - urlStart);
                
                // 检查是否有title属性
                size_t titleStart = url.find("\"");
                std::string title = "";
                if (titleStart != std::string::npos) {
                    size_t titleEnd = url.find("\"", titleStart + 1);
                    if (titleEnd != std::string::npos) {
                        title = url.substr(titleStart + 1, titleEnd - titleStart - 1);
                        url = url.substr(0, titleStart);
                        // 去除URL末尾的空格
                        url = trim(url);
                    }
                }
                
                std::string replacement = "<img src=\"" + url + "\" alt=\"" + altText + "\"";
                if (!title.empty()) {
                    replacement += " title=\"" + title + "\"";
                }
                replacement += "/>";
                
                result.replace(pos, urlEnd - pos + 1, replacement);
            }
        }
        pos++;
    }
    
    return result;
}

std::string MarkdownConverter::parseCodeBlock(const std::vector<std::string>& codeLines) {
    std::string code;
    for (const auto& line : codeLines) {
        code += line + "\n";
    }
    
    // 转义HTML特殊字符
    std::string escaped;
    for (char c : code) {
        switch (c) {
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            case '&': escaped += "&amp;"; break;
            case '"': escaped += "&quot;"; break;
            case '\'': escaped += "&#39;"; break;
            default: escaped += c;
        }
    }
    
    return "<pre><code>" + escaped + "</code></pre>\n";
}

std::string MarkdownConverter::parseInlineCode(const std::string& text) {
    std::string result = text;
    size_t pos = 0;
    
    while ((pos = result.find("`", pos)) != std::string::npos) {
        size_t end = result.find("`", pos + 1);
        if (end != std::string::npos) {
            // 确保不是代码块的一部分（即不是```的情况）
            if ((pos > 0 && result[pos-1] == '`') || (end < result.size()-1 && result[end+1] == '`')) {
                pos = end + 1;
                continue;
            }
            
            std::string code = result.substr(pos + 1, end - pos - 1);
            // 转义HTML特殊字符
            std::string escaped;
            for (char c : code) {
                switch (c) {
                    case '<': escaped += "&lt;"; break;
                    case '>': escaped += "&gt;"; break;
                    case '&': escaped += "&amp;"; break;
                    case '"': escaped += "&quot;"; break;
                    case '\'': escaped += "&#39;"; break;
                    default: escaped += c;
                }
            }
            result.replace(pos, end - pos + 1, "<code>" + escaped + "</code>");
        } else {
            break;
        }
    }
    
    return result;
}

std::string MarkdownConverter::parseList(const std::vector<std::string>& listLines) {
    bool isOrdered = false;
    
    // 检查是否为有序列表
    if (std::isdigit(listLines[0][0]) && listLines[0].find('.') != std::string::npos) {
        isOrdered = true;
    }
    
    std::string listTag = isOrdered ? "ol" : "ul";
    std::string html = "<" + listTag + ">\n";
    
    for (const auto& line : listLines) {
        size_t contentStart;
        if (isOrdered) {
            contentStart = line.find(".") + 1;
            // 跳过可能的空格
            if (contentStart < line.size() && std::isspace(line[contentStart])) {
                contentStart++;
            }
        } else {
            // 查找无序列表标记后的空格
            contentStart = line.find_first_of(" ") + 1;
        }
        
        if (contentStart < line.size()) {
            std::string content = line.substr(contentStart);
            content = parseInlineElements(content);
            html += "  <li>" + content + "</li>\n";
        }
    }
    
    html += "</" + listTag + ">\n";
    return html;
}

std::string MarkdownConverter::parseBlockquote(const std::vector<std::string>& quoteLines) {
    std::string content;
    for (const auto& line : quoteLines) {
        if (line[0] == '>') {
            std::string lineContent = line.substr(1);
            if (!lineContent.empty() && lineContent[0] == ' ') {
                lineContent = lineContent.substr(1);
            }
            content += parseInlineElements(lineContent) + "\n";
        }
    }
    
    return "<blockquote>" + content + "</blockquote>\n";
}

bool MarkdownConverter::isHorizontalRule(const std::string& line) {
    // 检查是否是由三个或更多的 -、* 或 _ 组成的行，不包含其他字符
    std::string trimmed = trim(line);
    if (trimmed.length() < 3) return false;
    
    // 检查是否只包含相同的分隔符字符
    bool isAllDash = true, isAllAsterisk = true, isAllUnderscore = true;
    for (char c : trimmed) {
        if (c != '-') isAllDash = false;
        if (c != '*') isAllAsterisk = false;
        if (c != '_') isAllUnderscore = false;
    }
    
    return isAllDash || isAllAsterisk || isAllUnderscore;
}

bool MarkdownConverter::isEmptyLine(const std::string& line) {
    for (char c : line) {
        if (!std::isspace(c)) {
            return false;
        }
    }
    return true;
}

std::string MarkdownConverter::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) {
        return "";
    }
    
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}