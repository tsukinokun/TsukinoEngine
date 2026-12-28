//--------------------------------------------------------------
//! @file	Window.hpp
//! @brief  ウィンドウ管理クラスの宣言
//! @author 山﨑愛
//--------------------------------------------------------------
#pragma once
#include <Tsukino/Core/Input/InputEvent.hpp>

#include <functional>
#include <string>
#include <vector>

// SDL のウィンドウ（定義は <SDL3/SDL_video.h>。公開ヘッダから SDL を取り込まないための前方宣言）
struct SDL_Window;

// 名前空間 : Tsukino::Core
namespace Tsukino::Core {
    //--------------------------------------------------------------
    //! @class	 Window
    //! @brief	 ウィンドウ管理クラス
    //! @details SDL3 でウィンドウを作り、OS から届く入力を InputEvent にそろえて渡します。
    //!          クリック透過（ClickThrough）は Windows だけの機能で、ほかの環境では
    //!          枠なしの最前面ウィンドウになります。
    //--------------------------------------------------------------
    class Window {
    public:
        //--------------------------------------------------------------
        //! @brief ウィンドウスタイルの列挙型
        //--------------------------------------------------------------
        enum class WindowStyle {
            Default,        // 通常のゲームウィンドウ
            Popup,          // 枠なしウィンドウ
            ClickThrough    // 枠なし ＋ 背景透過 ＋ クリック透過（Windows のみ）
        };

        //--------------------------------------------------------------
        //! @brief ウィンドウ更新モードの列挙型
        //--------------------------------------------------------------
        enum class UpdateMode {
            ActiveOnly,       // 通常：フォーカス時のみ（省電力）
            AlwaysResident    // 常駐：バックグラウンドでも更新を維持
        };

    public:
        //--------------------------------------------------------------
        // 入力通知コールバックの型エイリアス
        //! @note 引数は OS の入力をエンジン共通の形にそろえたもの
        //--------------------------------------------------------------
        using InputCallback = std::function<void(const Tsukino::Input::InputEvent&)>;

        //--------------------------------------------------------------
        // リサイズ通知コールバックの型エイリアス
        //! @note 引数は新しいクライアント領域の幅・高さ（ピクセル）
        //--------------------------------------------------------------
        using ResizeCallback = std::function<void(int, int)>;

        //--------------------------------------------------------------
        // フォーカス喪失通知コールバックの型エイリアス
        //--------------------------------------------------------------
        using FocusLostCallback = std::function<void()>;

        //--------------------------------------------------------------
        // PC 全体のマウスボタンの通知コールバックの型エイリアス
        //! @note 引数はボタン（LButton / RButton / MButton）と、押したなら true・離したなら false
        //--------------------------------------------------------------
        using GlobalMouseCallback = std::function<void(Tsukino::Input::KeyCode, bool)>;

        //! PC 全体のキー入力の通知（SetGlobalKeyPressCallback）。どのキーかは渡さない
        using GlobalKeyPressCallback = std::function<void()>;

        //--------------------------------------------------------------
        //! アプリの状態の変化（主にスマホ）です。
        //--------------------------------------------------------------
        enum class AppLifecycle {
            WillEnterBackground,    //!< 裏へ回る（スマホのホーム画面へ戻ったときなど）。音と描画を止める
            DidEnterForeground,     //!< 表へ戻った。描画先を付け直して再開する
            LowMemory,              //!< OS からメモリが足りないと知らされた
        };

        //--------------------------------------------------------------
        // アプリの状態の通知コールバックの型エイリアス
        //--------------------------------------------------------------
        using LifecycleCallback = std::function<void(AppLifecycle)>;

        //--------------------------------------------------------------
        // クリックスルー判定コールバックの型エイリアス
        //! @note 引数はスクリーン座標。true を返すとクリック透過を解除する。
        //--------------------------------------------------------------
        using HitTestCallback = std::function<bool(int, int)>;

        //--------------------------------------------------------------
        // コンストラクタ
        //--------------------------------------------------------------
        Window();

        //--------------------------------------------------------------
        // デストラクタ
        //--------------------------------------------------------------
        ~Window();

        Window(const Window&)            = delete;
        Window& operator=(const Window&) = delete;

        //--------------------------------------------------------------
        // ウィンドウ生成
        //! @param title  [in] ウィンドウタイトル（UTF-8）
        //! @param width  [in] クライアント領域の幅
        //! @param height [in] クライアント領域の高さ
        //! @param style  [in] ウィンドウスタイル
        //! @return ウィンドウの生成に成功した場合は true、失敗した場合は false
        //--------------------------------------------------------------
        [[nodiscard]]
        bool Create(const std::string& title, int width, int height, WindowStyle style = WindowStyle::Default);

        //--------------------------------------------------------------
        // メッセージ処理（false が返ればアプリ終了）
        //! @return true: 継続, false: 終了
        //--------------------------------------------------------------
        [[nodiscard]]
        bool ProcessMessages();

        //--------------------------------------------------------------
        // 入力通知コールバックを設定する関数
        //! @param callback [in] キー・マウス・タッチ・文字入力を受け取る関数
        //--------------------------------------------------------------
        void SetInputCallback(InputCallback callback) { m_inputCallback = std::move(callback); }

        //--------------------------------------------------------------
        // リサイズ通知コールバックを設定する関数
        //! @param callback [in] クライアント領域のサイズが変わったときに呼ばれる関数
        //! @note  スワップチェインの再構築に使う。設定しないとウィンドウを
        //!        リサイズしても描画解像度が追従せず、映像が引き伸ばされる。
        //--------------------------------------------------------------
        void SetResizeCallback(ResizeCallback callback) { m_resizeCallback = std::move(callback); }

        //--------------------------------------------------------------
        // フォーカス喪失通知コールバックを設定する関数
        //! @param callback [in] ウィンドウが入力フォーカスを失ったときに呼ばれる関数
        //! @note  キーの押下状態をクリアするために使う。
        //!        キーを離した通知はフォーカス移動先のウィンドウへ届くため、
        //!        これを行わないと Alt+Tab でキーが押しっぱなしのまま残る。
        //--------------------------------------------------------------
        void SetFocusLostCallback(FocusLostCallback callback) { m_focusLostCallback = std::move(callback); }

        //--------------------------------------------------------------
        // アプリの状態の通知コールバックを設定する関数
        //! @param callback [in] 裏へ回る・表へ戻るなどのときに呼ばれる関数
        //--------------------------------------------------------------
        void SetLifecycleCallback(LifecycleCallback callback) { m_lifecycleCallback = std::move(callback); }

        //--------------------------------------------------------------
        //! 画面のうち、切り欠きや角の丸み・ホームバーに隠れない四角です（ピクセル）。
        //--------------------------------------------------------------
        struct SafeArea {
            int x      = 0;    //!< 左端
            int y      = 0;    //!< 上端
            int width  = 0;    //!< 幅
            int height = 0;    //!< 高さ
        };

        //--------------------------------------------------------------
        //! 画面全体での四角です（スクリーン座標。複数の画面では左端・上端が負になることもある）。
        //--------------------------------------------------------------
        struct ScreenRect {
            int x      = 0;    //!< 左端
            int y      = 0;    //!< 上端
            int width  = 0;    //!< 幅
            int height = 0;    //!< 高さ
        };

        //! ウィンドウの位置と大きさを取得します。
        //! @return スクリーン座標の四角。生成前は大きさ 0。最小化している間は、元に戻したときの四角
        [[nodiscard]]
        ScreenRect GetBounds() const;

        //! ウィンドウの位置と大きさを変えます。
        //! @param  [in] bounds スクリーン座標の四角（枠は含まない）
        //! @note   描画の大きさは、次の ProcessMessages のあとに変わる。最小化している間は覚えておき、元に戻ったときに変える
        void SetBounds(const ScreenRect& bounds);

        //! ウィンドウのある画面のうち、タスクバーなどに隠れない四角を取得します。
        //! @return スクリーン座標の四角
        [[nodiscard]]
        ScreenRect GetWorkArea() const;

        //! 渡した四角がいちばん大きく重なる画面の、タスクバーなどに隠れない四角を取得します。
        //! @param  [in] bounds スクリーン座標の四角（前回の位置へ戻す前に、画面の外でないかを確かめるのに使う）
        //! @return スクリーン座標の四角
        [[nodiscard]]
        ScreenRect GetWorkArea(const ScreenRect& bounds) const;

        //! OS の拡大率を取得します。
        //! @return 100% なら 1、150% なら 1.5
        //! @note   Windows ではウィンドウの大きさをピクセルで指定するので、見た目の大きさを揃えるにはこれを掛ける
        [[nodiscard]]
        float GetDisplayScale() const;

        //! カーソルの位置を取得します。
        //! @param  [out] x スクリーン座標の X
        //! @param  [out] y スクリーン座標の Y
        //! @note   カーソルがウィンドウの外にあっても取れる
        static void GetCursorScreenPosition(int* x, int* y);

        //! タスクバーと Alt+Tab に出すかを切り替えます（Windows のみ）。
        //! @param  [in] visible 出すなら true（既定）
        //! @note   切り替えるとき、ウィンドウはいったん隠れる。最初の描画より前に呼ぶとよい
        void SetTaskbarVisible(bool visible);

        //! ほかのアプリの上も含めた、PC 全体のマウスボタンの通知を受け取ります（Windows のみ）。
        //! @param  [in] callback 通知先。nullptr で受け取りをやめる
        //! @return 受け取りを始められたら true（nullptr を渡したときも true）
        //! @note   通知は ProcessMessages の中で、メインスレッドに届く。InputSystem には書かない。
        //!         キーボードと座標は扱わない。フックと違い、ほかのアプリの操作を遅らせない
        bool SetGlobalMouseCallback(GlobalMouseCallback callback);

        //! ほかのアプリの上も含めて、PC のどこかでキーが押されたことの通知を受け取ります（Windows のみ）。
        //! @param  [in] callback 通知先。nullptr で受け取りをやめる
        //! @return 受け取りを始められたら true（nullptr を渡したときも true）
        //! @note   押した回数を数えるためのもの。ほかのアプリへの入力を読み取れないよう、どのキーかは渡さず、記録もしない。
        //!         押しっぱなしは1回と数える。通知は ProcessMessages の中で、メインスレッドに届く
        bool SetGlobalKeyPressCallback(GlobalKeyPressCallback callback);

        //--------------------------------------------------------------
        // UI を置いてよい四角を取得する関数
        //! @return 隠れない四角（ピクセル）。デスクトップではクライアント領域の全体
        //! @note   スマホでは、画面の切り欠きやホームバーを避けて UI を置くのに使う
        //--------------------------------------------------------------
        [[nodiscard]]
        SafeArea GetSafeArea() const;

        //--------------------------------------------------------------
        // アプリが裏に回っているかを取得する関数
        //! @return true: 裏に回っている（描画してはいけない）
        //--------------------------------------------------------------
        [[nodiscard]]
        bool IsInBackground() const {
            return m_inBackground;
        }

        //--------------------------------------------------------------
        // クリックスルー判定コールバックを設定する関数
        //! @param callback [in] マウス座標（スクリーン座標）を受け取り、
        //!                      クリック透過を解除すべきかを返す関数
        //! @note  ClickThrough スタイルのウィンドウでのみ意味を持つ。
        //--------------------------------------------------------------
        void SetHitTestCallback(HitTestCallback callback) { m_hitTestCallback = std::move(callback); }

        //--------------------------------------------------------------
        // SDL のウィンドウを取得する関数
        //! @return SDL のウィンドウ。生成前は nullptr
        //--------------------------------------------------------------
        [[nodiscard]]
        SDL_Window* GetSDLWindow() const {
            return m_window;
        }

        //--------------------------------------------------------------
        // OS のウィンドウハンドルを取得する関数（描画の初期化に渡す）
        //! @return Windows は HWND、macOS は NSWindow、iOS は CAMetalLayer、Android は ANativeWindow。
        //!         生成前は nullptr
        //--------------------------------------------------------------
        [[nodiscard]]
        void* GetNativeHandle() const;

        //--------------------------------------------------------------
        // ウィンドウの幅を取得する関数
        //! @return クライアント領域の幅（ピクセル）
        //--------------------------------------------------------------
        [[nodiscard]]
        int GetWidth() const {
            return m_width;
        }

        //--------------------------------------------------------------
        // ウィンドウの高さを取得する関数
        //! @return クライアント領域の高さ（ピクセル）
        //--------------------------------------------------------------
        [[nodiscard]]
        int GetHeight() const {
            return m_height;
        }

        //--------------------------------------------------------------
        // 動的に最前面表示を切り替える関数
        //! @param enable [in] true: 最前面表示, false: 通常表示
        //--------------------------------------------------------------
        void SetTopmost(bool enable);

        //--------------------------------------------------------------
        // 現在最前面かどうかを取得する関数
        //! @return true: 最前面表示, false: 通常表示
        //--------------------------------------------------------------
        [[nodiscard]]
        bool IsTopmost() const {
            return m_isTopmost;
        }

        //--------------------------------------------------------------
        //! @brief ウィンドウ更新モードを設定する関数
        //! @param mode [in] ウィンドウ更新モード
        //--------------------------------------------------------------
        void SetUpdateMode(UpdateMode mode);

        //--------------------------------------------------------------
        //! @brief クリック透過（WS_EX_TRANSPARENT）を動的に切り替える関数
        //! @param enabled [in] true: クリック透過を有効化, false: 無効化
        //!                     （このウィンドウが実際にクリックを受け取る）
        //! @note  ClickThrough スタイル以外と、Windows 以外の環境では何もしない。
        //--------------------------------------------------------------
        void SetClickThroughEnabled(bool enabled);

        //--------------------------------------------------------------
        //! @brief 登録済みの HitTestCallback を使って
        //!        クリック透過の有効/無効を更新する関数
        //! @param screenX [in] マウスのスクリーンX座標
        //! @param screenY [in] マウスのスクリーンY座標
        //--------------------------------------------------------------
        void UpdateClickThroughFromHitTest(int screenX, int screenY);

        //--------------------------------------------------------------
        //! @brief 低レベルフックから呼ばれる、入力をキューへ積むだけの関数
        //! @details フック内で重い処理（コールバック呼び出し等）を行うと、
        //!          そこにブレークポイントを置いた瞬間 OS 全体の
        //!          マウス/キーボード入力が止まってしまう
        //!          （WH_MOUSE_LL / WH_KEYBOARD_LL は同期呼び出しのため）。
        //!          そのためフックからは最小限のこの関数だけを呼び、
        //!          実処理は ProcessMessages() の中でメインループ側から行う。
        //! @param event [in] 積む入力
        //--------------------------------------------------------------
        void EnqueueInput(const Tsukino::Input::InputEvent& event);

        //--------------------------------------------------------------
        //! @brief 全画面表示の切り替え
        //! @param enable [in] true: 全画面表示, false: ウィンドウ表示
        //--------------------------------------------------------------
        void SetFullscreen(bool enable);

        //--------------------------------------------------------------
        //! @brief OSカーソルの表示/非表示を切り替える関数
        //! @param visible [in] true: 表示, false: 非表示
        //--------------------------------------------------------------
        void SetCursorVisible(bool visible);

        //--------------------------------------------------------------
        //! @brief ウィンドウがフォアグラウンド（フォーカスされている）かを取得する関数
        //! @return true: フォーカスされている, false: されていない
        //--------------------------------------------------------------
        [[nodiscard]]
        bool IsFocused() const;

        //--------------------------------------------------------------
        //! @brief OSカーソルをクライアント領域の中央へ移動する関数
        //! @details マウスルック（無限に回転できるカメラ操作）を実現するために、
        //!          毎フレーム呼び出してカーソルを中央へ戻す用途を想定している
        //--------------------------------------------------------------
        void CenterCursor();

        //! ウィンドウを閉じるよう頼みます（ゲームの「終わる」ボタンなど）。
        //! @note   次の ProcessMessages が false を返す
        void RequestClose();

        //! 既定のブラウザでページを開きます。プレイヤーが押したときだけ呼んでください。
        //! @param  [in] url アドレス（http:// か https:// で始まる物だけ）
        //! @return 開けたら true
        static bool OpenUrl(const std::string& url);

    private:
        //--------------------------------------------------------------
        //! @brief 入力を通知先へ渡す関数
        //! @param event [in] 渡す入力
        //--------------------------------------------------------------
        void NotifyInput(const Tsukino::Input::InputEvent& event);

        //--------------------------------------------------------------
        //! @brief クリックスルーの場合に、フックを有効化する関数
        //--------------------------------------------------------------
        void EnableHooksIfClickThrough();

        //--------------------------------------------------------------
        //! @brief フックの状態を更新する関数
        //! @param shouldInstall [in] true: フックをインストール, false: フックをアンインストール
        //--------------------------------------------------------------
        void UpdateHookState(bool shouldInstall);

        //--------------------------------------------------------------
        //! @brief キューに溜まった入力をまとめて処理する関数
        //! @details ProcessMessages() から毎フレーム呼ばれる。
        //!          フックが呼ばれるスレッドと同じ（メイン）スレッドから
        //!          しか呼ばれない前提のため、排他制御は行っていない。
        //--------------------------------------------------------------
        void DispatchQueuedInput();

        //--------------------------------------------------------------
        //! @brief ClickThrough スタイルの Windows 固有の設定を行う関数
        //--------------------------------------------------------------
        void ApplyClickThroughStyle();

        //--------------------------------------------------------------
        //! @brief exe に埋め込まれたアイコンをウィンドウへ設定する関数
        //--------------------------------------------------------------
        void ApplyEmbeddedIcon();

        std::vector<Tsukino::Input::InputEvent> m_inputQueue;    // フックから積まれた未処理の入力

        ScreenRect m_pendingBounds;    // 最小化している間に頼まれた位置と大きさ（無ければ大きさ 0）
        void*               m_globalMouseWindow = nullptr;    // PC 全体のマウスボタンを受け取る、見えないウィンドウ（HWND）
        GlobalMouseCallback m_globalMouseCallback;            // PC 全体のマウスボタンの通知先
        void*                  m_globalKeyWindow = nullptr;    // PC 全体のキー入力を受け取る、見えないウィンドウ（HWND）
        GlobalKeyPressCallback m_globalKeyPressCallback;       // PC 全体のキー入力の通知先

        SDL_Window* m_window    = nullptr;    // SDL のウィンドウ
        void*       m_metalView = nullptr;    // iOS で描画に使う Metal のビュー（SDL_MetalView。ほかの OS では nullptr）

        void* m_icon      = nullptr;    // exe に埋め込まれた大きいアイコン（HICON。無ければ nullptr）
        void* m_iconSmall = nullptr;    // exe に埋め込まれた小さいアイコン（HICON。無ければ nullptr）

        int m_width  = 0;    // クライアント領域の幅（ピクセル）
        int m_height = 0;    // クライアント領域の高さ（ピクセル）

        bool m_isTopmost = false;    // ウィンドウが常に最前面にあるかどうかのフラグ

        WindowStyle m_style = WindowStyle::Default;    // これで現在のスタイルを記憶しておく

        UpdateMode m_updateMode = UpdateMode::ActiveOnly;    // デフォルトは通常

        InputCallback     m_inputCallback;           // 入力の通知先
        ResizeCallback    m_resizeCallback;          // クライアント領域のサイズ変更通知先
        FocusLostCallback m_focusLostCallback;       // フォーカス喪失通知先
        LifecycleCallback m_lifecycleCallback;       // アプリの状態の通知先
        bool              m_inBackground = false;    // アプリが裏に回っているか
        HitTestCallback   m_hitTestCallback;         // クリック透過の判定先

        bool m_clickThroughEnabled = true;    // 現在クリック透過が有効かどうか（無駄な切り替え防止用）

        bool m_isFullscreen = false;    // 全画面表示中かどうか

        int m_preFullscreenX      = 0;    // 全画面にする前のウィンドウの位置 X（ClickThrough 用）
        int m_preFullscreenY      = 0;    // 全画面にする前のウィンドウの位置 Y（ClickThrough 用）
        int m_preFullscreenWidth  = 0;    // 全画面にする前のウィンドウの幅（ClickThrough 用）
        int m_preFullscreenHeight = 0;    // 全画面にする前のウィンドウの高さ（ClickThrough 用）

        bool m_cursorVisible = true;    // OSカーソルが現在表示されているか
    };
}    // namespace Tsukino::Core
