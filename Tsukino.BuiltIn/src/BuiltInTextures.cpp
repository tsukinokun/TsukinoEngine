//--------------------------------------------------------------
//! @file   BuiltInTextures.cpp
//! @brief  ビルトインテクスチャ集約クラスの実装
//--------------------------------------------------------------
#include <Tsukino/BuiltIn/BuiltInTextures.hpp>

#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>
#include <Tsukino/Engine/Asset/Util/AssetHandleGenerator.hpp>

#include <memory>
// 名前空間 : Tsukino::BuiltIn
namespace Tsukino::BuiltIn {
    namespace {
        constexpr uint32_t kWhiteSize = 4;    // 白い画像の一辺のピクセル数（1 だと縮小の補間で端が欠けることがあるため少し持つ）
    }

    //--------------------------------------------------------------
    //! @brief ビルトインテクスチャを作ります。
    //--------------------------------------------------------------
    void BuiltInTextures::Initialize(Tsukino::Asset::AssetManager* assetManager) {
        // 白一色はファイルを置くより作るほうが速く、配布物にも足さずに済むため、メモリ上で作って登録する
        auto texture    = std::make_shared<Tsukino::Asset::TextureAsset>();
        texture->width  = kWhiteSize;
        texture->height = kWhiteSize;
        texture->format = Tsukino::GraphicsCommon::TextureFormat::RGBA8;
        texture->pixels.assign(static_cast<size_t>(kWhiteSize) * kWhiteSize * 4, 0xFF);
        texture->mips.push_back({0, kWhiteSize * 4});

        // ファイルを持たないので、パスと重ならない名前を識別キーにする
        white = Tsukino::Asset::AssetHandleGenerator::GenerateFromKey("tsukino.builtin|texture|white");
        texture->SetHandle(white);
        assetManager->RegisterAsset(white, texture);
    }
}    // namespace Tsukino::BuiltIn
