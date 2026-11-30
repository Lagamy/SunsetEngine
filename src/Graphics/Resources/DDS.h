#pragma once
#include <cstdint>
#include <span>
#include "Texture.h"

namespace Graphics
{
/*
Decodes the first mip level of a DXT1, DXT3 or DXT5 `DDS ` file to an RGBA8 Texture, not uploaded yet (the mip chain is made by Texture::create) and with a Texture's default filter and wrap. bytes_ starts at the file and may go on past it.
The sides must be multiples of 4. Throws std::runtime_error if the bytes are not such a file.
*/
Texture decodeDDS(std::span<const uint8_t> bytes_);
}
