//--------------------------------------------------------------
//! @file   AssetManager.cpp
//! @brief  アセット管理クラスの実装
//! @author 山﨑愛
//--------------------------------------------------------------
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/AssetRef.hpp>
#include <Tsukino/Engine/Asset/IAsset.hpp>
#include <Tsukino/Engine/Asset/IAssetLoader.hpp>
#include <Tsukino/Engine/Asset/Util/AssetHandleGenerator.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureLoader.hpp>
#include <Tsukino/Engine/Asset/Shader/ShaderLoader.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontLoader.hpp>
#include <Tsukino/Engine/Asset/Material/MaterialLoader.hpp>
#include <Tsukino/Engine/Asset/Audio/AudioLoader.hpp>
#include <Tsukino/Engine/Asset/Model/ModelLoader.hpp>
#include <Tsukino/Engine/Asset/Cubemap/CubemapLoader.hpp>
#include <Tsukino/Engine/Asset/Effect/EffectLoader.hpp>
#include <Tsukino/Engine/Asset/Effect/EffectImporter.hpp>

#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontImporter.hpp>
#include <Tsukino/Engine/Asset/Material/MaterialImporter.hpp>
#if !defined(TSUKINO_WITHOUT_MODEL_IMPORTER)
#include <Tsukino/Engine/Asset/Model/ModelImporter.hpp>
#endif
#include <Tsukino/Engine/Asset/Cubemap/CubemapImporter.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>

#include <filesystem>
// 名前空間 : Tsukino::Asset
namespace Tsukino::Asset {
    //--------------------------------------------------------------
    //! @brief デストラクタ
    //--------------------------------------------------------------
    AssetManager::~AssetManager() {
        StopAsyncWorkers();    // 裏のスレッドが m_assets を触らなくなってから片付ける
        m_assets.clear();      // AssetMapをクリア
        m_loaders.clear();     // ローダーリストをクリア
    }

    //--------------------------------------------------------------
    //! @brief AssetManagerを初期化する関数
    //--------------------------------------------------------------
    void AssetManager::Initialize() {
        //--------------------------------------------------------------
        // ローダー登録
        //--------------------------------------------------------------
        RegisterLoader(Tsukino::Core::CreateRef<ShaderLoader>());                   // シェーダローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<TextureLoader>(m_textureRules));    // テクスチャローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<DynamicFontLoader>());              // 動的フォントローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<AudioLoader>());                    // オーディオローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<ModelLoader>(this));                // モデルローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<MaterialLoader>(this));             // マテリアルローダー（.tmat）を登録
        RegisterLoader(Tsukino::Core::CreateRef<CubemapLoader>());                  // キューブマップローダーを登録
        RegisterLoader(Tsukino::Core::CreateRef<EffectLoader>());                   // エフェクトローダーを登録

        //--------------------------------------------------------------
        // インポーター登録
        //--------------------------------------------------------------
        // シェーダーはビルド時に変換済み（tsukino_shaders()）なので、インポーターは無い
        RegisterImporter(AssetType::Texture, Tsukino::Core::CreateRef<TextureImporter>(m_textureRules));    // テクスチャインポーターを登録
        RegisterImporter(AssetType::DynamicFont, Tsukino::Core::CreateRef<DynamicFontImporter>());          // 動的フォントインポーターの登録
#if !defined(TSUKINO_WITHOUT_MODEL_IMPORTER)
        RegisterImporter(AssetType::Model, Tsukino::Core::CreateRef<ModelImporter>(m_textureRules));    // モデルインポーターの登録
#else
        // Assimp の無いビルド（スマホなど）は .fbx / .obj を取り込めない。開発機で作ったキャッシュ（.tsm）を同梱して読む
#endif
        RegisterImporter(AssetType::Material, Tsukino::Core::CreateRef<MaterialImporter>());                // マテリアルインポーター（.tmat）の登録
        RegisterImporter(AssetType::Cubemap, Tsukino::Core::CreateRef<CubemapImporter>(m_textureRules));    // キューブマップインポーターを登録
        RegisterImporter(AssetType::Effect, Tsukino::Core::CreateRef<EffectImporter>());                    // エフェクトインポーターを登録
    }

    //--------------------------------------------------------------
    //! @brief アセットをロードする関数
    //--------------------------------------------------------------
    AssetHandle AssetManager::Load(const Tsukino::Core::Path& path) {
        //--------------------------------------------------------------
        // 既に同じパスをロード済みならそのハンドルを返す。
        //
        // これが無いと、同じモデルを使うエンティティを生成するたびに
        // キャッシュファイルの読み直し（cerealの全展開）と新しいハンドルの発行が
        // 走り、ModelSystem 側では別モデル扱いになって GPU バッファまで
        // 重複して作られてしまう（敵を大量に湧かせると致命的になる）。
        //--------------------------------------------------------------
        // ハンドルもこのキーから作るため、正規化はAssetHandleGeneratorへ集約する
        // （キャッシュのキーとハンドルの元が食い違うと、同じアセットに別ハンドルが出る）
        const std::string pathKey = AssetHandleGenerator::NormalizeKey(path.string());

        //--------------------------------------------------------------
        // ロード済みならそのハンドルを返す。別のスレッドが同じパスを読み込み中なら、
        // 終わるのを待ってから表を引き直す（失敗して登録されなければ、自分で読み直す）
        //--------------------------------------------------------------
        {
            std::unique_lock lock(m_mutex);
            for(;;) {
                auto cachedIt = m_pathToHandle.find(pathKey);
                if(cachedIt != m_pathToHandle.end())
                    return cachedIt->second;

                if(!m_loadingPaths.contains(pathKey))
                    break;

                m_loadFinished.wait(lock);
            }
            m_loadingPaths.insert(pathKey);
        }

        //--------------------------------------------------------------
        // どの経路で抜けても（失敗・例外を含む）読み込み中の印を外し、待っている側を起こす
        //--------------------------------------------------------------
        struct LoadingMarkGuard {
            AssetManager*      owner;
            const std::string& key;
            ~LoadingMarkGuard() {
                {
                    std::lock_guard lock(owner->m_mutex);
                    owner->m_loadingPaths.erase(key);
                }
                owner->m_loadFinished.notify_all();
            }
        } loadingMarkGuard{this, pathKey};

        return LoadUncached(path, pathKey);
    }

    //--------------------------------------------------------------
    //! @brief キャッシュに無いアセットを実際に読み込む関数
    //--------------------------------------------------------------
    //--------------------------------------------------------------
    //! @brief アセットを裏のスレッドでロードする関数
    //--------------------------------------------------------------
    std::shared_future<AssetHandle> AssetManager::LoadAsync(const Tsukino::Core::Path& path) {
        AsyncRequest                    request{path, {}};
        std::shared_future<AssetHandle> result = request.promise.get_future().share();

        {
            std::lock_guard lock(m_asyncMutex);
            if(m_asyncStopping) {
                request.promise.set_value(AssetHandle{});
                return result;
            }

            m_asyncRequests.push_back(std::move(request));

            // 音声の変換は別プロセスの完了待ちが長いので、2本あれば1本が塞がっていても次を読める
            constexpr int kAsyncWorkerCount = 2;
            while(static_cast<int>(m_asyncWorkers.size()) < kAsyncWorkerCount) {
                m_asyncWorkers.emplace_back([this]() { RunAsyncWorker(); });
            }
        }
        m_asyncWake.notify_one();
        return result;
    }

    //--------------------------------------------------------------
    //! @brief 裏のスレッドの本体。依頼を順に読み続ける関数
    //--------------------------------------------------------------
    void AssetManager::RunAsyncWorker() {
        while(true) {
            AsyncRequest request;
            {
                std::unique_lock lock(m_asyncMutex);
                m_asyncWake.wait(lock, [this]() { return m_asyncStopping || !m_asyncRequests.empty(); });
                if(m_asyncStopping)
                    return;
                request = std::move(m_asyncRequests.front());
                m_asyncRequests.pop_front();
            }

            // 例外をスレッドの外へ逃がすとプロセスごと落ちるので、失敗として渡す
            AssetHandle handle;
            try {
                handle = Load(request.path);
            } catch(const std::exception& e) {
                Tsukino::Core::Log::Error("AssetManager: Async load failed: " + request.path.string() + " (" + e.what() + ")");
            }
            request.promise.set_value(handle);
        }
    }

    //--------------------------------------------------------------
    //! @brief 裏のスレッドを止める関数
    //--------------------------------------------------------------
    void AssetManager::StopAsyncWorkers() {
        std::deque<AsyncRequest> cancelled;
        {
            std::lock_guard lock(m_asyncMutex);
            m_asyncStopping = true;
            cancelled.swap(m_asyncRequests);
        }
        m_asyncWake.notify_all();

        for(AsyncRequest& request : cancelled) {
            request.promise.set_value(AssetHandle{});
        }
        for(std::thread& worker : m_asyncWorkers) {
            worker.join();
        }
        m_asyncWorkers.clear();
    }

    AssetHandle AssetManager::LoadUncached(const Tsukino::Core::Path& path, const std::string& pathKey) {
        //--------------------------------------------------------------
        // 入力パスを basePath と fragment に分解
        //--------------------------------------------------------------
        auto [sourceBase, sourceFragment] = Tsukino::Core::Path::SplitPathAndFragment(path.string());
        Tsukino::Core::Path sourceBasePath(sourceBase);

        std::string ext  = Tsukino::Core::Path::ToLower(sourceBasePath.extension());    // 拡張子は必ずベースパスで判定
        AssetType   type = GetAssetTypeFromExtension(ext);

        // ConvertToCachePath は fragment を保持して返す
        Tsukino::Core::Path cachePathWithFragment = ConvertToCachePath(path);

        // ファイルI/Oは fragment なしのキャッシュパスで行う
        auto [cacheBase, cacheFragment] = Tsukino::Core::Path::SplitPathAndFragment(cachePathWithFragment.string());
        Tsukino::Core::Path cacheBasePath(cacheBase);

        //------------------------------------------------
        // Importer
        //------------------------------------------------
        auto importerIt   = m_importers.find(type);    // 対応するインポーターを検索
        bool usedOldCache = false;                     // 作り直さずに既存のキャッシュを使ったか
        if(importerIt != m_importers.end()) {
            //------------------------------------------------
            // インポートする種類で、キャッシュとソースが同じ実体なら、読むことも書くこともしない。
            // ソースをキャッシュとして読んだり、インポートでソースを上書きしたりするのを防ぐ
            // （.dfont や .ktx のようにソースとキャッシュの拡張子が同じ物で起こり得る）。
            // 音やシェーダーのようにインポートせずソースを直接読む種類は対象外
            //------------------------------------------------
            if(Tsukino::IO::FileSystem::IsSameFile(Tsukino::IO::FileSystem::GetAssetRootPath() / sourceBasePath, cacheBasePath)) {
                Tsukino::Core::Log::Error("AssetManager: The cache path points to the source file itself. Not loading: " + path.string()
                                          + " (cache: " + cacheBasePath.string() + ")");
                return AssetHandle::Invalid();
            }

            bool shouldImport = false;    // インポートが必要かどうかのフラグ

            if(!Tsukino::IO::FileSystem::Exists(cacheBasePath)) {
                shouldImport = true;
            } else {
                Tsukino::Core::Path baseDir    = Tsukino::IO::FileSystem::GetAssetRootPath();
                Tsukino::Core::Path sourceFull = baseDir / sourceBasePath;

                if(!Tsukino::IO::FileSystem::Exists(sourceFull)) {
                    // ソースファイルが存在しない（.gitignoreで除外されているなど）
                    // キャッシュをそのまま使用する
                    shouldImport = false;
                } else {
                    // ソースとキャッシュの更新日時を比較
                    auto sourceTime = Tsukino::IO::FileSystem::GetLastWriteTime(sourceFull);
                    auto cacheTime  = Tsukino::IO::FileSystem::GetLastWriteTime(cacheBasePath);

                    //------------------------------------------------
                    // ソース本体だけでなく、そのアセットが取り込んでいる
                    // ファイルの更新も見る。
                    //
                    // 共通の定義を直しても、それを取り込んでいる本体の日時は変わらないため、
                    // 本体だけを見ていると古いキャッシュが使われ続ける
                    //------------------------------------------------
                    for(const Tsukino::Core::Path& dependency : importerIt->second->CollectDependencies(sourceBasePath)) {
                        if(!Tsukino::IO::FileSystem::Exists(dependency))
                            continue;

                        auto dependencyTime = Tsukino::IO::FileSystem::GetLastWriteTime(dependency);
                        if(dependencyTime > sourceTime)
                            sourceTime = dependencyTime;
                    }

                    if(sourceTime > cacheTime) {
                        // ソースまたは依存ファイルが更新されているので再インポートが必要
                        Tsukino::Core::Log::Info("Asset updated. Re-importing: " + path.string());
                        shouldImport = true;
                    } else if(importerIt->second->IsCacheOutdated(sourceBasePath, cacheBasePath)) {
                        // インポートの設定が変わった（日時では気付けない）
                        Tsukino::Core::Log::Info("Import settings changed. Re-importing: " + path.string());
                        shouldImport = true;
                    }
                }
            }

            if(shouldImport) {
                Tsukino::Core::Path cacheDir = Tsukino::IO::FileSystem::GetAssetRootPath() / m_cacheFolderName;

                // 失敗しても即座には抜けない。古いキャッシュが残っていれば
                // それで読み込みを続行できるため。キャッシュも無ければ
                // 下の Loader が失敗して Invalid が返る
                if(!importerIt->second->Import(sourceBasePath, cacheDir)) {
                    Tsukino::Core::Log::Error("AssetManager: Import failed: " + path.string());
                }
            } else {
                usedOldCache = Tsukino::IO::FileSystem::Exists(Tsukino::IO::FileSystem::GetAssetRootPath() / sourceBasePath);
            }
        }

        //------------------------------------------------
        // Loader
        //------------------------------------------------
        auto loadFromCache = [&]() -> Tsukino::Core::Ref<IAsset> {
            for(auto& loader : m_loaders) {
                if(!loader->CanLoad(cacheBasePath.extension()))
                    continue;
                // ローダーには fragment 付きで渡す
                if(Tsukino::Core::Ref<IAsset> asset = loader->Load(cachePathWithFragment))
                    return asset;
            }
            return nullptr;
        };

        Tsukino::Core::Ref<IAsset> asset = loadFromCache();

        //------------------------------------------------
        // ソースより新しいキャッシュでも、エンジンの更新でキャッシュの形式
        // （MaterialData のシリアライズなど）が変わると読めなくなる。
        // 更新日時だけでは気付けないので、読めなかったときはソースから
        // 1度だけ作り直して読み直す
        //------------------------------------------------
        if(!asset && usedOldCache) {
            Tsukino::Core::Log::Warn("AssetManager: The cache could not be read (the format may have changed). Re-importing: " + path.string());
            if(importerIt->second->Import(sourceBasePath, Tsukino::IO::FileSystem::GetAssetRootPath() / m_cacheFolderName))
                asset = loadFromCache();
        }

        if(!asset)
            return AssetHandle::Invalid();

        AssetHandle handle = AssetHandleGenerator::GenerateFromKey(pathKey);
        asset->SetHandle(handle);

        // 作り終えてから表へ入れる（他のスレッドの Get が作りかけを見ないように）
        std::lock_guard lock(m_mutex);
        m_assets.insert({handle.Value(), asset});
        m_pathToHandle.insert({pathKey, handle});
        return handle;
    }

    //--------------------------------------------------------------
    //! @brief 任意のアセットハンドルからアセットを取得する関数
    //--------------------------------------------------------------
    Tsukino::Core::Ref<IAsset> AssetManager::Get(AssetHandle handle) {
        std::lock_guard lock(m_mutex);
        auto            it = m_assets.find(handle.Value());
        return it != m_assets.end() ? it->second : nullptr;
    }

    //--------------------------------------------------------------
    //! @brief アセットハンドルが存在するか確認する関数
    //--------------------------------------------------------------
    bool AssetManager::Exists(AssetHandle handle) {
        std::lock_guard lock(m_mutex);
        return m_assets.contains(handle.Value());
    }

    //--------------------------------------------------------------
    //! @brief テクスチャのインポートの規則を追加する関数
    //--------------------------------------------------------------
    void AssetManager::SetTextureImportRule(const std::string& pathPrefix, const TextureImportRule& rule) {
        m_textureRules->Add(pathPrefix, rule);
    }

    //--------------------------------------------------------------
    //! @brief 読み込み時に捨てるテクスチャの上位ミップの段数を設定する関数
    //--------------------------------------------------------------
    void AssetManager::SetTextureMipSkip(u32 mipSkip) {
        m_textureRules->SetMipSkip(mipSkip);
    }

    //--------------------------------------------------------------
    //! @brief テクスチャの圧縮をどの端末の GPU に合わせるかを設定する関数
    //--------------------------------------------------------------
    void AssetManager::SetTextureTarget(TextureTarget target) {
        m_textureRules->SetTarget(target);
    }

    //--------------------------------------------------------------
    //! @brief キャッシュを置くフォルダの名前を設定する関数
    //--------------------------------------------------------------
    void AssetManager::SetCacheFolderName(const std::string& name) {
        m_cacheFolderName = name.empty() ? std::string("Cache") : name;
    }

    //--------------------------------------------------------------
    //! @brief インポーターを登録する関数
    //--------------------------------------------------------------
    void AssetManager::RegisterImporter(AssetType type, Tsukino::Core::Ref<IAssetImporter> importer) {
        if(!importer) {
            Tsukino::Core::Log::Error(std::format("AssetManager::RegisterImporter - Importer is null for AssetType {}", (int)type));
            return;
        }

        if(m_importers.contains(type)) {
            Tsukino::Core::Log::Warn(std::format("AssetManager::RegisterImporter - Importer for AssetType {} is already registered. Overwriting.", (int)type));
        }

        m_importers[type] = std::move(importer);
        Tsukino::Core::Log::Info(std::format("Registered importer for AssetType {}", (int)type));
    }

    //--------------------------------------------------------------
    //! @brief アセットを登録する関数
    //--------------------------------------------------------------
    void AssetManager::RegisterAsset(AssetHandle handle, Tsukino::Core::Ref<IAsset> asset) {
        std::lock_guard lock(m_mutex);
        m_assets.insert({handle.Value(), std::move(asset)});
    }

    //--------------------------------------------------------------
    //! @brief ローダーを登録する関数
    //--------------------------------------------------------------
    void AssetManager::RegisterLoader(Tsukino::Core::Ref<IAssetLoader> loader) {
        m_loaders.push_back(std::move(loader));
    }

    //--------------------------------------------------------------
    //! @brief  拡張子からアセットの種類を取得する関数
    //--------------------------------------------------------------
    AssetType AssetManager::GetAssetTypeFromExtension(const std::string& ext) {
        static const std::unordered_map<std::string, AssetType> extensionToAssetType = {
            {".png",     AssetType::Texture    },
            {".jpg",     AssetType::Texture    },
            {".jpeg",    AssetType::Texture    },
            {".bmp",     AssetType::Texture    },
            {".tga",     AssetType::Texture    },
            {".dds",     AssetType::Texture    },
            {".ktx",     AssetType::Texture    },

            {".sc",      AssetType::Shader     }, // bgfx のシェーダー（ビルド時に変換済み）

            {".obj",     AssetType::Model      },
            {".fbx",     AssetType::Model      },
            {".gltf",    AssetType::Model      },
            {".glb",     AssetType::Model      },
            {".tsm",     AssetType::Model      },

            {".wav",     AssetType::Audio      },
            {".mp3",     AssetType::Audio      },
            {".flac",    AssetType::Audio      },

            {".dfont",   AssetType::DynamicFont},

            {".tmat",    AssetType::Material   },

            {".cubemap", AssetType::Cubemap    },
            {".tcc",     AssetType::Cubemap    },

            {".efk",     AssetType::Effect     },
            {".efkefc",  AssetType::Effect     },
        };

        if(auto it = extensionToAssetType.find(ext); it != extensionToAssetType.end())
            return it->second;

        return AssetType::None;
    }

    //--------------------------------------------------------------
    //! @brief  ソースパスからキャッシュパスに変換する関数
    //--------------------------------------------------------------
    Tsukino::Core::Path AssetManager::ConvertToCachePath(const Tsukino::Core::Path& sourcePath) {
        static const std::unordered_map<std::string, std::string> extensionMap = {
            {".png",     ".ktx"   },
            {".jpg",     ".ktx"   },
            {".jpeg",    ".ktx"   },
            {".tga",     ".ktx"   },
            {".bmp",     ".ktx"   },
            {".dds",     ".ktx"   },
            {".ktx",     ".ktx"   },

            {".obj",     ".tsm"   },
            {".fbx",     ".tsm"   },
            {".gltf",    ".tsm"   },
            {".glb",     ".tsm"   },
            {".tsm",     ".tsm"   },

            // Cubemap
            {".cubemap", ".tcc"   },
            {".tcc",     ".tcc"   },

            {".efk",     ".efk"   },
            {".efkefc",  ".efkefc"},
        };

        auto [sourceBase, sourceFragment] = Tsukino::Core::Path::SplitPathAndFragment(sourcePath.string());
        Tsukino::Core::Path sourceBasePath(sourceBase);

        //--------------------------------------------------------------
        // bgfx のシェーダー（.sc）はキャッシュを作らない。ビルド時に変換した結果が
        // ソースの隣（形式ごとのフォルダ）にあるので、それを直接読む
        //--------------------------------------------------------------
        const std::string sourceExt = Tsukino::Core::Path::ToLower(sourceBasePath.extension());
        if(sourceExt == ".sc")
            return ShaderLoader::ToBinaryPath(Tsukino::IO::FileSystem::GetAssetRootPath() / sourceBasePath);

        // 音（.wav / .mp3 / .flac）も変換しない。ソースをそのまま読む
        if(GetAssetTypeFromExtension(sourceExt) == AssetType::Audio)
            return Tsukino::IO::FileSystem::GetAssetRootPath() / sourceBasePath;

        // 絶対パス(エンジン自身が所有するTools/やTsukino.BuiltIn/Assetsなど、
        // GetEngineAssetRootPath()経由で解決されたもの)の場合、そのまま
        // GetAssetRootPath() / "Cache" / sourceBasePath とすると、std::filesystem::path の
        // 標準セマンティクスにより絶対パスであるsourceBasePathへ丸ごと置き換わってしまい、
        // エンジンのソースツリー内にキャッシュを書き込んでしまう。
        // それを防ぐため、絶対パスの場合はエンジンルートからの相対パスに変換してから
        // Cache/ 以下に組み込む(相対パスのまま渡される通常のゲームアセットは対象外で挙動は変わらない)。
        // ToCacheRelativePath は必ず相対パスを返すので、エンジンの素材がジャンクションなどで
        // エンジンルートの外を指していても、キャッシュは Cache/ の下に作られる
        Tsukino::Core::Path cacheRelativeSource = Tsukino::IO::FileSystem::ToCacheRelativePath(sourceBasePath);

        Tsukino::Core::Path cacheBasePath = Tsukino::IO::FileSystem::GetAssetRootPath() / m_cacheFolderName / cacheRelativeSource;

        std::string ext = Tsukino::Core::Path::ToLower(sourceBasePath.extension());
        if(auto it = extensionMap.find(ext); it != extensionMap.end()) {
            cacheBasePath.replace_extension(it->second);
        }

        if(sourceFragment.empty()) {
            return cacheBasePath;
        }

        return Tsukino::Core::Path(cacheBasePath.string() + "#" + sourceFragment);
    }

    //--------------------------------------------------------------------
    // パスからアセットを読んでハンドルを得る（AssetRefのload_minimalから呼ばれる）
    //--------------------------------------------------------------------
    AssetHandle ResolveAssetRefPath(AssetManager& assetManager, const std::string& path) {
        return assetManager.Load(Tsukino::Core::Path(path));
    }

}    // namespace Tsukino::Asset
