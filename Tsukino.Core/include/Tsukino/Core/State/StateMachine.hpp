//----------------------------------------------------------------------------
//! @file   StateMachine.hpp
//! @brief  列挙型で状態を表すステートマシン
//! @detail 敵の行動・画面の流れ・ターンの進行など、1度に1つの状態だけを取る物に使います。
//!         処理の対象（コンテキスト）は呼ぶたびに渡すので、ステートマシン自体は持ち主を知らず、コピーもできます。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/Log.hpp>

#include <functional>
#include <map>
#include <optional>
#include <utility>

// 名前空間 : Tsukino::Core
namespace Tsukino::Core {

    //! 列挙型で状態を表すステートマシンです。
    //! @tparam TState   状態の列挙型
    //! @tparam TContext 状態の処理が触る対象
    //! @note   遷移は RequestChange で予約し、処理が終わってから行う（処理の途中で状態が入れ替わらない）
    template <class TState, class TContext>
    class StateMachine {
    public:
        //! 1つの状態の処理です。要らない物は空のままでよい。
        struct Handlers {
            std::function<void(TContext&)>        onEnter;     // 入ったとき
            std::function<void(TContext&, float)> onUpdate;    // 毎フレーム（引数は経過秒）
            std::function<void(TContext&)>        onExit;      // 出るとき
        };

        //! 状態の処理を登録します。
        //! @param  [in] state    状態
        //! @param  [in] handlers 処理
        void Configure(TState state, Handlers handlers) { m_handlers[state] = std::move(handlers); }

        //! 最初の状態に入ります。
        //! @param  [in]     state   状態
        //! @param  [in,out] context 処理の対象
        void Start(TState state, TContext& context) {
            m_current.reset();
            m_pending = state;
            ApplyPending(context);
        }

        //! onEnter を呼ばずに状態だけを戻します（セーブからの復元に使う）。
        //! @param  [in] state 状態
        void Restore(TState state) {
            m_current = state;
            m_pending.reset();
        }

        //! 遷移を予約します。同じ処理の中で何度も呼ぶと、最後の予約が有効になります。
        //! @param  [in] state 次の状態（今と同じなら入り直す）
        void RequestChange(TState state) { m_pending = state; }

        //! 今の状態を更新し、予約された遷移を行います。
        //! @param  [in,out] context   処理の対象
        //! @param  [in]     deltaTime 経過時間（秒）
        void Update(TContext& context, float deltaTime) {
            if(m_current) {
                if(const Handlers* handlers = Find(*m_current); handlers && handlers->onUpdate) {
                    handlers->onUpdate(context, deltaTime);
                }
            }
            ApplyPending(context);
        }

        //! 予約された遷移を、予約が無くなるまで行います。
        //! @param  [in,out] context 処理の対象
        void ApplyPending(TContext& context) {
            // onEnter が次の遷移を予約し続けると終わらないので、回数に上限を置く
            constexpr int kMaxTransitions = 64;
            for(int i = 0; m_pending; ++i) {
                if(i == kMaxTransitions) {
                    Log::Error("StateMachine: too many transitions in a row. The states are probably requesting each other; the request is dropped.");
                    m_pending.reset();
                    return;
                }
                const TState next = *m_pending;
                m_pending.reset();
                if(m_current) {
                    if(const Handlers* handlers = Find(*m_current); handlers && handlers->onExit) {
                        handlers->onExit(context);
                    }
                }
                m_current = next;
                if(const Handlers* handlers = Find(next); handlers && handlers->onEnter) {
                    handlers->onEnter(context);
                }
            }
        }

        //! 今の状態を返します。
        //! @return 今の状態（まだ始めていなければ空）
        [[nodiscard]] std::optional<TState> Current() const noexcept { return m_current; }

        //! 今その状態かを返します。
        //! @param  [in] state 状態
        //! @return その状態なら true。
        [[nodiscard]] bool IsIn(TState state) const noexcept { return m_current == state; }

    private:
        //! 状態の処理を探します。
        //! @param  [in] state 状態
        //! @return 処理（登録が無ければ nullptr）
        const Handlers* Find(TState state) const {
            const auto found = m_handlers.find(state);
            return found == m_handlers.end() ? nullptr : &found->second;
        }

        std::map<TState, Handlers> m_handlers;    // 状態ごとの処理
        std::optional<TState>      m_current;     // 今の状態
        std::optional<TState>      m_pending;     // 予約された状態
    };

}    // namespace Tsukino::Core
