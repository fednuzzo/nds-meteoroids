#pragma once

#include <cstdint>
#include <vector>

// Windows' icon file, .ico (NDS-METEOR-102): several square pictures of the
// same icon, one per size, in a single file. Each picture is kept as a PNG,
// which Windows reads from Vista on. Plain C++: the file is laid out here
// and tested without a window; the pictures are painted elsewhere.
//
// The file is a small header, one 16-byte entry per picture (its size and
// where its bytes are) and then the pictures one after the other, every
// number little-endian.

struct IcoPicture {
    int side = 0;                    // width and height, in pixels, from 1 to 256
    std::vector<std::uint8_t> png;   // the picture, as a PNG file
};

// The bytes of the .ico file holding the pictures, in the order given.
std::vector<std::uint8_t> makeIcoFile(const std::vector<IcoPicture>& pictures);
