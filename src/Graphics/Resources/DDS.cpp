#include "DDS.h"
#include <cstring>
#include <format>
#include <stdexcept>

namespace Graphics
{
/*
Writes the RGB of the color block of a DXT3 or DXT5 block (8 bytes: two RGB565 end values and 16 2-bit indices) into one 4x4 block of a width_ wide RGBA8 image; the alpha is left as it is. It always uses the 4-color mode (BC2, BC3),
whatever the order of the end values.
*/
static void decodeColorBlock(const uint8_t* pBlock_, uint8_t* pPixels_, uint32_t width_)
{
	uint16_t end0 = static_cast<uint16_t>(pBlock_[0] | (pBlock_[1] << 8));
	uint16_t end1 = static_cast<uint16_t>(pBlock_[2] | (pBlock_[3] << 8));
	uint8_t colors[4][3];
	for(int e = 0; e < 2; e++)
	{
		uint16_t end = e == 0 ? end0 : end1;
		uint8_t r = static_cast<uint8_t>((end >> 11) & 31);
		uint8_t g = static_cast<uint8_t>((end >> 5) & 63);
		uint8_t b = static_cast<uint8_t>(end & 31);
		colors[e][0] = static_cast<uint8_t>((r << 3) | (r >> 2));
		colors[e][1] = static_cast<uint8_t>((g << 2) | (g >> 4));
		colors[e][2] = static_cast<uint8_t>((b << 3) | (b >> 2));
	}
	for(int c = 0; c < 3; c++)
	{
		colors[2][c] = static_cast<uint8_t>((2 * colors[0][c] + colors[1][c]) / 3);
		colors[3][c] = static_cast<uint8_t>((colors[0][c] + 2 * colors[1][c]) / 3);
	}
	uint32_t indices = static_cast<uint32_t>(pBlock_[4] | (pBlock_[5] << 8) | (pBlock_[6] << 16) | (pBlock_[7] << 24));

	for(int i = 0; i < 16; i++)
	{
		uint8_t* pPixel = pPixels_ + 4 * ((i / 4) * static_cast<size_t>(width_) + (i % 4));
		std::memcpy(pPixel, colors[(indices >> (2 * i)) & 3], 3);
	}
}

/* Decodes one 4x4 block of DXT3 (BC2, 16 bytes) into RGBA8 pixels of a width_ wide image: 16 4-bit alpha values (0 to 15, scaled to 0 to 255), then a color block. */
static void decodeBlockDXT3(const uint8_t* pBlock_, uint8_t* pPixels_, uint32_t width_)
{
	decodeColorBlock(pBlock_ + 8, pPixels_, width_);
	for(int i = 0; i < 16; i++)
	{
		uint8_t alpha = (pBlock_[i / 2] >> (4 * (i % 2))) & 15;
		pPixels_[4 * ((i / 4) * static_cast<size_t>(width_) + (i % 4)) + 3] = static_cast<uint8_t>(alpha * 17);
	}
}

/*
Decodes one 4x4 block of DXT5 (BC3, 16 bytes) into RGBA8 pixels of a width_ wide image. The first 8 bytes are the alpha: two end values and 16 3-bit indices (8 levels, or 6 plus 0 and 255 when the first end value is not larger); the next
8 a color block.
*/
static void decodeBlockDXT5(const uint8_t* pBlock_, uint8_t* pPixels_, uint32_t width_)
{
	uint8_t alpha[8] = {pBlock_[0], pBlock_[1]};
	if(alpha[0] > alpha[1])
	{
		for(int i = 1; i < 7; i++) alpha[1 + i] = static_cast<uint8_t>(((7 - i) * alpha[0] + i * alpha[1]) / 7);
	}
	else
	{
		for(int i = 1; i < 5; i++) alpha[1 + i] = static_cast<uint8_t>(((5 - i) * alpha[0] + i * alpha[1]) / 5);
		alpha[6] = 0;
		alpha[7] = 255;
	}
	uint64_t alphaIndices = 0;
	std::memcpy(&alphaIndices, pBlock_ + 2, 6);

	decodeColorBlock(pBlock_ + 8, pPixels_, width_);
	for(int i = 0; i < 16; i++)
	{
		pPixels_[4 * ((i / 4) * static_cast<size_t>(width_) + (i % 4)) + 3] = alpha[(alphaIndices >> (3 * i)) & 7];
	}
}

/*
Decodes one 4x4 block of DXT1 (BC1, 8 bytes) into RGBA8 pixels of a width_ wide image: two RGB565 end values and 16 2-bit indices. When the first end value is larger than the second there are 4 colors (the 2 between at 1/3 and 2/3);
otherwise 3 colors (the middle one is the average) and index 3 is fully transparent black (standard BC1).
*/
static void decodeBlockDXT1(const uint8_t* pBlock_, uint8_t* pPixels_, uint32_t width_)
{
	uint16_t end0 = static_cast<uint16_t>(pBlock_[0] | (pBlock_[1] << 8));
	uint16_t end1 = static_cast<uint16_t>(pBlock_[2] | (pBlock_[3] << 8));
	uint8_t colors[4][4];
	for(int e = 0; e < 2; e++)
	{
		uint16_t end = e == 0 ? end0 : end1;
		uint8_t r = static_cast<uint8_t>((end >> 11) & 31);
		uint8_t g = static_cast<uint8_t>((end >> 5) & 63);
		uint8_t b = static_cast<uint8_t>(end & 31);
		colors[e][0] = static_cast<uint8_t>((r << 3) | (r >> 2));
		colors[e][1] = static_cast<uint8_t>((g << 2) | (g >> 4));
		colors[e][2] = static_cast<uint8_t>((b << 3) | (b >> 2));
		colors[e][3] = 255;
	}
	for(int c = 0; c < 3; c++)
	{
		if(end0 > end1)
		{
			colors[2][c] = static_cast<uint8_t>((2 * colors[0][c] + colors[1][c]) / 3);
			colors[3][c] = static_cast<uint8_t>((colors[0][c] + 2 * colors[1][c]) / 3);
		}
		else
		{
			colors[2][c] = static_cast<uint8_t>((colors[0][c] + colors[1][c]) / 2);
			colors[3][c] = 0;
		}
	}
	colors[2][3] = 255;
	colors[3][3] = end0 > end1 ? 255 : 0;
	uint32_t indices = static_cast<uint32_t>(pBlock_[4] | (pBlock_[5] << 8) | (pBlock_[6] << 16) | (pBlock_[7] << 24));

	for(int i = 0; i < 16; i++)
	{
		uint8_t* pPixel = pPixels_ + 4 * ((i / 4) * static_cast<size_t>(width_) + (i % 4));
		std::memcpy(pPixel, colors[(indices >> (2 * i)) & 3], 4);
	}
}

/* The DDS header is the plain 124-byte one after the magic (no DX10 extension): height at +12, width at +16, the four-character code at +84, the first mip level at +128. */
Texture decodeDDS(std::span<const uint8_t> bytes_)
{
	if(bytes_.size() < 128 || std::memcmp(bytes_.data(), "DDS ", 4) != 0)
	{
		throw std::runtime_error("DDS: not a DDS file.");
	}
	bool dxt1 = std::memcmp(bytes_.data() + 84, "DXT1", 4) == 0;
	bool dxt3 = std::memcmp(bytes_.data() + 84, "DXT3", 4) == 0;
	if(!dxt1 && !dxt3 && std::memcmp(bytes_.data() + 84, "DXT5", 4) != 0)
	{
		throw std::runtime_error("DDS: the format is none of DXT1, DXT3 and DXT5.");
	}
	size_t blockBytes = dxt1 ? 8 : 16;
	uint32_t height;
	uint32_t width;
	std::memcpy(&height, bytes_.data() + 12, 4);
	std::memcpy(&width, bytes_.data() + 16, 4);
	if(width == 0 || height == 0 || width % 4 != 0 || height % 4 != 0)
	{
		throw std::runtime_error(std::format("DDS: the size {}x{} is not read.", width, height));
	}
	/* Compared in blocks, so that a huge size in the header can't wrap the byte count around. */
	if(static_cast<size_t>(width / 4) * (height / 4) > (bytes_.size() - 128) / blockBytes)
	{
		throw std::runtime_error(std::format("DDS: a {}x{} image does not fit in the {} bytes.", width, height, bytes_.size()));
	}

	Texture texture(width, height, 4);
	const uint8_t* pData = bytes_.data() + 128;
	for(uint32_t by = 0; by < height / 4; by++)
	{
		for(uint32_t bx = 0; bx < width / 4; bx++)
		{
			const uint8_t* pBlock = pData + blockBytes * (static_cast<size_t>(by) * (width / 4) + bx);
			uint8_t* pPixels = texture.pixels.data() + 4 * (static_cast<size_t>(by) * 4 * width + bx * 4);
			if(dxt1) decodeBlockDXT1(pBlock, pPixels, width);
			else if(dxt3) decodeBlockDXT3(pBlock, pPixels, width);
			else decodeBlockDXT5(pBlock, pPixels, width);
		}
	}
	return texture;
}
}
