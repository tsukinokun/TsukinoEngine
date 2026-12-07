//----------------------------------------------------------------------------
//! @file   MeshBuilder.cpp
//! @brief  コードからメッシュを組み立てるクラスの実装
//----------------------------------------------------------------------------
#include <Tsukino/GraphicsCommon/Mesh/MeshBuilder.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>

// 名前空間 : Tsukino::GraphicsCommon
namespace Tsukino::GraphicsCommon {
    namespace {
        constexpr float kPi = 3.14159265f;

        //! 三角形の面の向き（長さは面積の2倍）を求めます。
        hlslpp::float3 FaceNormal(const hlslpp::float3& a, const hlslpp::float3& b, const hlslpp::float3& c) {
            return hlslpp::cross(b - a, c - a);
        }
    }    // namespace

    //----------------------------------------------------------------------------
    //! 頂点を足します。
    //----------------------------------------------------------------------------
    u32 MeshBuilder::AddVertex(const hlslpp::float3& position, const hlslpp::float3& normal, const hlslpp::float2& uv) {
        VertexPNUV vertex;
        vertex.position = {float(position.x), float(position.y), float(position.z)};
        vertex.normal   = {float(normal.x), float(normal.y), float(normal.z)};
        vertex.uv       = {float(uv.x), float(uv.y)};
        m_vertices.push_back(vertex);
        return static_cast<u32>(m_vertices.size() - 1);
    }

    //----------------------------------------------------------------------------
    //! 三角形を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddTriangle(u32 a, u32 b, u32 c) {
        m_indices.insert(m_indices.end(), {a, b, c});
    }

    //----------------------------------------------------------------------------
    //! 平らな四角形を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddQuad(const hlslpp::float3& a, const hlslpp::float3& b, const hlslpp::float3& c, const hlslpp::float3& d) {
        // 円錐の先のように1辺がつぶれていても向きが出るよう、2枚の三角形の向きを足す
        const hlslpp::float3 normal = FaceNormal(a, b, c) + FaceNormal(a, c, d);
        const float          length = float(hlslpp::length(normal));
        if(length < 1.0e-12f)
            return;
        const hlslpp::float3 n  = normal / length;
        const u32            i0 = AddVertex(a, n, hlslpp::float2(0.0f, 1.0f));
        const u32            i1 = AddVertex(b, n, hlslpp::float2(0.0f, 0.0f));
        const u32            i2 = AddVertex(c, n, hlslpp::float2(1.0f, 0.0f));
        const u32            i3 = AddVertex(d, n, hlslpp::float2(1.0f, 1.0f));
        AddTriangle(i0, i1, i2);
        AddTriangle(i0, i2, i3);
    }

    //----------------------------------------------------------------------------
    //! 箱を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddBox(const hlslpp::float3& center, const hlslpp::float3& size) {
        const hlslpp::float3 x(float(size.x) * 0.5f, 0.0f, 0.0f);
        const hlslpp::float3 y(0.0f, float(size.y) * 0.5f, 0.0f);
        const hlslpp::float3 z(0.0f, 0.0f, float(size.z) * 0.5f);
        // u・v は面に沿う向き。v から u へ回ると n を向く
        const auto face = [&](const hlslpp::float3& n, const hlslpp::float3& u, const hlslpp::float3& v) {
            const hlslpp::float3 c = center + n;
            AddQuad(c - u - v, c - u + v, c + u + v, c + u - v);
        };
        face(y, x, z);
        face(-y, z, x);
        face(x, z, y);
        face(-x, y, z);
        face(z, y, x);
        face(-z, x, y);
    }

    //----------------------------------------------------------------------------
    //! 断面を縦の軸で回した形を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddLathe(const hlslpp::float3& base, const std::vector<hlslpp::float2>& profile, u32 segments) {
        segments           = std::max(segments, 3u);
        const auto point   = [&](const hlslpp::float2& p, u32 segment) {
            // 半分ずらすと、4分割のときに辺が X・Z 軸とそろう
            const float angle = (static_cast<float>(segment % segments) + 0.5f) / static_cast<float>(segments) * 2.0f * kPi;
            return base + hlslpp::float3(std::cos(angle) * float(p.x), float(p.y), std::sin(angle) * float(p.x));
        };
        for(size_t i = 0; i + 1 < profile.size(); ++i) {
            for(u32 s = 0; s < segments; ++s) AddQuad(point(profile[i], s), point(profile[i + 1], s), point(profile[i + 1], s + 1), point(profile[i], s + 1));
        }
    }

    //----------------------------------------------------------------------------
    //! 点をつなぐ帯を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddRibbon(const std::vector<hlslpp::float3>& points, float width) {
        if(points.size() < 2)
            return;
        const hlslpp::float3 up(0.0f, 1.0f, 0.0f);
        const u32            first    = static_cast<u32>(m_vertices.size());
        float                distance = 0.0f;
        for(size_t i = 0; i < points.size(); ++i) {
            const hlslpp::float3 along  = points[std::min(i + 1, points.size() - 1)] - points[i > 0 ? i - 1 : 0];
            const float          dx     = float(along.x);
            const float          dz     = float(along.z);
            const float          length = std::max(std::sqrt(dx * dx + dz * dz), 1.0e-6f);
            const hlslpp::float3 left   = hlslpp::float3(-dz / length, 0.0f, dx / length) * (width * 0.5f);
            if(i > 0)
                distance += float(hlslpp::length(points[i] - points[i - 1]));
            AddVertex(points[i] + left, up, hlslpp::float2(0.0f, distance));
            AddVertex(points[i] - left, up, hlslpp::float2(1.0f, distance));
        }
        for(u32 i = 0; i + 1 < points.size(); ++i) {
            const u32 l0 = first + i * 2;
            AddTriangle(l0, l0 + 2, l0 + 3);
            AddTriangle(l0, l0 + 3, l0 + 1);
        }
    }

    //----------------------------------------------------------------------------
    //! 格子状の面を足します。
    //----------------------------------------------------------------------------
    void MeshBuilder::AddGrid(u32 columns, u32 rows, const std::function<hlslpp::float3(float, float)>& position) {
        if(columns == 0 || rows == 0)
            return;
        std::vector<hlslpp::float3> points;
        points.reserve(static_cast<size_t>(columns + 1) * (rows + 1));
        for(u32 r = 0; r <= rows; ++r) {
            for(u32 c = 0; c <= columns; ++c) points.push_back(position(static_cast<float>(c) / columns, static_cast<float>(r) / rows));
        }
        const auto at    = [&](u32 c, u32 r) -> const hlslpp::float3& { return points[static_cast<size_t>(r) * (columns + 1) + c]; };
        const u32  first = static_cast<u32>(m_vertices.size());
        for(u32 r = 0; r <= rows; ++r) {
            for(u32 c = 0; c <= columns; ++c) {
                const hlslpp::float3 dx = at(std::min(c + 1, columns), r) - at(c > 0 ? c - 1 : 0, r);
                const hlslpp::float3 dz = at(c, std::min(r + 1, rows)) - at(c, r > 0 ? r - 1 : 0);
                AddVertex(at(c, r), hlslpp::normalize(hlslpp::cross(dz, dx)), hlslpp::float2(static_cast<float>(c) / columns, 1.0f - static_cast<float>(r) / rows));
            }
        }
        for(u32 r = 0; r < rows; ++r) {
            for(u32 c = 0; c < columns; ++c) {
                const u32 a = first + r * (columns + 1) + c;
                const u32 b = a + columns + 1;
                AddTriangle(a, b, b + 1);
                AddTriangle(a, b + 1, a + 1);
            }
        }
    }

    //----------------------------------------------------------------------------
    //! 組み立てたメッシュを作ります。
    //----------------------------------------------------------------------------
    MeshData MeshBuilder::Build() const {
        MeshData mesh;
        mesh.format       = VertexFormat::PositionNormalUV;
        mesh.vertexStride = sizeof(VertexPNUV);
        mesh.vertexCount  = static_cast<u32>(m_vertices.size());
        mesh.indexCount   = static_cast<u32>(m_indices.size());
        mesh.indices      = m_indices;
        mesh.vertexData.resize(m_vertices.size() * sizeof(VertexPNUV));
        if(m_vertices.empty())
            return mesh;

        std::memcpy(mesh.vertexData.data(), m_vertices.data(), mesh.vertexData.size());
        Float3 low  = m_vertices.front().position;
        Float3 high = low;
        for(const VertexPNUV& vertex : m_vertices) {
            low  = {std::min(low.x, vertex.position.x), std::min(low.y, vertex.position.y), std::min(low.z, vertex.position.z)};
            high = {std::max(high.x, vertex.position.x), std::max(high.y, vertex.position.y), std::max(high.z, vertex.position.z)};
        }
        mesh.bounds.min = hlslpp::float3(low.x, low.y, low.z);
        mesh.bounds.max = hlslpp::float3(high.x, high.y, high.z);
        return mesh;
    }
}    // namespace Tsukino::GraphicsCommon
