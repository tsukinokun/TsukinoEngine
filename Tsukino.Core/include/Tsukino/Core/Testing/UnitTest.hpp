//----------------------------------------------------------------------------
//! @file   UnitTest.hpp
//! @brief  小さな単体テストの仕組み
//! @detail TEST で書いたテストが自動で登録され、RunAll がまとめて実行します。
//!         コンソールの実行ファイルの main から return RunAll(argc, argv); と呼んで使います。
//!         引数に文字列を渡すと、名前にそれを含むテストだけを実行します。
//----------------------------------------------------------------------------
#pragma once
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

// 名前空間 : Tsukino::Core::Testing
namespace Tsukino::Core::Testing {

    //! 登録されたテスト1つです。
    struct TestCase {
        const char* name;          // 名前
        void (*function)();        // 中身
    };

    //! 登録されたテストの一覧を返します。
    //! @return テストの一覧
    inline std::vector<TestCase>& Cases() {
        static std::vector<TestCase> s_Cases;
        return s_Cases;
    }

    //! 失敗した CHECK の数を返します。
    //! @return 失敗した数
    inline int& FailureCount() {
        static int s_FailureCount = 0;
        return s_FailureCount;
    }

    //! テストを一覧に加えます（TEST が使う）。
    struct Registrar {
        //! テストを一覧に加えます。
        //! @param  [in] name     名前
        //! @param  [in] function 中身
        Registrar(const char* name, void (*function)()) { Cases().push_back({name, function}); }
    };

    //! 条件を確かめ、違っていれば失敗として数えます（CHECK が使う）。
    //! @param  [in] condition  条件
    //! @param  [in] expression 条件の式
    //! @param  [in] file       ファイル名
    //! @param  [in] line       行番号
    inline void Check(bool condition, const char* expression, const char* file, int line) {
        if(!condition) {
            ++FailureCount();
            std::printf("  %s(%d): CHECK(%s)\n", file, line, expression);
        }
    }

    //! テストを実行します。
    //! @param  [in] argc 引数の数
    //! @param  [in] argv 引数（1つ目があれば、名前に含むテストだけを実行する）
    //! @return 全部通れば 0、失敗があるか1つも実行しなければ 1。
    inline int RunAll(int argc, char* argv[]) {
        const std::string filter = argc > 1 ? argv[1] : "";
        int               ran = 0, failed = 0;
        for(const TestCase& test : Cases()) {
            if(std::string(test.name).find(filter) == std::string::npos) {
                continue;
            }
            ++ran;
            const int before = FailureCount();
            try {
                test.function();
            } catch(const std::exception& e) {
                ++FailureCount();
                std::printf("  unexpected exception: %s\n", e.what());
            }
            const bool ok = FailureCount() == before;
            failed += ok ? 0 : 1;
            std::printf("[%s] %s\n", ok ? " OK " : "FAIL", test.name);
        }
        std::printf("%d tests, %d failed\n", ran, failed);
        return ran > 0 && failed == 0 ? 0 : 1;
    }

}    // namespace Tsukino::Core::Testing

//! テストを1つ書きます。例: TEST(GraphFindsShortestPath) { CHECK(1 + 1 == 2); }
#define TEST(name)                                                                          \
    static void                                    Test_##name();                           \
    static const Tsukino::Core::Testing::Registrar s_Registrar_##name(#name, &Test_##name); \
    static void                                    Test_##name()

//! 条件を確かめます。違っていても、テストの続きは実行します。
#define CHECK(...) Tsukino::Core::Testing::Check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)
