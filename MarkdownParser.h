#ifndef MARKDOWNPARSER_H
#define MARKDOWNPARSER_H

#include <string>
#include <vector>
#include <fstream>

class MarkdownParser {
public:
    MarkdownParser();
    ~MarkdownParser();

    // 转换整个Markdown文件到HTML
    bool convertFile(const std::string& inputPath, const std::string& outputPath);

    // 转换Markdown字符串到HTML
    std::string convertString(const std::string& markdown);

private:
    // 将多行文本转换为HTML
    std::string convertLinesToHtml(const std::vector<std::string>& lines);

    // 解析单行文本
    std::string parseLine(const std::string& line);

    // 解析段落
    std::string parseParagraph(const std::vector<std::string>& lines);

    // 解析标题
    std::string parseHeading(const std::string& line);

    // 解析列表
    std::string parseList(const std::vector<std::string>& lines, int& index);

    // 解析引用块
    std::string parseBlockquote(const std::vector<std::string>& lines, int& index);

    // 解析代码块
    std::string parseCodeBlock(const std::vector<std::string>& lines, int& index);

    // 解析水平分割线
    std::string parseHorizontalRule(const std::string& line);

    // 解析行内元素（粗体、斜体、链接、图片、行内代码）
    std::string parseInlineElements(const std::string& text);

    // 解析粗体文本
    std::string parseBold(const std::string& text);

    // 解析斜体文本
    std::string parseItalic(const std::string& text);

    // 解析链接
    std::string parseLinks(const std::string& text);

    // 解析图片
    std::string parseImages(const std::string& text);

    // 解析行内代码
    std::string parseInlineCode(const std::string& text);

    // 检查是否为空行
    bool isEmptyLine(const std::string& line);

    // 检查是否为标题行
    bool isHeadingLine(const std::string& line);

    // 检查是否为列表项
    bool isListItem(const std::string& line);

    // 检查是否为引用块
    bool isBlockquote(const std::string& line);

    // 检查是否为代码块开始
    bool isCodeBlockStart(const std::string& line);

    // 检查是否为水平分割线
    bool isHorizontalRule(const std::string& line);

    // 去除字符串两端的空格
    std::string trim(const std::string& str);
};

#endif // MARKDOWNPARSER_H
