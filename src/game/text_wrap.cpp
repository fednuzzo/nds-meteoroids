#include "text_wrap.h"

#include <sstream>

std::vector<std::string> wrapWords(std::string_view text, int maxWidth, const TextWidth& widthOf)
{
    std::vector<std::string> lines;
    std::istringstream words{std::string(text)};
    std::string word;
    std::string line;
    while (words >> word) {
        if (line.empty()) {
            line = word;
            continue;
        }
        const std::string longer = line + " " + word;
        if (widthOf(longer) <= maxWidth) {
            line = longer;
        } else {
            lines.push_back(line);
            line = word;
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}
