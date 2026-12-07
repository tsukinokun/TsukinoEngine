//----------------------------------------------------------------------------
//! @file   DataTable.hpp
//! @brief  JSON のマスターデータを id で引ける表
//! @detail 敵・アイテム・ステージなどの定義を、JSON の配列から読みます。
//!         TryLoadJson と違い、項目の書き忘れや型の間違いを既定値で通さず、どの行が悪いかを示して失敗します。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/typedef.hpp>

#include <cereal/archives/json.hpp>
#include <cereal/types/string.hpp>
#include <cereal/types/vector.hpp>

#include <exception>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// 名前空間 : Tsukino::IO
namespace Tsukino::IO {

    //! DataTable の内側だけで使う物です。
    namespace DataTableDetail {
        //! 行の型の load を呼びます（RowReader の中では、メンバーの load に隠れて見つからないため）。
        //! @param  [in,out] archive アーカイブ
        //! @param  [out]    row     行
        template <class Archive, class TRow>
        void CallLoad(Archive& archive, TRow& row) {
            load(archive, row);
        }

        //! 1行を読み、失敗したら行の id を添えて投げ直す型です。
        template <class TRow>
        struct RowReader {
            TRow row{};    // 読んだ行

            //! 1行を読みます。
            //! @param  [in,out] archive アーカイブ
            template <class Archive>
            void load(Archive& archive) {
                std::string id = "(no id)";
                try {
                    archive(cereal::make_nvp("id", id));
                    CallLoad(archive, row);
                } catch(const std::exception& e) {
                    throw std::runtime_error("row '" + id + "': " + e.what());
                }
                row.id = std::move(id);
            }
        };
    }    // namespace DataTableDetail

    //! JSON の配列から読み、id で引ける表です。
    //! @tparam TRow 行の型。std::string id を持ち、同じ名前空間に load(Archive&, TRow&) があること（id は表が読む）
    template <class TRow>
    class DataTable {
    public:
        //! ファイルから読みます。失敗したら表を変えず、理由をログへ出します。
        //! @param  [in] path ファイルのパス
        //! @param  [in] key  ルートの項目の名前（値は行の配列）
        //! @return 読めたか。
        bool Load(const std::string& path, const char* key) {
            const Tsukino::Core::Path filePath(path);
            if(!FileSystem::Exists(filePath)) {
                return Fail(path + ": file not found");
            }
            return LoadFromText(FileSystem::ReadText(filePath), key, path);
        }

        //! ファイルから読んだ行を、今の行の後ろに足します（表を何枚かに分けて書くとき）。失敗したら表を変えず、理由をログへ出します。
        //! @param  [in] path ファイルのパス
        //! @param  [in] key  ルートの項目の名前（値は行の配列）
        //! @return 読めたか。前からある行と id が重なっていても失敗になる。
        bool Append(const std::string& path, const char* key) {
            const Tsukino::Core::Path filePath(path);
            if(!FileSystem::Exists(filePath)) {
                return Fail(path + ": file not found");
            }
            return Read(FileSystem::ReadText(filePath), key, path, m_rows, m_indices);
        }

        //! 文字列から読みます。失敗したら表を変えず、理由をログへ出します。
        //! @param  [in] text       JSON の文字列
        //! @param  [in] key        ルートの項目の名前（値は行の配列）
        //! @param  [in] sourceName ログに出す名前
        //! @return 読めたか。
        bool LoadFromText(const std::string& text, const char* key, const std::string& sourceName) {
            return Read(text, key, sourceName, {}, {});
        }

        //! id から行の番号を探します。
        //! @param  [in] id 行の id
        //! @return 行の番号（無ければ空）
        [[nodiscard]] std::optional<u32> IndexOf(const std::string& id) const {
            const auto found = m_indices.find(id);
            return found == m_indices.end() ? std::nullopt : std::optional<u32>(found->second);
        }

        //! id から行を探します。
        //! @param  [in] id 行の id
        //! @return 行（無ければ nullptr）
        [[nodiscard]] const TRow* Find(const std::string& id) const {
            const auto index = IndexOf(id);
            return index ? &m_rows[*index] : nullptr;
        }

        //! すべての行を返します。
        //! @return 行の並び（ファイルに書かれた順）
        [[nodiscard]] const std::vector<TRow>& Rows() const noexcept { return m_rows; }

        //! 最後の読み込みが失敗した理由を返します。
        //! @return 理由（成功していれば空）
        [[nodiscard]] const std::string& Error() const noexcept { return m_error; }

    private:
        //! 失敗の理由を覚え、ログへ出します。
        //! @param  [in] error 理由
        //! @return 常に false。
        bool Fail(std::string error) {
            m_error = std::move(error);
            Tsukino::Core::Log::Error("DataTable: " + m_error + ". The table is left unchanged.");
            return false;
        }

        //! 文字列から行を読み、rows の後ろに足した物を表にします。失敗したら表を変えません。
        //! @param  [in] text       JSON の文字列
        //! @param  [in] key        ルートの項目の名前（値は行の配列）
        //! @param  [in] sourceName ログに出す名前
        //! @param  [in] rows       前に置く行
        //! @param  [in] indices    前に置く行の、id から番号
        //! @return 読めたか。
        bool Read(const std::string& text, const char* key, const std::string& sourceName, std::vector<TRow> rows, std::unordered_map<std::string, u32> indices) {
            std::vector<DataTableDetail::RowReader<TRow>> readers;
            try {
                std::istringstream       stream(text);
                cereal::JSONInputArchive archive(stream);
                archive(cereal::make_nvp(key, readers));
            } catch(const std::exception& e) {
                return Fail(sourceName + ": " + e.what());
            }

            for(auto& reader : readers) {
                if(!indices.emplace(reader.row.id, static_cast<u32>(rows.size())).second) {
                    return Fail(sourceName + ": row '" + reader.row.id + "': the id is used twice");
                }
                rows.push_back(std::move(reader.row));
            }
            m_rows    = std::move(rows);
            m_indices = std::move(indices);
            m_error.clear();
            return true;
        }

        std::vector<TRow>                    m_rows;       // 行
        std::unordered_map<std::string, u32> m_indices;    // id から行の番号
        std::string                          m_error;      // 最後に失敗した理由
    };

}    // namespace Tsukino::IO
