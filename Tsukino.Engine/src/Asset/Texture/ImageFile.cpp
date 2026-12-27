//----------------------------------------------------------------------------
//! @file   ImageFile.cpp
//! @brief  画像ファイルの画素を CPU で読む処理の実装
//----------------------------------------------------------------------------
#include <Tsukino/Engine/Asset/Texture/ImageFile.hpp>
#include "ImageCodec.hpp"

#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

// 名前空間 Tsukino::Asset
namespace Tsukino::Asset {

    //----------------------------------------------------------------------------
    //! 画像ファイルの画素を読みます。
    //----------------------------------------------------------------------------
    bool LoadImagePixels(const Tsukino::Core::Path& path, ImagePixels& out) {
        const std::vector<u8> data = Tsukino::IO::FileSystem::ReadBinary(path);
        Detail::Rgba8Image    image;
        if(data.empty() || !Detail::DecodeImage(data.data(), data.size(), image)) {
            Tsukino::Core::Log::Error("LoadImagePixels: Failed to read " + path.string() + ". Check that the file exists and is png, jpg, tga or bmp.");
            return false;
        }
        out = {image.width, image.height, std::move(image.pixels)};
        return true;
    }

    //----------------------------------------------------------------------------
    //! 画像の一部を切り出して、大きさを変えます。
    //----------------------------------------------------------------------------
    ImagePixels ResizeImagePixels(const ImagePixels& source, u32 x, u32 y, u32 width, u32 height, u32 newWidth, u32 newHeight) {
        x      = std::min(x, source.width);
        y      = std::min(y, source.height);
        width  = std::min(width, source.width - x);
        height = std::min(height, source.height - y);

        Detail::Rgba8Image part;
        part.width  = width;
        part.height = height;
        part.pixels.resize(static_cast<std::size_t>(width) * height * 4);
        for(u32 row = 0; row < height; ++row) {
            const u8* from = source.pixels.data() + (static_cast<std::size_t>(y + row) * source.width + x) * 4;
            std::copy_n(from, static_cast<std::size_t>(width) * 4, part.pixels.data() + static_cast<std::size_t>(row) * width * 4);
        }
        Detail::Rgba8Image result = Detail::ResizeImage(part, newWidth, newHeight, true);
        return {result.width, result.height, std::move(result.pixels)};
    }

}    // namespace Tsukino::Asset
