#include "ico_file.h"

namespace {

void putWord(std::vector<std::uint8_t>& bytes, std::uint32_t value)
{
    bytes.push_back(static_cast<std::uint8_t>(value & 0xFFu));
    bytes.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xFFu));
}

void putLong(std::vector<std::uint8_t>& bytes, std::uint32_t value)
{
    putWord(bytes, value & 0xFFFFu);
    putWord(bytes, (value >> 16u) & 0xFFFFu);
}

constexpr std::uint32_t headerSize = 6;
constexpr std::uint32_t entrySize = 16;

} // namespace

std::vector<std::uint8_t> makeIcoFile(const std::vector<IcoPicture>& pictures)
{
    std::vector<std::uint8_t> bytes;

    // The header: reserved, the kind of file (1 is an icon), how many pictures.
    putWord(bytes, 0);
    putWord(bytes, 1);
    putWord(bytes, static_cast<std::uint32_t>(pictures.size()));

    // One entry per picture. A side of 256 is written as 0.
    std::uint32_t offset = headerSize + entrySize * static_cast<std::uint32_t>(pictures.size());
    for (const IcoPicture& picture : pictures) {
        const auto side = static_cast<std::uint8_t>(picture.side >= 256 ? 0 : picture.side);
        bytes.push_back(side);  // width
        bytes.push_back(side);  // height
        bytes.push_back(0);     // colours in a palette: none
        bytes.push_back(0);     // reserved
        putWord(bytes, 1);      // colour planes
        putWord(bytes, 32);     // bits per pixel
        const auto length = static_cast<std::uint32_t>(picture.png.size());
        putLong(bytes, length);
        putLong(bytes, offset);
        offset += length;
    }

    // The pictures themselves.
    for (const IcoPicture& picture : pictures) {
        bytes.insert(bytes.end(), picture.png.begin(), picture.png.end());
    }
    return bytes;
}
