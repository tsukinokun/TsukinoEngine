//--------------------------------------------------------------
//! @file   DynamicFontLoader.cpp
//! @brief  動的フォントアセットローダーの実装
//! @author 山﨑愛
//--------------------------------------------------------------
#include <Tsukino/Engine/Asset/Font/DynamicFontLoader.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontAsset.hpp>

#include <Tsukino/Core/Log.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// 名前空間 Tsukino::Asset
namespace Tsukino::Asset {
    //--------------------------------------------------------------
    //! @brief 対応する拡張子か判定する関数
    //--------------------------------------------------------------
    bool DynamicFontLoader::CanLoad(const std::string& ext) const {
        return ext == ".dfont";
    }

    //--------------------------------------------------------------
    //! @brief .dfont キャッシュファイルを読み込み DynamicFontAsset を生成する関数
    //--------------------------------------------------------------
    Tsukino::Core::Ref<IAsset> DynamicFontLoader::Load(const Tsukino::Core::Path& path) {
        const std::vector<std::uint8_t> bytes = Tsukino::IO::FileSystem::ReadBinary(path);
        if(bytes.empty()) {
            Tsukino::Core::Log::Error("Failed to open dfont: " + path.string());
            return nullptr;
        }
        //--------------------------------------------------------------
        // フォーマット: [u32 faceNameLen][faceName utf-8 bytes][float pixelSize][u32 fontDataLen][fontData bytes]
        //
        // 長さはファイルに書かれた値なので、そのまま確保に使わない。壊れたキャッシュや
        // テキストの .dfont（ソース）を読んだとき、先頭の文字が巨大な長さに化けて
        // ギガバイト単位の確保要求になる。確保の前に「残りのバイト数に収まるか」を確かめる
        //--------------------------------------------------------------
        std::size_t offset    = 0;
        auto        remaining = [&]() { return bytes.size() - offset; };
        auto        readU32   = [&](std::uint32_t& value) {
            if(remaining() < sizeof(value))
                return false;
            std::memcpy(&value, bytes.data() + offset, sizeof(value));
            offset += sizeof(value);
            return true;
        };

        std::uint32_t faceNameLen = 0;
        if(!readU32(faceNameLen)) {
            Tsukino::Core::Log::Error("Invalid dfont (header): " + path.string());
            return nullptr;
        }
        if(faceNameLen > remaining()) {
            Tsukino::Core::Log::Error("Invalid dfont (faceName): " + path.string() + " (length " + std::to_string(faceNameLen)
                                      + " exceeds the remaining " + std::to_string(remaining()) + " bytes)");
            return nullptr;
        }
        std::string faceName(reinterpret_cast<const char*>(bytes.data() + offset), faceNameLen);
        offset += faceNameLen;

        float pixelSize = 0.0f;
        if(remaining() < sizeof(pixelSize)) {
            Tsukino::Core::Log::Error("Invalid dfont (pixelSize): " + path.string());
            return nullptr;
        }
        std::memcpy(&pixelSize, bytes.data() + offset, sizeof(pixelSize));
        offset += sizeof(pixelSize);
        if(!std::isfinite(pixelSize) || pixelSize <= 0.0f) {
            Tsukino::Core::Log::Error("Invalid dfont (pixelSize): " + path.string() + " (value " + std::to_string(pixelSize) + ")");
            return nullptr;
        }

        std::uint32_t fontDataLen = 0;
        if(!readU32(fontDataLen)) {
            Tsukino::Core::Log::Error("Invalid dfont (fontDataLen): " + path.string());
            return nullptr;
        }
        if(fontDataLen > remaining()) {
            Tsukino::Core::Log::Error("Invalid dfont (fontData): " + path.string() + " (length " + std::to_string(fontDataLen)
                                      + " exceeds the remaining " + std::to_string(remaining()) + " bytes)");
            return nullptr;
        }
        std::vector<std::uint8_t> fontData(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                                           bytes.begin() + static_cast<std::ptrdiff_t>(offset + fontDataLen));

        //--------------------------------------------------------------
        // DynamicFontAsset 生成
        //--------------------------------------------------------------
        Tsukino::Core::Ref<DynamicFontAsset> asset = Tsukino::Core::CreateRef<DynamicFontAsset>();
        asset->faceName                            = std::move(faceName);
        asset->pixelSize                           = pixelSize;
        asset->fontFileData                        = std::move(fontData);

        return asset;
    }

}    // namespace Tsukino::Asset
