//----------------------------------------------------------------------------
//! @file   Random.hpp
//! @brief  再現できる擬似乱数
//! @detail 同じ種からは、どの OS・コンパイラでも必ず同じ列が出る乱数（PCG32）です。
//!         std::uniform_int_distribution などは処理系ごとに結果が変わるため、範囲の抽選も自前で行います。
//!         リプレイ・セーブ・自動生成のように、後から同じ結果を再現したい場面で使います。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/typedef.hpp>

#include <cereal/cereal.hpp>

#include <cstddef>
#include <utility>

// 名前空間 : Tsukino::Core::Math
namespace Tsukino::Core::Math {

    //! 種から必ず同じ列が出る乱数です。値としてコピー・比較・保存できます。
    //! @note   暗号には使わないこと
    class Random {
    public:
        //! 種を指定して作ります。
        //! @param  [in] seed   種
        //! @param  [in] stream 系列の番号。同じ種でも番号が違えば別の列になる
        explicit Random(u64 seed = 0, u64 stream = 0) noexcept
            : m_increment((stream << 1u) | 1u) {
            NextU32();
            m_state += seed;
            NextU32();
        }

        //! 32 ビットの乱数を返します。
        //! @return 乱数
        u32 NextU32() noexcept {
            const u64 old     = m_state;
            m_state           = old * 6364136223846793005ULL + m_increment;
            const u32 shifted = static_cast<u32>(((old >> 18u) ^ old) >> 27u);
            const u32 rotate  = static_cast<u32>(old >> 59u);
            return (shifted >> rotate) | (shifted << ((32u - rotate) & 31u));
        }

        //! 0 以上 count 未満の整数を、偏りなく返します。
        //! @param  [in] count 個数（0 なら常に 0 を返す）
        //! @return 乱数
        u32 NextIndex(u32 count) noexcept {
            if(count == 0) {
                return 0;
            }
            // 単純な剰余は小さい値に偏るので、端数の範囲に入ったら引き直す
            const u32 threshold = (0u - count) % count;
            for(;;) {
                const u32 value = NextU32();
                if(value >= threshold) {
                    return value % count;
                }
            }
        }

        //! min 以上 max 以下の整数を返します。
        //! @param  [in] min 下限
        //! @param  [in] max 上限（min より小さければ min を返す）
        //! @return 乱数
        i32 NextInt(i32 min, i32 max) noexcept {
            if(max <= min) {
                return min;
            }
            const u32 count = static_cast<u32>(max) - static_cast<u32>(min) + 1u;
            // count が 0 になるのは、32 ビットの全範囲を指定されたとき
            const u32 offset = count == 0 ? NextU32() : NextIndex(count);
            return static_cast<i32>(static_cast<u32>(min) + offset);
        }

        //! 0 以上 1 未満の小数を返します。
        //! @return 乱数
        float NextFloat() noexcept { return static_cast<float>(NextU32() >> 8u) * (1.0f / 16777216.0f); }

        //! 重みに応じて1つ選びます（重み 2 は重み 1 の2倍選ばれやすい）。
        //! @param  [in] weights 重みの並び（0 以下は選ばれない。合計は 32 ビットに収めること）
        //! @return 選んだ番号（選べる物が無ければ 0）
        template <class Container>
        u32 NextWeighted(const Container& weights) noexcept {
            u32 total = 0;
            for(const auto& weight : weights) {
                total += weight > 0 ? static_cast<u32>(weight) : 0u;
            }
            u32 rest  = NextIndex(total);
            u32 index = 0;
            for(const auto& weight : weights) {
                const u32 size = weight > 0 ? static_cast<u32>(weight) : 0u;
                if(rest < size) {
                    return index;
                }
                rest -= size;
                ++index;
            }
            return 0;
        }

        //! 並びを混ぜます。
        //! @param  [in,out] items 添字で読み書きできる並び
        template <class Container>
        void Shuffle(Container& items) {
            for(std::size_t i = items.size(); i > 1; --i) {
                using std::swap;
                swap(items[i - 1], items[NextIndex(static_cast<u32>(i))]);
            }
        }

        bool operator==(const Random&) const = default;

        //! 状態を読み書きします。
        //! @param  [in,out] archive アーカイブ
        template <class Archive>
        void serialize(Archive& archive) {
            archive(cereal::make_nvp("state", m_state), cereal::make_nvp("increment", m_increment));
        }

    private:
        u64 m_state = 0;    // 今の状態
        u64 m_increment;    // 系列ごとの加算値（必ず奇数）
    };

}    // namespace Tsukino::Core::Math
