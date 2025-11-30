#ifndef MARKDOWN_CONVERTER_H
#define MARKDOWN_CONVERTER_H

#include <string>
#include <vector>

class MarkdownConverter {
public:
    MarkdownConverter();
    ~MarkdownConverter();
    
    // 转换文件
    bool convertFile(const std::string& inputPath, const std::string& outputPath);
    
    // 转换字符串
    std::string convertString(const std::string& markdownContent);
    
private:
    // 解析Markdown内容
    std::string parseMarkdown(const std::string& markdownContent);
    
    // 解析标题
    std::string parseHeading(const std::string& line);
    
    // 解析段落
    std::string parseParagraph(const std::vector<std::string>& paragraphLines);
    
    // 解析行内元素（粗体、斜体、代码、链接、图片）
    std::string parseInlineElements(const std::string& text);
    
    // 解析超链接
    std::string parseLink(const std::string& text);
    
    // 解析图片
    std::string parseImage(const std::string& text);
    
    // 解析代码块
    std::string parseCodeBlock(const std::vector<std::string>& codeLines);
    
    // 解析行内代码
    std::string parseInlineCode(const std::string& text);
    
    // 解析列表
    std::string parseList(const std::vector<std::string>& listLines);
    
    // 解析引用块
    std::string parseBlockquote(const std::vector<std::string>& quoteLines);
    
    // 解析水平分割线
    bool isHorizontalRule(const std::string& line);
    
    // 处理内容块（标题、列表、段落等）
    std::string processContentBlock(const std::vector<std::string>& block);
    
    // 辅助函数：判断是否为空白行
    bool isEmptyLine(const std::string& line);
    
    // 辅助函数：去除字符串两端空白
    std::string trim(const std::string& str);
};

#endif // MARKDOWN_CONVERTER_H