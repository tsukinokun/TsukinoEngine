//----------------------------------------------------------------------------
//! @file   CoreTests.cpp
//! @brief  Tsukino.Core の単体テスト
//----------------------------------------------------------------------------
#include <Tsukino/Core/Container/Graph.hpp>
#include <Tsukino/Core/IO/DataTable.hpp>
#include <Tsukino/Core/Math/Random.hpp>
#include <Tsukino/Core/State/StateMachine.hpp>
#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <sstream>
#include <string>
#include <vector>

using Tsukino::u32;
using Tsukino::Core::Math::Random;

// PCG の公式のデモ（種 42・系列 54）と同じ列が出ること
TEST(RandomMatchesReferenceSequence) {
    Random random(42, 54);
    for(const u32 expected : {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u, 0x83d2f293u, 0xbfa4784bu, 0xcbed606eu}) {
        CHECK(random.NextU32() == expected);
    }
}

TEST(RandomStaysInRange) {
    Random random(7);
    int    counts[6] = {};
    for(int i = 0; i < 6000; ++i) {
        const int value = random.NextInt(1, 6);
        CHECK(value >= 1 && value <= 6);
        ++counts[value - 1];
        const float f = random.NextFloat();
        CHECK(f >= 0.0f && f < 1.0f);
    }
    for(const int count : counts) {
        CHECK(count > 850 && count < 1150);
    }
    CHECK(random.NextInt(5, 5) == 5);
    CHECK(random.NextInt(-3, -9) == -3);
    CHECK(random.NextIndex(0) == 0);
}

TEST(RandomPicksByWeight) {
    Random                 random(11);
    const std::vector<int> weights   = {1, 0, 3, -5};
    int                    counts[4] = {};
    for(int i = 0; i < 4000; ++i) ++counts[random.NextWeighted(weights)];
    CHECK(counts[0] > 850 && counts[0] < 1150);
    CHECK(counts[1] == 0 && counts[3] == 0);
    CHECK(random.NextWeighted(std::vector<int>{0, 0}) == 0);
    CHECK(random.NextWeighted(std::vector<int>{}) == 0);
}

TEST(RandomRestoresFromJson) {
    Random random(123);
    random.NextU32();
    std::stringstream stream;
    {
        cereal::JSONOutputArchive archive(stream);
        archive(cereal::make_nvp("random", random));
    }
    Random                   restored;
    cereal::JSONInputArchive archive(stream);
    archive(cereal::make_nvp("random", restored));
    CHECK(restored == random);
    CHECK(restored.NextU32() == random.NextU32());
}

TEST(GraphFindsDistancesAndPaths) {
    // 0-1-2-3 と、重い近道 0-3、離れ小島 4
    Tsukino::Core::Graph<int, double> graph;
    for(int i = 0; i < 5; ++i) graph.AddNode(i);
    graph.AddEdge(0, 1, 1.0);
    graph.AddEdge(1, 2, 1.0);
    graph.AddEdge(2, 3, 1.0);
    graph.AddEdge(0, 3, 10.0);

    const u32 unreachable = graph.kUnreachable;
    CHECK(graph.Distances(0) == std::vector<u32>({0, 1, 2, 1, unreachable}));
    const auto weight = [](double value) { return value; };
    CHECK(graph.ShortestPath(0, 3, weight) == std::vector<u32>({0, 1, 2, 3}));
    CHECK(graph.ShortestPath(3, 0, weight) == std::vector<u32>({3, 2, 1, 0}));
    CHECK(graph.ShortestPath(0, 3, [](double) { return 1; }) == std::vector<u32>({0, 3}));
    CHECK(graph.ShortestPath(2, 2, weight).size() == 1);
    CHECK(graph.ShortestPath(0, 4, weight).empty());
}

TEST(GraphDirectedEdgeIsOneWay) {
    Tsukino::Core::Graph<int, int> graph;
    graph.AddNode(0);
    graph.AddNode(1);
    graph.AddDirectedEdge(0, 1, 0);
    CHECK(graph.Distances(0)[1] == 1);
    CHECK(graph.Distances(1)[0] == graph.kUnreachable);
}

namespace {
    enum class Step { A, B, C };
    struct Trace {
        std::string                               log;
        Tsukino::Core::StateMachine<Step, Trace>* machine = nullptr;
    };
    Tsukino::Core::StateMachine<Step, Trace> MakeMachine() {
        Tsukino::Core::StateMachine<Step, Trace> machine;
        machine.Configure(Step::A,
                          {[](Trace& t) { t.log += "A+ "; },
                           [](Trace& t, float) {
                               t.machine->RequestChange(Step::B);
                               t.log += "A ";    // 予約した後も、処理は最後まで走る
                           },
                           [](Trace& t) { t.log += "A- "; }});
        // 入ったその場で次へ進む状態
        machine.Configure(Step::B,
                          {[](Trace& t) {
                               t.log += "B+ ";
                               t.machine->RequestChange(Step::C);
                           },
                           {},
                           [](Trace& t) { t.log += "B- "; }});
        machine.Configure(Step::C, {[](Trace& t) { t.log += "C+ "; }, {}, {}});
        return machine;
    }
}    // namespace

TEST(StateMachineOrdersTransitions) {
    auto  machine = MakeMachine();
    Trace trace{"", &machine};
    machine.Start(Step::A, trace);
    machine.Update(trace, 0.0f);
    CHECK(trace.log == "A+ A A- B+ B- C+ ");
    CHECK(machine.IsIn(Step::C));
}

TEST(StateMachineRestoreSkipsEnter) {
    auto  machine = MakeMachine();
    Trace trace{"", &machine};
    machine.Restore(Step::B);
    machine.Update(trace, 0.0f);
    CHECK(trace.log.empty());
    CHECK(machine.IsIn(Step::B));
}

TEST(StateMachineStopsEndlessTransitions) {
    Tsukino::Core::StateMachine<Step, Trace> machine;
    Trace                                    trace{"", &machine};
    machine.Configure(Step::A, {[](Trace& t) { t.machine->RequestChange(Step::A); }, {}, {}});
    machine.Start(Step::A, trace);    // 返ってくれば成功
    CHECK(machine.IsIn(Step::A));
}

namespace {
    struct Item {
        std::string id;
        std::string name;
        int         price = 0;
    };
    template <class Archive>
    void load(Archive& archive, Item& item) {
        archive(cereal::make_nvp("name", item.name), cereal::make_nvp("price", item.price));
    }
    bool Contains(const std::string& text, const char* part) {
        return text.find(part) != std::string::npos;
    }
}    // namespace

TEST(DataTableLoadsRows) {
    Tsukino::IO::DataTable<Item> table;
    const char*                  json = R"({"items":[{"price":10,"id":"a","name":"剣"},{"id":"b","name":"盾","price":20}]})";
    CHECK(table.LoadFromText(json, "items", "test"));
    CHECK(table.Rows().size() == 2);
    CHECK(table.Find("a") && table.Find("a")->name == "剣" && table.Find("a")->price == 10);
    CHECK(table.IndexOf("b") == 1u);
    CHECK(!table.Find("c"));
}

TEST(DataTableReportsMissingFile) {
    Tsukino::IO::DataTable<Item> table;
    CHECK(!table.Append("no-such-file.json", "items"));
    CHECK(!table.Error().empty() && table.Rows().empty());
}

TEST(DataTableReportsBadRows) {
    Tsukino::IO::DataTable<Item> table;
    const auto                   load = [&](const char* json) { return table.LoadFromText(json, "items", "test.json"); };
    CHECK(load(R"({"items":[{"id":"ok","name":"x","price":1}]})"));

    // 書き忘れ
    CHECK(!load(R"({"items":[{"id":"a","name":"x","price":1},{"id":"bad","name":"x"}]})"));
    CHECK(Contains(table.Error(), "test.json") && Contains(table.Error(), "'bad'") && Contains(table.Error(), "price"));
    // 型の間違い
    CHECK(!load(R"({"items":[{"id":"bad","name":"x","price":"1"}]})"));
    CHECK(Contains(table.Error(), "'bad'"));
    // id の重複
    CHECK(!load(R"({"items":[{"id":"a","name":"x","price":1},{"id":"a","name":"y","price":2}]})"));
    CHECK(Contains(table.Error(), "'a'") && Contains(table.Error(), "twice"));
    // 構文の間違いと、無いファイル
    CHECK(!load(R"({"items":[)"));
    CHECK(!table.Load("no/such/file.json", "items"));

    // 失敗しても前の中身が残る
    CHECK(table.Rows().size() == 1 && table.Find("ok"));
}
