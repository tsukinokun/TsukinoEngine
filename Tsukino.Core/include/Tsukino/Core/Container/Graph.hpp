//----------------------------------------------------------------------------
//! @file   Graph.hpp
//! @brief  頂点と辺に値を持てるグラフと経路探索
//! @detail 盤面・ナビゲーション・スキルツリーなど、点と線で表せる物に使います。
//!         頂点と辺は追加した順の連番で指します（削除はできません）。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/typedef.hpp>

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

// 名前空間 : Tsukino::Core
namespace Tsukino::Core {

    //! 頂点と辺に値を持てるグラフです。
    //! @tparam TNode 頂点の値
    //! @tparam TEdge 辺の値
    template <class TNode, class TEdge>
    class Graph {
    public:
        static constexpr u32 kUnreachable = 0xffffffffu;    // 届かないことを表す距離

        //! 頂点から出る1本の道です。
        struct Link {
            u32 to;      // 行き先の頂点
            u32 edge;    // 辺の番号（双方向の辺は、どちら向きでも同じ番号）
        };

        //! 頂点を追加します。
        //! @param  [in] value 頂点の値
        //! @return 頂点の番号
        u32 AddNode(TNode value) {
            m_nodes.push_back(std::move(value));
            m_links.emplace_back();
            return static_cast<u32>(m_nodes.size() - 1);
        }

        //! 双方向の辺を追加します。
        //! @param  [in] a     頂点
        //! @param  [in] b     頂点
        //! @param  [in] value 辺の値
        //! @return 辺の番号
        u32 AddEdge(u32 a, u32 b, TEdge value) {
            const u32 edge = AddDirectedEdge(a, b, std::move(value));
            m_links.at(b).push_back({a, edge});
            return edge;
        }

        //! 一方通行の辺を追加します。
        //! @param  [in] from  出発する頂点
        //! @param  [in] to    行き先の頂点
        //! @param  [in] value 辺の値
        //! @return 辺の番号
        u32 AddDirectedEdge(u32 from, u32 to, TEdge value) {
            (void)m_links.at(to);    // 無い頂点を指した辺を作らせない
            m_links.at(from).push_back({to, static_cast<u32>(m_edges.size())});
            m_edges.push_back(std::move(value));
            return static_cast<u32>(m_edges.size() - 1);
        }

        //! 頂点の数を返します。
        //! @return 頂点の数
        [[nodiscard]] u32 NodeCount() const noexcept { return static_cast<u32>(m_nodes.size()); }

        //! 辺の数を返します。
        //! @return 辺の数
        [[nodiscard]] u32 EdgeCount() const noexcept { return static_cast<u32>(m_edges.size()); }

        //! 頂点の値を返します。
        //! @param  [in] node 頂点の番号
        //! @return 頂点の値
        [[nodiscard]] const TNode& Node(u32 node) const { return m_nodes.at(node); }

        //! 辺の値を返します。
        //! @param  [in] edge 辺の番号
        //! @return 辺の値
        [[nodiscard]] const TEdge& Edge(u32 edge) const { return m_edges.at(edge); }

        //! 頂点から出る道をすべて返します。
        //! @param  [in] node 頂点の番号
        //! @return 道の並び（追加した順）
        [[nodiscard]] const std::vector<Link>& Links(u32 node) const { return m_links.at(node); }

        //! 1つの頂点から全頂点までの、通る辺の数を求めます。
        //! @param  [in] start 出発する頂点
        //! @return 頂点の番号ごとの距離（届かなければ kUnreachable）
        [[nodiscard]] std::vector<u32> Distances(u32 start) const {
            std::vector<u32> distances(m_nodes.size(), kUnreachable);
            std::queue<u32>  open;
            distances.at(start) = 0;
            open.push(start);
            while(!open.empty()) {
                const u32 node = open.front();
                open.pop();
                for(const Link& link : m_links[node]) {
                    if(distances[link.to] == kUnreachable) {
                        distances[link.to] = distances[node] + 1;
                        open.push(link.to);
                    }
                }
            }
            return distances;
        }

        //! 費用の合計が最も小さい道を求めます。
        //! @param  [in] start 出発する頂点
        //! @param  [in] goal  目的の頂点
        //! @param  [in] cost  辺の値から費用を返す関数（0 以上を返すこと）
        //! @return start から goal までの頂点の並び（両端を含む）。届かなければ空
        template <class CostFunction>
        [[nodiscard]] std::vector<u32> ShortestPath(u32 start, u32 goal, CostFunction cost) const {
            constexpr double    kInfinity = std::numeric_limits<double>::infinity();
            std::vector<double> costs(m_nodes.size(), kInfinity);
            std::vector<u32>    previous(m_nodes.size(), kUnreachable);

            using Entry = std::pair<double, u32>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
            (void)m_nodes.at(goal);
            costs.at(start) = 0.0;
            open.push({0.0, start});
            while(!open.empty()) {
                const auto [nodeCost, node] = open.top();
                open.pop();
                if(node == goal) {
                    break;
                }
                // より安い道が見つかった後に残った古い候補
                if(nodeCost > costs[node]) {
                    continue;
                }
                for(const Link& link : m_links[node]) {
                    const double next = nodeCost + static_cast<double>(cost(m_edges[link.edge]));
                    if(next < costs[link.to]) {
                        costs[link.to]    = next;
                        previous[link.to] = node;
                        open.push({next, link.to});
                    }
                }
            }

            std::vector<u32> path;
            if(costs[goal] == kInfinity) {
                return path;
            }
            for(u32 node = goal; node != kUnreachable; node = previous[node]) {
                path.push_back(node);
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

    private:
        std::vector<TNode>             m_nodes;    // 頂点の値
        std::vector<TEdge>             m_edges;    // 辺の値
        std::vector<std::vector<Link>> m_links;    // 頂点ごとの出ていく道
    };

}    // namespace Tsukino::Core
