//----------------------------------------------------------------------------
//! @file   MeshBuilder.hpp
//! @brief  コードからメッシュを組み立てるクラス
//! @detail 箱・回転体・帯・格子を足していき、Build で1つのメッシュにします。面は表（法線の側）だけが見えます。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/Vertex/VertexPNUV.hpp>

#include <Tsukino/Core/typedef.hpp>

#include <hlsl++.h>

#include <functional>
#include <vector>

// 名前空間 : Tsukino::GraphicsCommon
namespace Tsukino::GraphicsCommon {

    //! コードからメッシュを組み立てます。
    class MeshBuilder {
    public:
        //! 頂点を足します。
        //! @param  [in] position 位置
        //! @param  [in] normal   法線
        //! @param  [in] uv       UV
        //! @return 頂点の番号
        u32 AddVertex(const hlslpp::float3& position, const hlslpp::float3& normal, const hlslpp::float2& uv);

        //! 三角形を足します。
        //! @param  [in] a 頂点の番号（表から見て時計回り）
        //! @param  [in] b 頂点の番号
        //! @param  [in] c 頂点の番号
        void AddTriangle(u32 a, u32 b, u32 c);

        //! 平らな四角形を足します。
        //! @param  [in] a 角の位置（表から見て時計回り）
        //! @param  [in] b 角の位置
        //! @param  [in] c 角の位置
        //! @param  [in] d 角の位置
        void AddQuad(const hlslpp::float3& a, const hlslpp::float3& b, const hlslpp::float3& c, const hlslpp::float3& d);

        //! 箱を足します。
        //! @param  [in] center 中心
        //! @param  [in] size   各辺の長さ
        void AddBox(const hlslpp::float3& center, const hlslpp::float3& size);

        //! 断面を縦の軸で回した形（円柱・円錐・角錐・ドーム）を足します。
        //! @param  [in] base     軸の足元の位置
        //! @param  [in] profile  断面（x: 半径、y: 足元からの高さ）。下から上へ並べる
        //! @param  [in] segments 一周の分割数（4 なら X・Z 軸に辺がそろった四角。3 以上）
        void AddLathe(const hlslpp::float3& base, const std::vector<hlslpp::float2>& profile, u32 segments);

        //! 点をつなぐ、上を向いた帯を足します。
        //! @param  [in] points 通る点（2つ以上）
        //! @param  [in] width  幅
        //! @note   UV の x は左端 0・右端 1、y は始点からの長さ
        void AddRibbon(const std::vector<hlslpp::float3>& points, float width);

        //! 格子状の面を足します。法線は隣り合う面からなめらかに作ります。
        //! @param  [in] columns  列の数
        //! @param  [in] rows     行の数
        //! @param  [in] position 列（0〜1）と行（0〜1）から位置を返す関数。
        //!                       列が +X、行が +Z に進むと上（+Y）が表になる
        //! @note   UV は (列, 1 - 行)。画像の上端が行 1 の側に来る
        void AddGrid(u32 columns, u32 rows, const std::function<hlslpp::float3(float, float)>& position);

        //! 組み立てたメッシュを作ります。
        //! @return メッシュ
        [[nodiscard]]
        MeshData Build() const;

    private:
        std::vector<VertexPNUV> m_vertices;    // 頂点
        std::vector<u32>        m_indices;     // 頂点の番号の列
    };
}    // namespace Tsukino::GraphicsCommon
