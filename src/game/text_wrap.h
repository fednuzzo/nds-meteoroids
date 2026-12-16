#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>

// Breaking text into lines that fit a width, at the spaces between words:
// for the objectives' descriptions and the missions' briefings.
// Plain C++: no raylib here, so it can be tested without a window. How wide
// a piece of text is comes from the caller: in the game raylib measures it,
// in the tests a stand-in does.

// How wide `text` is drawn, in pixels.
using TextWidth = std::function<int(const std::string& text)>;

// The lines of `text`, each no wider than `maxWidth` as `widthOf` measures
// it, broken between words. A word wider than a whole line stands on a line
// of its own. Runs of spaces count as one; no line starts or ends with a
// space. Empty text gives no lines.
std::vector<std::string> wrapWords(std::string_view text, int maxWidth, const TextWidth& widthOf);
