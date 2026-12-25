/*
 * Portions of this file are based on the PopCap Games Framework
 * Copyright (C) 2005-2009 PopCap Games, Inc.
 *
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later AND LicenseRef-PopCap
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#define XMD_H

#include "Common.h"
#include "FileSystem.h"
#include "ImageLib.h"
#include "png.h"
#include "stb_image.h"
#include <cstdio>
#include <vector>
#include <math.h>
#include <array>
#include <cctype>
#include <memory>
#include <string_view>
#include "paklib/PakInterface.h"


using namespace ImageLib;
using namespace std::string_view_literals;

Image::Image()
{
	mWidth = 0;
	mHeight = 0;
}

Image::~Image() = default;

int	Image::GetWidth()
{
	return mWidth;
}

int	Image::GetHeight()
{
	return mHeight;
}

uint32_t* Image::GetBits()
{
	return mBits.get();
}

// PNG Pak Support

static void png_pak_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
	png_size_t check;

	/* fread() returns 0 on error, so it is OK to store this in a png_size_t
	* instead of an int, which is what fread() actually returns.
	*/
	check = (png_size_t)p_fread(data, 1, static_cast<int>(length),
		(PFILE*)png_get_io_ptr(png_ptr));

	if (check != length)
	{
		png_error(png_ptr, "Read Error");
	}
}

Image* GetPNGImage(const std::string& theFileName)
{
	png_structp png_ptr;
	png_infop info_ptr;
	png_uint_32 width, height;
	PFILE *fp;

	if ((fp = p_fopen(theFileName.c_str(), "rb")) == nullptr)
		return nullptr;

	png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING,
	  nullptr, nullptr, nullptr);
	png_set_read_fn(png_ptr, (png_voidp)fp, png_pak_read_data);

	if (png_ptr == nullptr)
	{
		p_fclose(fp);
		return nullptr;
	}

	/* Allocate/initialize the memory for image information.  REQUIRED. */
	info_ptr = png_create_info_struct(png_ptr);
	if (info_ptr == nullptr)
	{
		p_fclose(fp);
		png_destroy_read_struct(&png_ptr, (png_infopp)nullptr, (png_infopp)nullptr);
		return nullptr;
	}

   /* Set error handling if you are using the setjmp/longjmp method (this is
    * the normal method of doing things with libpng).  REQUIRED unless you
    * set up your own error handlers in the png_create_read_struct() earlier.
    */

	// must be volatile: assigned after setjmp, read in the error path after longjmp
	png_bytep* volatile row_pointers = nullptr;
	uint32_t* volatile aBits = nullptr;

	if (setjmp(png_jmpbuf(png_ptr)))
	{
		/* Free all of the memory associated with the png_ptr and info_ptr */
		png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)nullptr);
		p_fclose(fp);
		delete[] (png_bytep*)row_pointers;
		delete[] (uint32_t*)aBits;
		/* If we get here, we had a problem reading the file */
		return nullptr;
	}

	png_read_info(png_ptr, info_ptr);
	png_get_IHDR(png_ptr, info_ptr, &width, &height, nullptr, nullptr,
	   nullptr, nullptr, nullptr);

	png_set_expand(png_ptr);
	if constexpr (std::endian::native == std::endian::big)
	{
		png_set_filler(png_ptr, 0xff, PNG_FILLER_BEFORE);
	}
	else
	{
		png_set_filler(png_ptr, 0xff, PNG_FILLER_AFTER);
		png_set_bgr(png_ptr);
	}
	png_set_palette_to_rgb(png_ptr);
	png_set_gray_to_rgb(png_ptr);

	row_pointers = new png_bytep[height];
	aBits = new uint32_t[static_cast<size_t>(width) * height + 1];
	for (uint32_t i = 0; i < height; i++)
	{
		row_pointers[i] = (png_bytep)(aBits + i*width);
	}
	png_read_image(png_ptr, row_pointers);

	/* read rest of file, and get additional chunks in info_ptr - REQUIRED */
	png_read_end(png_ptr, info_ptr);

	/* clean up after the read, and free any memory allocated - REQUIRED */
	png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)nullptr);

	/* close the file */
	p_fclose(fp);
	delete[] row_pointers;

	Image* anImage = new Image();
	anImage->mWidth = width;
	anImage->mHeight = height;
	anImage->mBits.reset(aBits);

	return anImage;
}

Image* GetTGAImage(const std::string& theFileName)
{
	auto aTGAFile = OpenPakFile(theFileName.c_str(), "rb");
	if (!aTGAFile)
		return nullptr;

	uint8_t aHeaderIDLen;
	p_fread(&aHeaderIDLen, sizeof(uint8_t), 1, aTGAFile.get());

	uint8_t aColorMapType;
	p_fread(&aColorMapType, sizeof(uint8_t), 1, aTGAFile.get());

	uint8_t anImageType;
	p_fread(&anImageType, sizeof(uint8_t), 1, aTGAFile.get());

	uint16_t aFirstEntryIdx;
	p_fread(&aFirstEntryIdx, sizeof(uint16_t), 1, aTGAFile.get());
	aFirstEntryIdx = Sexy::FromLE16(aFirstEntryIdx);

	uint16_t aColorMapLen;
	p_fread(&aColorMapLen, sizeof(uint16_t), 1, aTGAFile.get());
	aColorMapLen = Sexy::FromLE16(aColorMapLen);

	uint8_t aColorMapEntrySize;
	p_fread(&aColorMapEntrySize, sizeof(uint8_t), 1, aTGAFile.get());

	uint16_t anXOrigin;
	p_fread(&anXOrigin, sizeof(uint16_t), 1, aTGAFile.get());
	anXOrigin = Sexy::FromLE16(anXOrigin);

	uint16_t aYOrigin;
	p_fread(&aYOrigin, sizeof(uint16_t), 1, aTGAFile.get());
	aYOrigin = Sexy::FromLE16(aYOrigin);

	uint16_t anImageWidth;
	p_fread(&anImageWidth, sizeof(uint16_t), 1, aTGAFile.get());
	anImageWidth = Sexy::FromLE16(anImageWidth);

	uint16_t anImageHeight;
	p_fread(&anImageHeight, sizeof(uint16_t), 1, aTGAFile.get());
	anImageHeight = Sexy::FromLE16(anImageHeight);

	uint8_t aBitCount = 32;
	p_fread(&aBitCount, sizeof(uint8_t), 1, aTGAFile.get());

	uint8_t anImageDescriptor = 8 | (1<<5);
	p_fread(&anImageDescriptor, sizeof(uint8_t), 1, aTGAFile.get());

	if ((aBitCount != 32) ||
		(anImageDescriptor != (8 | (1<<5))))
		return nullptr;

	Image* anImage = new Image();

	anImage->mWidth = anImageWidth;
	anImage->mHeight = anImageHeight;
	anImage->mBits = std::make_unique<uint32_t[]>(static_cast<size_t>(anImageWidth) * anImageHeight + 1);

	p_fread(anImage->mBits.get(), 4, anImage->mWidth*anImage->mHeight, aTGAFile.get());

	// TGA stores BGRA in LE; on BE need to byteswap each pixel
	if constexpr (std::endian::native == std::endian::big)
	{
		uint32_t* ptr = anImage->mBits.get();
		for (int i = 0; i < anImageWidth * anImageHeight; i++, ptr++)
			*ptr = Sexy::ByteSwap32(*ptr);
	}

	return anImage;
}

int ReadBlobBlock(PFILE* fp, uint8_t* data)
{
	uint8_t aCount = 0;
	p_fread(&aCount, sizeof(uint8_t), 1, fp);
	p_fread(data, sizeof(uint8_t), aCount, fp);
	return aCount;
}

Image* GetGIFImage(const std::string& theFileName)
{
	#define BitSet(byte,bit)  (((byte) & (bit)) == (bit))
	#define LSBFirstOrder(x,y)  (((y) << 8) | (x))

	int
		opacity;

	int i;

	uint8_t *p;

	uint8_t
		background,			// background color index in the global colormap
		c,
		flag,				// packed flag byte
		header[1664],
		magick[12];

	std::unique_ptr<uint8_t[]> global_colormap;

	unsigned int
		global_colors;

	/*
	Open image file.
	*/

	auto fp = OpenPakFile(theFileName.c_str(), "rb");

	if (fp == nullptr)
		return nullptr;
	/*
	Determine if this is a GIF file.
	*/
	p_fread(magick, sizeof(uint8_t), 6, fp.get());

	// a valid GIF file starts with a "GIF87" or "GIF89" signature
	if (((strncmp((char*)magick, "GIF87", 5) != 0) && (strncmp((char*)magick, "GIF89", 5) != 0)))
		return nullptr;

	global_colors = 0;

	uint16_t pw;  // image width
	uint16_t ph;  // image height

	// read the 7-byte logical screen descriptor
	p_fread(&pw, sizeof(short), 1, fp.get());
	p_fread(&ph, sizeof(short), 1, fp.get());
	pw = Sexy::FromLE16(pw);
	ph = Sexy::FromLE16(ph);
	p_fread(&flag, sizeof(uint8_t), 1, fp.get());
	p_fread(&background, sizeof(uint8_t), 1, fp.get());  // only meaningful when a global colormap exists
	p_fread(&c, sizeof(uint8_t), 1, fp.get());  // pixel aspect ratio

	if (BitSet(flag, 0x80))  // global colormap present
	{
		/*
		opacity global colormap.
		*/
		global_colors = 1 << ((flag & 0x07) + 1);  // lowest 3 bits give N; table size = 2^(N+1)
		global_colormap = std::make_unique<uint8_t[]>(3 * global_colors);  // 3 bytes per color, RGB

		p_fread(global_colormap.get(), sizeof(uint8_t), 3 * global_colors, fp.get());
	}

	opacity = (-1);

	for (; ; )
	{
		if (p_fread(&c, sizeof(uint8_t), 1, fp.get()) == 0)
			break;  // on read error or EOF, bail out and return nullptr

		if (c == ';')
			break;  /* terminator */
		if (c == '!')
		{
			/*
			GIF Extension block.
			*/
			p_fread(&c, sizeof(uint8_t), 1, fp.get());  // read the extension label

			switch (c)
			{
			case 0xf9:
			{
				/*
				Read Graphics Control extension.
				*/
				while (ReadBlobBlock(fp.get(), header) > 0);

				if ((header[0] & 0x01) == 1)
					opacity = header[3];
				break;
			}
			case 0xfe:
			{
				/*
				Read/Discard Comment extension.
				*/
				while (ReadBlobBlock(fp.get(), header) > 0);
				break;
			}
			case 0xff:
			{
				/*
				Read Netscape Loop extension.
				*/
				ReadBlobBlock(fp.get(), header);
				while (ReadBlobBlock(fp.get(), header) > 0);
				break;
			}
			default:
			{
				while (ReadBlobBlock(fp.get(), header) > 0);
				break;
			}
			}
		}

		if (c != ',')  // not an image descriptor
			continue;

		uint16_t pagex;
		uint16_t pagey;
		uint16_t width;
		uint16_t height;
		int colors;
		bool interlaced;

		p_fread(&pagex, sizeof(short), 1, fp.get());
		p_fread(&pagey, sizeof(short), 1, fp.get());
		p_fread(&width, sizeof(short), 1, fp.get());
		p_fread(&height, sizeof(short), 1, fp.get());
		pagex = Sexy::FromLE16(pagex);
		pagey = Sexy::FromLE16(pagey);
		width = Sexy::FromLE16(width);
		height = Sexy::FromLE16(height);
		p_fread(&flag, sizeof(uint8_t), 1, fp.get());

		colors = !BitSet(flag, 0x80) ? global_colors : 1 << ((flag & 0x07) + 1);  // use the local colormap if present, else the global one
		auto colortable = std::make_unique<uint32_t[]>(colors);

		interlaced = BitSet(flag, 0x40);

		if ((width == 0) || (height == 0))
			return nullptr;
		if (!BitSet(flag, 0x80))
		{
			/*
			Use global colormap.
			*/
			p = global_colormap.get();
			for (i = 0; i < (int)colors; i++)
			{
				int r = *p++;
				int g = *p++;
				int b = *p++;

				colortable[i] = 0xFF000000 | (r << 16) | (g << 8) | (b);
			}
		}
		else
		{
			/*
			Read local colormap.
			*/
			auto colormap = std::make_unique<uint8_t[]>(3 * colors);

			[[maybe_unused]] int pos = p_ftell(fp.get());

			p_fread(colormap.get(), sizeof(uint8_t), 3 * colors, fp.get());

			p = colormap.get();
			for (i = 0; i < (int)colors; i++)
			{
				int r = *p++;
				int g = *p++;
				int b = *p++;

				colortable[i] = 0xFF000000 | (r << 16) | (g << 8) | (b);
			}
		}

		global_colormap.reset();

constexpr const int MaxStackSize = 4096;
constexpr const int NullCode = -1;

		int
			available,
			bits,
			code,
			clear,
			code_mask,
			code_size,
			count,
			end_of_information,
			in_code,
			offset,
			old_code,
			pass,
			y;

		int
			x;

		unsigned int
			datum;

		std::unique_ptr<short[]> prefix;

		uint8_t
			data_size,
			first,
			* top_stack;

		std::unique_ptr<uint8_t[]>
			packet,
			pixel_stack,
			suffix;

		/*
		Allocate decoder tables.
		*/

		packet = std::make_unique<uint8_t[]>(256);
		prefix = std::make_unique<short[]>(MaxStackSize);
		suffix = std::make_unique<uint8_t[]>(MaxStackSize);
		pixel_stack = std::make_unique<uint8_t[]>(MaxStackSize + 1);

		/*
		Initialize GIF data stream decoder.
		*/
		p_fread(&data_size, sizeof(uint8_t), 1, fp.get());
		if (data_size < 2 || data_size > 11)
			return nullptr;
		clear = 1 << data_size;
		end_of_information = clear + 1;
		available = clear + 2;
		old_code = NullCode;
		code_size = data_size + 1;
		code_mask = (1 << code_size) - 1;
		for (code = 0; code < clear; code++)
		{
			prefix[code] = 0;
			suffix[code] = (uint8_t)code;
		}
		/*
		Decode GIF pixel stream.
		*/
		datum = 0;
		bits = 0;
		c = 0;
		count = 0;
		first = 0;
		offset = 0;
		pass = 0;
		top_stack = pixel_stack.get();

		uint32_t* aBits = new uint32_t[static_cast<size_t>(width) * height + 1];

		uint8_t* c = nullptr;

		for (y = 0; y < (int)height; y++)
		{
			uint32_t* q = aBits + offset * width;



			for (x = 0; x < (int)width; )
			{
				if (top_stack == pixel_stack.get())
				{
					if (bits < code_size)
					{
						/*
						Load bytes until there is enough bits for a code.
						*/
						if (count == 0)
						{
							/*
							Read a new data block.
							*/
							[[maybe_unused]] int pos = p_ftell(fp.get());

							count = ReadBlobBlock(fp.get(), packet.get());
							if (count <= 0)
								break;
							c = packet.get();
						}
						datum += (*c) << bits;
						bits += 8;
						c++;
						count--;
						continue;
					}
					/*
					Get the next code.
					*/
					code = datum & code_mask;
					datum >>= code_size;
					bits -= code_size;
					/*
					Interpret the code
					*/
					if ((code > available) || (code == end_of_information))
						break;
					if (code == clear)
					{
						/*
						Reset decoder.
						*/
						code_size = data_size + 1;
						code_mask = (1 << code_size) - 1;
						available = clear + 2;
						old_code = NullCode;
						continue;
					}
					if (old_code == NullCode)
					{
						*top_stack++ = suffix[code];
						old_code = code;
						first = (uint8_t)code;
						continue;
					}
					in_code = code;
					if (code >= available)
					{
						*top_stack++ = first;
						code = old_code;
					}
					while (code >= clear)
					{
						*top_stack++ = suffix[code];
						code = prefix[code];
					}
					first = suffix[code];
					/*
					Add a new string to the string table,
					*/
					if (available >= MaxStackSize)
						break;
					*top_stack++ = first;
					prefix[available] = old_code;
					suffix[available] = first;
					available++;
					if (((available & code_mask) == 0) && (available < MaxStackSize))
					{
						code_size++;
						code_mask += available;
					}
					old_code = in_code;
				}
				/*
				Pop a pixel off the pixel stack.
				*/
				top_stack--;

				int index = (*top_stack);

				*q = colortable[index];

				if (index == opacity)
					*q = 0;

				x++;
				q++;
			}

			if (!interlaced)
				offset++;
			else
			{
				switch (pass)
				{
				case 0:
				default:
				{
					offset += 8;
					if (offset >= height)
					{
						pass++;
						offset = 4;
					}
					break;
				}
				case 1:
				{
					offset += 8;
					if (offset >= height)
					{
						pass++;
						offset = 2;
					}
					break;
				}
				case 2:
				{
					offset += 4;
					if (offset >= height)
					{
						pass++;
						offset = 1;
					}
					break;
				}
				case 3:
				{
					offset += 2;
					break;
				}
				}
			}

			if (x < width)
				break;
		}

		Image* anImage = new Image();

		anImage->mWidth = width;
		anImage->mHeight = height;
		anImage->mBits.reset(aBits);

		//TODO: Change for animation crap
		return anImage;
	}

	return nullptr;
}

// JPEG decoding uses stb_image (public domain, imagelib/stb_image.h). Writing JPEG is not supported any more: the game
// never writes JPEG files.
bool ImageLib::WriteJPEGImage(const std::string&, Image*)
{
	return false;
}

Image* GetJPEGImage(const std::string& theFileName)
{
	PFILE* fp = p_fopen(theFileName.c_str(), "rb");
	if (fp == nullptr)
		return nullptr;

	p_fseek(fp, 0, SEEK_END);
	const long size = p_ftell(fp);
	p_fseek(fp, 0, SEEK_SET);
	if (size <= 0)
	{
		p_fclose(fp);
		return nullptr;
	}

	std::vector<unsigned char> data(static_cast<size_t>(size));
	const bool read_ok = p_fread(data.data(), 1, static_cast<int>(size), fp) == static_cast<size_t>(size);
	p_fclose(fp);
	if (!read_ok)
		return nullptr;

	int w = 0, h = 0, channels = 0;
	unsigned char* pixels = stbi_load_from_memory(data.data(), static_cast<int>(size), &w, &h, &channels, 4);
	if (pixels == nullptr || w <= 0 || h <= 0)
	{
		if (pixels != nullptr)
			stbi_image_free(pixels);
		return nullptr;
	}

	auto* bits = new uint32_t[static_cast<size_t>(w) * static_cast<size_t>(h) + 1];
	for (size_t i = 0; i < static_cast<size_t>(w) * static_cast<size_t>(h); ++i)
	{
		const unsigned char* px = pixels + i * 4;  // RGBA; a JPEG has no alpha, so it is opaque
		bits[i] = 0xFF000000u | (uint32_t(px[0]) << 16) | (uint32_t(px[1]) << 8) | uint32_t(px[2]);
	}
	stbi_image_free(pixels);

	Image* anImage = new Image();
	anImage->mWidth = w;
	anImage->mHeight = h;
	anImage->mBits.reset(bits);
	return anImage;
}

bool ImageLib::gAutoLoadAlpha = true;
bool ImageLib::gIgnoreJPEG2000Alpha = true;

using ImageLoader = Image* (*)(const std::string&);
using ImageExtEntry = std::pair<std::string_view, ImageLoader>;
static constexpr std::array<ImageExtEntry, 4> kImageExts = {
	ImageExtEntry{ ".png"sv, GetPNGImage },
	ImageExtEntry{ ".jpg"sv, GetJPEGImage },
	ImageExtEntry{ ".gif"sv, GetGIFImage },
	ImageExtEntry{ ".tga"sv, GetTGAImage },
};

static bool EqualsIgnoreCase(std::string_view theLeft, std::string_view theRight)
{
	if (theLeft.size() != theRight.size())
		return false;

	for (size_t i = 0; i < theLeft.size(); i++)
	{
		const uint8_t aLeftChar = static_cast<uint8_t>(theLeft[i]);
		const uint8_t aRightChar = static_cast<uint8_t>(theRight[i]);
		if (std::tolower(aLeftChar) != std::tolower(aRightChar))
			return false;
	}

	return true;
}

static bool CheckSinglePath(std::string_view thePath)
{
	if (thePath.empty())
		return false;

	if (gPakInterface && gPakInterface->Contains(thePath))
		return true;

	return Sexy::ResourceFileExists(thePath);
}

static bool FastFileExists(std::string_view thePath)
{
	if (thePath.empty())
		return false;

	const auto aFilePath = Sexy::PathFromU8(thePath);
	if (aFilePath.has_extension())
		return CheckSinglePath(thePath);

	std::string aCandidate(thePath);
	const auto aBaseLen = aCandidate.size();
	for (const auto& [aExt, _] : kImageExts)
	{
		aCandidate.resize(aBaseLen);
		aCandidate.append(aExt);
		if (CheckSinglePath(aCandidate))
			return true;
	}

	return false;
}

static Image* TryLoadByExt(const std::string& theBaseName, std::string_view theExt)
{
	for (const auto& [aKnownExt, aLoader] : kImageExts)
	{
		if (theExt.empty() || EqualsIgnoreCase(theExt, aKnownExt))
		{
			if (Image* aImage = aLoader(theBaseName + std::string(aKnownExt)))
				return aImage;
		}
	}
	return nullptr;
}

static void ComposeAlpha(Image* theImage, Image* theAlphaImage)
{
	if (theImage->mWidth != theAlphaImage->mWidth ||
		theImage->mHeight != theAlphaImage->mHeight)
		return;

	uint32_t* aDstBits = theImage->mBits.get();
	const uint32_t* aSrcBits = theAlphaImage->mBits.get();
	const int aSize = theImage->mWidth * theImage->mHeight;

	for (int i = 0; i < aSize; i++)
		aDstBits[i] = (aDstBits[i] & 0x00FFFFFF) | ((aSrcBits[i] & 0xFF) << 24);
}

static void ApplyAlphaAsImage(Image* theImage, uint32_t theBaseColor)
{
	uint32_t* aBits = theImage->mBits.get();
	const int aSize = theImage->mWidth * theImage->mHeight;

	for (int i = 0; i < aSize; i++)
		aBits[i] = theBaseColor | ((aBits[i] & 0xFF) << 24);
}

Image* ImageLib::GetImage(const std::string& theFilename, bool lookForAlphaImage, uint32_t theAlphaComposeColor)
{
	if (!gAutoLoadAlpha)
		lookForAlphaImage = false;

	const auto aLastSlashPos = theFilename.rfind('/');
	const auto aLastDotPos = theFilename.rfind('.');

	std::string_view anExt;
	std::string aFilename;

	if (aLastDotPos != std::string::npos &&
		(aLastSlashPos == std::string::npos || aLastDotPos > aLastSlashPos))
	{
		anExt = std::string_view(theFilename).substr(aLastDotPos);
		aFilename = theFilename.substr(0, aLastDotPos);
	}
	else
		aFilename = theFilename;

	// Load image, trying each supported format
	Image* anImage = TryLoadByExt(aFilename, anExt);

	// Probe alpha images with fast existence check
	std::unique_ptr<Image> anAlphaImage;
	if (lookForAlphaImage)
	{
		const auto slashEnd = (aLastSlashPos != std::string::npos) ? aLastSlashPos + 1 : 0;
		const std::string alphaPath1 = theFilename.substr(0, slashEnd) + "_" +
			theFilename.substr(slashEnd);

		if (FastFileExists(alphaPath1))
			anAlphaImage.reset(GetImage(alphaPath1, false));

		if (!anAlphaImage)
		{
			const std::string alphaPath2 = theFilename + "_";
			if (FastFileExists(alphaPath2))
				anAlphaImage.reset(GetImage(alphaPath2, false));
		}
	}

	// Compose alpha channel with image
	if (anAlphaImage)
	{
		if (anImage)
		{
			ComposeAlpha(anImage, anAlphaImage.get());
		}
		else
		{
			anImage = anAlphaImage.release();
			ApplyAlphaAsImage(anImage, theAlphaComposeColor);
		}
	}

	return anImage;
}
