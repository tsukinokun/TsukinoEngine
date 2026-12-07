//----------------------------------------------------------------------------
//! @file   MeshTests.cpp
//! @brief  メッシュの組み立ての単体テスト
//----------------------------------------------------------------------------
#include <Tsukino/GraphicsCommon/Mesh/MeshBuilder.hpp>
#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <cstring>

using namespace Tsukino::GraphicsCommon;

namespace {
    //! 頂点を取り出します。
    VertexPNUV VertexAt(const MeshData& mesh, size_t index) {
        VertexPNUV vertex;
        std::memcpy(&vertex, mesh.vertexData.data() + index * sizeof(VertexPNUV), sizeof(VertexPNUV));
        return vertex;
    }
}    // namespace

// 箱・回転体の面が、すべて外を向くこと
TEST(MeshBuilderFacesPointOutward) {
    MeshBuilder box;
    box.AddBox(hlslpp::float3(0, 0, 0), hlslpp::float3(1, 2, 3));
    MeshBuilder lathe;
    lathe.AddLathe(hlslpp::float3(0, -1, 0), {hlslpp::float2(1, 0), hlslpp::float2(1, 2), hlslpp::float2(0, 2)}, 8);
    for(const MeshData& mesh : {box.Build(), lathe.Build()}) {
        CHECK(mesh.vertexCount > 0);
        CHECK(mesh.indexCount == mesh.indices.size());
        for(size_t i = 0; i < mesh.vertexCount; ++i) {
            const VertexPNUV v = VertexAt(mesh, i);
            CHECK(v.position.x * v.normal.x + v.position.y * v.normal.y + v.position.z * v.normal.z > 0.0f);
        }
    }
}

// 格子と帯が上を向き、範囲が頂点に合うこと
TEST(MeshBuilderGridAndRibbonFaceUp) {
    MeshBuilder builder;
    builder.AddGrid(4, 3, [](float c, float r) { return hlslpp::float3(c * 8.0f, 0.0f, r * 6.0f); });
    builder.AddRibbon({hlslpp::float3(0, 1, 0), hlslpp::float3(0, 1, 5), hlslpp::float3(5, 1, 5)}, 0.5f);
    const MeshData mesh = builder.Build();
    CHECK(mesh.vertexCount == 5 * 4 + 6);
    CHECK(mesh.indexCount == (4 * 3 + 2) * 6);
    for(size_t i = 0; i < mesh.vertexCount; ++i) CHECK(VertexAt(mesh, i).normal.y > 0.99f);
    for(size_t i = 0; i < mesh.indices.size(); i += 3) {
        const auto a = VertexAt(mesh, mesh.indices[i]).position, b = VertexAt(mesh, mesh.indices[i + 1]).position, c = VertexAt(mesh, mesh.indices[i + 2]).position;
        CHECK((b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z) > 0.0f);
    }
    CHECK(mesh.bounds.max.x == 8.0f);
}
