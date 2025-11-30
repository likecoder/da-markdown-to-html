#ifndef MARKDOWNCONVERTER_H
#define MARKDOWNCONVERTER_H

#include <string>
#include <vector>

class MarkdownConverter {
public:
    MarkdownConverter();
    ~MarkdownConverter();

    bool convertFile(const std::string& inputPath, const std::string& outputPath);
    std::string convertString(const std::string& markdown);

private:
    enum class BlockType {
        PARAGRAPH,
        HEADING,
        CODE_BLOCK,
        UNORDERED_LIST,
        ORDERED_LIST,
        QUOTE,
        HORIZONTAL_RULE,
        EMPTY
    };

    enum class InlineType {
        NORMAL,
        BOLD,
        ITALIC,
        CODE,
        LINK,
        IMAGE
    };

    BlockType determineBlockType(const std::string& line);
    std::string processBlock(const std::vector<std::string>& block, BlockType type);
    std::string processInline(const std::string& text);

    std::string processHeading(const std::string& line);
    std::string processParagraph(const std::vector<std::string>& lines);
    std::string processCodeBlock(const std::vector<std::string>& lines);
    std::string processUnorderedList(const std::vector<std::string>& lines);
    std::string processOrderedList(const std::vector<std::string>& lines);
    std::string processQuote(const std::vector<std::string>& lines);

    std::string escapeHtml(const std::string& text);
};

#endif // MARKDOWNCONVERTER_H
