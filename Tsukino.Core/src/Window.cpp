//--------------------------------------------------------------
//! @file	Window.cpp
//! @brief  ウィンドウ管理クラスの実装
//! @author 山﨑愛
//--------------------------------------------------------------
#include "Tsukino/Core/Window.hpp"
#include <Tsukino/Core/Log.hpp>

#include <SDL3/SDL_metal.h>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#include <SDL3/SDL.h>

// SDL_SetMainReady() のためだけに取り込む（main を SDL_main に置き換えさせない）
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

#include <bitset>
#include <cmath>

#if defined(_WIN32)
#include <Tsukino/Core/WindowsLean.hpp>
#include <dwmapi.h>
#endif

using Tsukino::Input::InputEvent;
using Tsukino::Input::InputEventType;
using Tsukino::Input::KeyCode;

//--------------------------------------------------------------
// SDL のキーから KeyCode への変換
//--------------------------------------------------------------
namespace {
    //--------------------------------------------------------------
    //! SDL のキーを、エンジンの KeyCode（Windows の仮想キーコードと同じ値）へ変換します。
    //! @param  [in] key      キーボード配列に従ったキー（文字キーの判定に使う）
    //! @param  [in] scancode キーの物理的な位置（文字以外のキーの判定に使う）
    //! @return 対応する KeyCode。対応するものが無ければ KeyCode::None
    //! @note   文字と数字は配列に従ったキーで見る（Windows の仮想キーコードと同じく、
    //!         AZERTY 配列なら A の刻印のキーが A になる）。
    //--------------------------------------------------------------
    KeyCode ToKeyCode(SDL_Keycode key, SDL_Scancode scancode) {
        if(key >= SDLK_A && key <= SDLK_Z) {
            return static_cast<KeyCode>(0x41 + (key - SDLK_A));
        }
        if(key >= SDLK_0 && key <= SDLK_9) {
            return static_cast<KeyCode>(0x30 + (key - SDLK_0));
        }
        if(scancode >= SDL_SCANCODE_F1 && scancode <= SDL_SCANCODE_F12) {
            return static_cast<KeyCode>(0x70 + (scancode - SDL_SCANCODE_F1));
        }
        if(scancode >= SDL_SCANCODE_KP_1 && scancode <= SDL_SCANCODE_KP_9) {
            return static_cast<KeyCode>(0x61 + (scancode - SDL_SCANCODE_KP_1));    // VK_NUMPAD1 〜
        }

        switch(scancode) {
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER:
            return KeyCode::Enter;
        case SDL_SCANCODE_ESCAPE:
            return KeyCode::Escape;
        case SDL_SCANCODE_BACKSPACE:
            return KeyCode::Backspace;
        case SDL_SCANCODE_TAB:
            return KeyCode::Tab;
        case SDL_SCANCODE_SPACE:
            return KeyCode::Space;
        case SDL_SCANCODE_LEFT:
            return KeyCode::Left;
        case SDL_SCANCODE_RIGHT:
            return KeyCode::Right;
        case SDL_SCANCODE_UP:
            return KeyCode::Up;
        case SDL_SCANCODE_DOWN:
            return KeyCode::Down;
        case SDL_SCANCODE_PAGEUP:
            return KeyCode::PageUp;
        case SDL_SCANCODE_PAGEDOWN:
            return KeyCode::PageDown;
        case SDL_SCANCODE_HOME:
            return KeyCode::Home;
        case SDL_SCANCODE_END:
            return KeyCode::End;
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT:
            return KeyCode::Shift;
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL:
            return KeyCode::Control;
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT:
            return KeyCode::Alt;
        case SDL_SCANCODE_INSERT:
            return static_cast<KeyCode>(0x2D);    // VK_INSERT
        case SDL_SCANCODE_DELETE:
            return static_cast<KeyCode>(0x2E);    // VK_DELETE
        case SDL_SCANCODE_CAPSLOCK:
            return static_cast<KeyCode>(0x14);    // VK_CAPITAL
        case SDL_SCANCODE_KP_0:
            return static_cast<KeyCode>(0x60);    // VK_NUMPAD0
        default:
            return KeyCode::None;
        }
    }

    //--------------------------------------------------------------
    //! SDL のマウスボタンを、エンジンの KeyCode へ変換します。
    //! @param  [in] button SDL のマウスボタン（SDL_BUTTON_LEFT など）
    //! @return 対応する KeyCode。対応するものが無ければ KeyCode::None
    //--------------------------------------------------------------
    KeyCode ToMouseKeyCode(Uint8 button) {
        switch(button) {
        case SDL_BUTTON_LEFT:
            return KeyCode::LButton;
        case SDL_BUTTON_RIGHT:
            return KeyCode::RButton;
        case SDL_BUTTON_MIDDLE:
            return KeyCode::MButton;
        default:
            return KeyCode::None;
        }
    }
}    // namespace

#if defined(_WIN32)
//--------------------------------------------------------------
// フックの定義（ClickThrough スタイル用。Windows のみ）
//--------------------------------------------------------------
namespace Tsukino::Core {
    static HHOOK   g_mouseHook = nullptr;
    static HHOOK   g_kbHook    = nullptr;
    static Window* g_instance  = nullptr;

    // exe に埋め込むアイコンのリソース名（Tools/premake/tsukino.lua の tsukino_icon() と揃える）
    static constexpr const TCHAR* kAppIconResourceName = TEXT("TSUKINO_APP_ICON");

    //--------------------------------------------------------------
    //! フックで受け取った入力をウィンドウのキューへ積みます。
    //! @param  [in] event 積む入力
    //! @note   フック内では通知先を直接呼ばず、キューへ積むだけにする。
    //!         直接呼ぶと、その先（InputSystemやゲームロジック）にブレークポイントを
    //!         置いた瞬間、同期呼び出しであるWH_MOUSE_LL/WH_KEYBOARD_LLの性質上、
    //!         OS全体のマウス/キーボード入力が止まってしまうため。
    //--------------------------------------------------------------
    static void DispatchInput(const InputEvent& event) {
        if(g_instance) {
            g_instance->EnqueueInput(event);
        }
    }

    //--------------------------------------------------------------
    //! キーボードの低レベルフックです。
    //! @param  [in] nCode  フックの処理コード
    //! @param  [in] wParam キーのメッセージの種類
    //! @param  [in] lParam KBDLLHOOKSTRUCT へのポインタ
    //! @return 次のフックの戻り値
    //--------------------------------------------------------------
    static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
        if(nCode == HC_ACTION) {
            const KBDLLHOOKSTRUCT* pKbd = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);

            InputEvent event;
            event.type = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) ? InputEventType::KeyDown : InputEventType::KeyUp;
            event.key  = static_cast<KeyCode>(pKbd->vkCode);    // KeyCode は仮想キーコードと同じ値
            DispatchInput(event);
        }
        return CallNextHookEx(g_kbHook, nCode, wParam, lParam);
    }

    //--------------------------------------------------------------
    //! マウスの低レベルフックです。
    //! @param  [in] nCode  フックの処理コード
    //! @param  [in] wParam マウスのメッセージの種類
    //! @param  [in] lParam MSLLHOOKSTRUCT へのポインタ
    //! @return 次のフックの戻り値
    //--------------------------------------------------------------
    static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
        if(nCode == HC_ACTION) {
            const MSLLHOOKSTRUCT* pMouse = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

            // 座標はスクリーン座標のまま渡す（ClickThrough はデスクトップ全体を覆う前提）
            InputEvent event;
            event.x = pMouse->pt.x;
            event.y = pMouse->pt.y;

            switch(wParam) {
            case WM_MOUSEMOVE:
                event.type = InputEventType::MouseMove;
                break;
            case WM_LBUTTONDOWN:
                event.type = InputEventType::KeyDown;
                event.key  = KeyCode::LButton;
                break;
            case WM_LBUTTONUP:
                event.type = InputEventType::KeyUp;
                event.key  = KeyCode::LButton;
                break;
            case WM_RBUTTONDOWN:
                event.type = InputEventType::KeyDown;
                event.key  = KeyCode::RButton;
                break;
            case WM_RBUTTONUP:
                event.type = InputEventType::KeyUp;
                event.key  = KeyCode::RButton;
                break;
            case WM_MBUTTONDOWN:
                event.type = InputEventType::KeyDown;
                event.key  = KeyCode::MButton;
                break;
            case WM_MBUTTONUP:
                event.type = InputEventType::KeyUp;
                event.key  = KeyCode::MButton;
                break;
            case WM_MOUSEWHEEL:
                event.type  = InputEventType::MouseWheel;
                event.wheel = static_cast<float>(static_cast<short>(HIWORD(pMouse->mouseData))) / static_cast<float>(WHEEL_DELTA);
                break;
            default:
                return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
            }
            DispatchInput(event);
        }
        return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
    }

    //--------------------------------------------------------------
    //! 低レベルフックを仕掛けます。
    //--------------------------------------------------------------
    static void InstallHooks() {
        g_mouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseProc, GetModuleHandle(nullptr), 0);
        g_kbHook    = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandle(nullptr), 0);
    }

    //--------------------------------------------------------------
    //! 低レベルフックを外します。
    //--------------------------------------------------------------
    static void UninstallHooks() {
        if(g_mouseHook) {
            UnhookWindowsHookEx(g_mouseHook);
            g_mouseHook = nullptr;
        }
        if(g_kbHook) {
            UnhookWindowsHookEx(g_kbHook);
            g_kbHook = nullptr;
        }
    }

    // Raw Input の機器の種類（HID の Usage）
    static constexpr USHORT kRawUsagePageGeneric = 0x01;
    static constexpr USHORT kRawUsageMouse       = 0x02;
    static constexpr USHORT kRawUsageKeyboard    = 0x06;

    //--------------------------------------------------------------
    //! PC 全体のマウスボタンを受け取るウィンドウの処理です。
    //! @param  [in] hwnd    ウィンドウ
    //! @param  [in] message メッセージの種類
    //! @param  [in] wParam  メッセージの引数
    //! @param  [in] lParam  メッセージの引数（WM_INPUT では HRAWINPUT）
    //! @return メッセージの処理結果
    //--------------------------------------------------------------
    static LRESULT CALLBACK GlobalMouseProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        if(message == WM_INPUT) {
            RAWINPUT   input{};
            UINT       size     = sizeof(input);
            const auto callback = reinterpret_cast<Window::GlobalMouseCallback*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            const UINT read     = ::GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER));
            if(callback && read != static_cast<UINT>(-1) && input.header.dwType == RIM_TYPEMOUSE) {
                // Raw Input は物理的なボタンを返すので、左右の入れ替えの設定はここで合わせる
                const bool    swapped = ::GetSystemMetrics(SM_SWAPBUTTON) != 0;
                const KeyCode left    = swapped ? KeyCode::RButton : KeyCode::LButton;
                const KeyCode right   = swapped ? KeyCode::LButton : KeyCode::RButton;
                const struct {
                    USHORT  flag;
                    KeyCode key;
                    bool    pressed;
                } buttons[] = {
                    {RI_MOUSE_LEFT_BUTTON_DOWN,   left,             true },
                    {RI_MOUSE_LEFT_BUTTON_UP,     left,             false},
                    {RI_MOUSE_RIGHT_BUTTON_DOWN,  right,            true },
                    {RI_MOUSE_RIGHT_BUTTON_UP,    right,            false},
                    {RI_MOUSE_MIDDLE_BUTTON_DOWN, KeyCode::MButton, true },
                    {RI_MOUSE_MIDDLE_BUTTON_UP,   KeyCode::MButton, false},
                };

                // 通知先が受け取りをやめても壊れないよう、写しを呼ぶ
                const Window::GlobalMouseCallback notify = *callback;
                for(const auto& button : buttons) {
                    if(notify && (input.data.mouse.usButtonFlags & button.flag) != 0) {
                        notify(button.key, button.pressed);
                    }
                }
            }
        }
        return ::DefWindowProcW(hwnd, message, wParam, lParam);    // WM_INPUT の後始末もここで行われる
    }

    // 押されているキー。押しっぱなしの繰り返しを数えないためだけに使い、離されれば消える
    static std::bitset<768> g_globalKeysDown;

    //--------------------------------------------------------------
    //! PC 全体のキー入力を受け取るウィンドウの処理です。
    //! @param  [in] hwnd    ウィンドウ
    //! @param  [in] message メッセージの種類
    //! @param  [in] wParam  メッセージの引数
    //! @param  [in] lParam  メッセージの引数（WM_INPUT では HRAWINPUT）
    //! @return メッセージの処理結果
    //--------------------------------------------------------------
    static LRESULT CALLBACK GlobalKeyProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        if(message == WM_INPUT) {
            RAWINPUT   input{};
            UINT       size     = sizeof(input);
            const auto callback = reinterpret_cast<Window::GlobalKeyPressCallback*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            const UINT read     = ::GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER));
            if(callback && read != static_cast<UINT>(-1) && input.header.dwType == RIM_TYPEKEYBOARD) {
                const RAWKEYBOARD& key = input.data.keyboard;
                // VKey が 255 のものは、矢印キーなどに付いてくる見せかけの信号
                if(key.VKey != 255 && key.MakeCode != KEYBOARD_OVERRUN_MAKE_CODE) {
                    // ソフトウェアが送った入力には MakeCode が無いことがあるので、そのときは仮想キーで見分ける
                    const size_t index   = key.MakeCode != 0 ? (key.MakeCode & 0xFFu) | ((key.Flags & RI_KEY_E0) != 0 ? 0x100u : 0u)
                                                             : (key.VKey & 0xFFu) | 0x200u;
                    const bool   pressed = (key.Flags & RI_KEY_BREAK) == 0;
                    const bool   first   = pressed && !g_globalKeysDown[index];
                    g_globalKeysDown[index] = pressed;

                    // 通知先が受け取りをやめても壊れないよう、写しを呼ぶ
                    const Window::GlobalKeyPressCallback notify = *callback;
                    if(first && notify) {
                        notify();
                    }
                }
            }
        }
        return ::DefWindowProcW(hwnd, message, wParam, lParam);
    }

    //--------------------------------------------------------------
    //! Raw Input を受け取る、見えないウィンドウを作ります。
    //! @param  [in] className ウィンドウのクラス名
    //! @param  [in] procedure ウィンドウの処理
    //! @param  [in] usage     受け取る機器の種類
    //! @param  [in] callback  処理の中で使う通知先（ウィンドウより長く生きること）
    //! @return 作ったウィンドウ。失敗したら nullptr
    //! @note   メッセージは SDL_PollEvent がこのスレッドの分をまとめて配るので、ProcessMessages の中で届く
    //--------------------------------------------------------------
    static HWND OpenRawInputWindow(const wchar_t* className, WNDPROC procedure, USHORT usage, void* callback) {
        const HINSTANCE instance = ::GetModuleHandleW(nullptr);
        WNDCLASSW       windowClass{};
        windowClass.lpfnWndProc   = procedure;
        windowClass.hInstance     = instance;
        windowClass.lpszClassName = className;
        ::RegisterClassW(&windowClass);    // 2回目以降は登録済みで失敗するが、そのまま使える

        const HWND hwnd = ::CreateWindowExW(0, className, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr);
        if(!hwnd)
            return nullptr;
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(callback));

        // INPUTSINK: 自分が前面に無くても届く
        const RAWINPUTDEVICE device{kRawUsagePageGeneric, usage, RIDEV_INPUTSINK, hwnd};
        if(!::RegisterRawInputDevices(&device, 1, sizeof(device))) {
            ::DestroyWindow(hwnd);
            return nullptr;
        }
        return hwnd;
    }

    //--------------------------------------------------------------
    //! Raw Input の受け取りをやめ、ウィンドウを破棄します。
    //! @param  [in] hwnd  OpenRawInputWindow で作ったウィンドウ
    //! @param  [in] usage 受け取っていた機器の種類
    //--------------------------------------------------------------
    static void CloseRawInputWindow(HWND hwnd, USHORT usage) {
        const RAWINPUTDEVICE device{kRawUsagePageGeneric, usage, RIDEV_REMOVE, nullptr};
        ::RegisterRawInputDevices(&device, 1, sizeof(device));
        ::DestroyWindow(hwnd);
    }
}    // namespace Tsukino::Core
#endif

// 名前空間 : Tsukino::Core
namespace Tsukino::Core {
    //--------------------------------------------------------------
    //! @brief コンストラクタ
    //--------------------------------------------------------------
    Window::Window() = default;

    //--------------------------------------------------------------
    //! @brief デストラクタ
    //--------------------------------------------------------------
    Window::~Window() {
#if defined(_WIN32)
        UninstallHooks();    // 確実にアンフック
        if(g_instance == this) {
            g_instance = nullptr;
        }
#endif

        //--------------------------------------------------------------
        // ウィンドウの破棄より前に通知先を必ず切る。
        // 通知先は一般に Window より先に破棄されるオブジェクトを掴んでいるため、
        // 破棄の途中で届いた通知から解放済みオブジェクトを呼び出さないようにする。
        //--------------------------------------------------------------
        m_inputCallback     = nullptr;
        m_resizeCallback    = nullptr;
        m_focusLostCallback = nullptr;
        m_lifecycleCallback = nullptr;
        m_hitTestCallback   = nullptr;
        SetGlobalMouseCallback(nullptr);
        SetGlobalKeyPressCallback(nullptr);

        if(m_metalView) {
            SDL_Metal_DestroyView(static_cast<SDL_MetalView>(m_metalView));
            m_metalView = nullptr;
        }
        if(m_window) {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }

#if defined(_WIN32)
        // LoadImage で読んだアイコンは共有されないので自分で解放する（ウィンドウ破棄の後）
        if(m_icon) {
            DestroyIcon(static_cast<HICON>(m_icon));
            m_icon = nullptr;
        }
        if(m_iconSmall) {
            DestroyIcon(static_cast<HICON>(m_iconSmall));
            m_iconSmall = nullptr;
        }
#endif
    }

    //--------------------------------------------------------------
    //! @brief ウィンドウ生成
    //--------------------------------------------------------------
    bool Window::Create(const std::string& title, int width, int height, WindowStyle style) {
        m_style = style;

        //--------------------------------------------------------------
        // SDL の初期化
        //
        // アプリの main を SDL_main.h なしで書いた場合にも動くよう、main の準備ができたことを伝える（二重に呼んでも害は無い）。
        // IME の変換中の文字列はゲーム側で描く（OS 標準の変換窓は出さない。候補の窓は OS に任せる）
        //--------------------------------------------------------------
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition");
        if(!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", SDL_GetError(), nullptr);
            return false;
        }

        //--------------------------------------------------------------
        // スタイルに応じたフラグ
        //--------------------------------------------------------------
        SDL_WindowFlags flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;
        switch(style) {
        case WindowStyle::Default:
            flags |= SDL_WINDOW_RESIZABLE;
            break;
        case WindowStyle::Popup:
            flags |= SDL_WINDOW_BORDERLESS;
            break;
        case WindowStyle::ClickThrough:
            flags |= SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP;
            break;
        }
#if defined(__APPLE__)
        flags |= SDL_WINDOW_METAL;    // Apple の OS では Metal で描く
#endif

        //--------------------------------------------------------------
        // ウィンドウ作成
        //--------------------------------------------------------------
        m_window = SDL_CreateWindow(title.c_str(), width, height, flags);
        if(!m_window) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to create the window.", nullptr);
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            return false;
        }

#if defined(__APPLE__) && TARGET_OS_IPHONE
        // iOS では、描画の初期化へ渡す CAMetalLayer を持つビューを作る
        m_metalView = SDL_Metal_CreateView(m_window);
#endif

        // 描画に使う大きさは、画面の拡大率を掛けたピクセル数
        SDL_GetWindowSizeInPixels(m_window, &m_width, &m_height);

        ApplyEmbeddedIcon();

        // ClickThroughなら、はじめから最前面表示にする
        if(style == WindowStyle::ClickThrough) {
            ApplyClickThroughStyle();
            m_isTopmost = true;
        } else {
            m_isTopmost = false;
        }

        EnableHooksIfClickThrough();

        // ウィンドウの作成に成功した場合は true を返す
        return true;
    }

    //--------------------------------------------------------------
    //! @brief メッセージ処理
    //--------------------------------------------------------------
    bool Window::ProcessMessages() {
        // ウィンドウ座標（OS の拡大率で縮んだ座標）から描画のピクセルへの倍率
        const float density = m_window ? SDL_GetWindowPixelDensity(m_window) : 1.0f;
        const auto  toPixel = [density](float value) { return static_cast<i32>(std::lround(value * density)); };

        SDL_Event sdlEvent;
        while(SDL_PollEvent(&sdlEvent)) {
            InputEvent event;

            switch(sdlEvent.type) {
            //--------------------------------------------------------------
            // 終了
            //--------------------------------------------------------------
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                return false;

            //--------------------------------------------------------------
            // キーボード
            //--------------------------------------------------------------
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                event.type   = (sdlEvent.type == SDL_EVENT_KEY_DOWN) ? InputEventType::KeyDown : InputEventType::KeyUp;
                event.key    = ToKeyCode(sdlEvent.key.key, sdlEvent.key.scancode);
                event.repeat = sdlEvent.key.repeat;
                if(event.key != KeyCode::None) {
                    NotifyInput(event);
                }
                break;

            //--------------------------------------------------------------
            // マウス（タッチから SDL が作ったものも含む）
            //--------------------------------------------------------------
            case SDL_EVENT_MOUSE_MOTION:
                event.type      = InputEventType::MouseMove;
                event.x         = toPixel(sdlEvent.motion.x);
                event.y         = toPixel(sdlEvent.motion.y);
                event.fromTouch = (sdlEvent.motion.which == SDL_TOUCH_MOUSEID);
                NotifyInput(event);
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                event.type      = (sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN) ? InputEventType::KeyDown : InputEventType::KeyUp;
                event.key       = ToMouseKeyCode(sdlEvent.button.button);
                event.x         = toPixel(sdlEvent.button.x);
                event.y         = toPixel(sdlEvent.button.y);
                event.fromTouch = (sdlEvent.button.which == SDL_TOUCH_MOUSEID);
                if(event.key != KeyCode::None) {
                    NotifyInput(event);
                }
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                event.type  = InputEventType::MouseWheel;
                event.wheel = sdlEvent.wheel.y;
                // OS の設定で向きが逆になっているときは、奥へ回すと正にそろえる
                if(sdlEvent.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
                    event.wheel = -event.wheel;
                }
                NotifyInput(event);
                break;

            //--------------------------------------------------------------
            // 文字入力と IME
            //--------------------------------------------------------------
            case SDL_EVENT_TEXT_INPUT:
                event.type = InputEventType::TextInput;
                event.text = sdlEvent.text.text ? sdlEvent.text.text : "";
                NotifyInput(event);
                break;

            case SDL_EVENT_TEXT_EDITING:
                event.type = InputEventType::TextEditing;
                event.text = sdlEvent.edit.text ? sdlEvent.edit.text : "";
                NotifyInput(event);
                break;

            //--------------------------------------------------------------
            // タッチ（座標は 0〜1 で届くので、クライアント領域のピクセルへ直す）
            //--------------------------------------------------------------
            case SDL_EVENT_FINGER_DOWN:
            case SDL_EVENT_FINGER_MOTION:
            case SDL_EVENT_FINGER_UP:
            case SDL_EVENT_FINGER_CANCELED:
                event.type     = (sdlEvent.type == SDL_EVENT_FINGER_DOWN)     ? InputEventType::TouchDown
                                 : (sdlEvent.type == SDL_EVENT_FINGER_MOTION) ? InputEventType::TouchMove
                                                                              : InputEventType::TouchUp;
                event.fingerId = static_cast<u64>(sdlEvent.tfinger.fingerID);
                event.x        = static_cast<i32>(std::lround(sdlEvent.tfinger.x * static_cast<float>(m_width)));
                event.y        = static_cast<i32>(std::lround(sdlEvent.tfinger.y * static_cast<float>(m_height)));
                NotifyInput(event);
                break;

            //--------------------------------------------------------------
            // クライアント領域のサイズ変更をレンダラーへ伝える
            //
            // これを行わないとスワップチェインのバックバッファが元のサイズのまま
            // 残り、映像が引き伸ばされてアスペクト比が崩れる。
            // 最小化時の 0 サイズは作れないので無視する
            //--------------------------------------------------------------
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                if(sdlEvent.window.data1 > 0 && sdlEvent.window.data2 > 0) {
                    m_width  = sdlEvent.window.data1;
                    m_height = sdlEvent.window.data2;
                    if(m_resizeCallback) {
                        m_resizeCallback(m_width, m_height);
                    }
                }
                break;

            //--------------------------------------------------------------
            // 最小化から戻った。その間に頼まれた位置と大きさへ変える
            //--------------------------------------------------------------
            case SDL_EVENT_WINDOW_RESTORED:
                if(m_pendingBounds.width > 0) {
                    SetBounds(m_pendingBounds);
                }
                break;

            //--------------------------------------------------------------
            // フォーカス
            //
            // キーを押したまま Alt+Tab するとキーを離した通知は移動先のウィンドウへ
            // 届くため、こちらには来ない。クリアしないと押されっぱなしとして残り続ける
            //--------------------------------------------------------------
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                if(m_updateMode == UpdateMode::ActiveOnly) {
                    UpdateHookState(false);
                }
                if(m_focusLostCallback) {
                    m_focusLostCallback();
                }
                break;

            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                if(m_updateMode == UpdateMode::ActiveOnly) {
                    UpdateHookState(true);
                }
                break;

            //--------------------------------------------------------------
            // アプリの状態（スマホ）。裏に回っている間は描画しない
            // （iOS は裏で Metal に描くと落とされる。Android は描画先のウィンドウが消える）
            //--------------------------------------------------------------
            case SDL_EVENT_WILL_ENTER_BACKGROUND:
                m_inBackground = true;
                if(m_lifecycleCallback) {
                    m_lifecycleCallback(AppLifecycle::WillEnterBackground);
                }
                break;

            case SDL_EVENT_DID_ENTER_FOREGROUND:
                m_inBackground = false;
                if(m_lifecycleCallback) {
                    m_lifecycleCallback(AppLifecycle::DidEnterForeground);
                }
                break;

            case SDL_EVENT_LOW_MEMORY:
                if(m_lifecycleCallback) {
                    m_lifecycleCallback(AppLifecycle::LowMemory);
                }
                break;

            case SDL_EVENT_TERMINATING:
                return false;

            default:
                break;
            }
        }

        // 低レベルフックが積んだ入力をこのタイミングでまとめて処理する
        DispatchQueuedInput();

        // メッセージの処理が完了したら true を返す（アプリケーションは継続）
        return true;
    }

    //--------------------------------------------------------------
    //! @brief UI を置いてよい四角を取得する関数
    //--------------------------------------------------------------
    Window::SafeArea Window::GetSafeArea() const {
        SafeArea area{0, 0, m_width, m_height};
        SDL_Rect rect{};
        if(!m_window || !SDL_GetWindowSafeArea(m_window, &rect))
            return area;

        // SDL はウィンドウ座標（OS の拡大率で縮んだ座標）で返すので、ピクセルへ直す
        const float density = SDL_GetWindowPixelDensity(m_window);
        const float scale   = (density > 0.0f) ? density : 1.0f;
        area.x              = static_cast<int>(std::lround(static_cast<float>(rect.x) * scale));
        area.y              = static_cast<int>(std::lround(static_cast<float>(rect.y) * scale));
        area.width          = static_cast<int>(std::lround(static_cast<float>(rect.w) * scale));
        area.height         = static_cast<int>(std::lround(static_cast<float>(rect.h) * scale));
        return area;
    }

    //--------------------------------------------------------------
    //! @brief OS のウィンドウハンドルを取得する関数
    //--------------------------------------------------------------
    void* Window::GetNativeHandle() const {
        if(!m_window)
            return nullptr;

        [[maybe_unused]] const SDL_PropertiesID properties = SDL_GetWindowProperties(m_window);
#if defined(_WIN32)
        return SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#elif defined(__APPLE__) && TARGET_OS_IPHONE
        return m_metalView ? SDL_Metal_GetLayer(static_cast<SDL_MetalView>(m_metalView)) : nullptr;
#elif defined(__APPLE__)
        return SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
#elif defined(__ANDROID__)
        return SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);
#else
        return nullptr;
#endif
    }

    //--------------------------------------------------------------
    //! @brief 入力を通知先へ渡す関数
    //--------------------------------------------------------------
    void Window::NotifyInput(const InputEvent& event) {
        if(m_inputCallback) {
            m_inputCallback(event);
        }
    }

    //--------------------------------------------------------------
    //! @brief 低レベルフックから呼ばれる、入力をキューへ積むだけの関数
    //--------------------------------------------------------------
    void Window::EnqueueInput(const InputEvent& event) {
        m_inputQueue.push_back(event);
    }

    //--------------------------------------------------------------
    //! @brief キューに溜まった入力をまとめて処理する関数
    //--------------------------------------------------------------
    void Window::DispatchQueuedInput() {
        if(m_inputQueue.empty())
            return;

        // 処理中（通知先のゲームロジック等）に EnqueueInput が再入されても、
        // 走査中のベクタを壊さないようにローカルへ退避してから処理する
        std::vector<InputEvent> events;
        events.swap(m_inputQueue);

        for(const InputEvent& event : events) {
            NotifyInput(event);

            if(event.type == InputEventType::MouseMove) {
                UpdateClickThroughFromHitTest(event.x, event.y);
            }
        }
    }

    //--------------------------------------------------------------
    //! @brief ClickThrough スタイルの Windows 固有の設定を行う関数
    //--------------------------------------------------------------
    void Window::ApplyClickThroughStyle() {
#if defined(_WIN32)
        HWND hwnd = static_cast<HWND>(GetNativeHandle());
        if(!hwnd)
            return;

        // クリックを背面へ通すレイヤードウィンドウにする
        LONG_PTR exStyle = ::GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        ::SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle | WS_EX_LAYERED | WS_EX_TRANSPARENT);

        // レイヤードウィンドウとしてアルファを使用可能にする（透明度255 = 不透明で初期化）
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);

        // DWM に対して、クライアント領域全体を「透明なフレーム」として拡張するよう指示
        MARGINS margins = {-1, -1, -1, -1};    // 全体に適用する特殊な値
        DwmExtendFrameIntoClientArea(hwnd, &margins);
#endif
    }

    //--------------------------------------------------------------
    //! @brief exe に埋め込まれたアイコンをウィンドウへ設定する関数
    //--------------------------------------------------------------
    void Window::ApplyEmbeddedIcon() {
#if defined(_WIN32)
        HWND hwnd = static_cast<HWND>(GetNativeHandle());
        if(!hwnd)
            return;

        //--------------------------------------------------------------
        // exe に埋め込まれたアイコンの読み込み（tsukino_icon() で埋め込んだもの）
        //
        // タイトルバー・Alt+Tab 用の大きいアイコンと、タスクバー・左上用の
        // 小さいアイコンを、それぞれ表示サイズに合わせて .ico から選ばせる。
        // 埋め込まれていなければ何もせず、SDL の既定のアイコンのままにする
        //--------------------------------------------------------------
        HINSTANCE instance = GetModuleHandle(nullptr);
        HICON     icon     = static_cast<HICON>(
            LoadImage(instance, kAppIconResourceName, IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
        HICON iconSmall = static_cast<HICON>(
            LoadImage(instance, kAppIconResourceName, IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
        if(icon) {
            SendMessage(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
        }
        if(iconSmall) {
            SendMessage(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(iconSmall));
        }
        m_icon      = icon;
        m_iconSmall = iconSmall;
#endif
    }

    //--------------------------------------------------------------
    //! @brief クリック透過（WS_EX_TRANSPARENT）を動的に切り替える関数
    //--------------------------------------------------------------
    void Window::SetClickThroughEnabled(bool enabled) {
        if(m_style != WindowStyle::ClickThrough)
            return;
        if(!m_window || m_clickThroughEnabled == enabled)
            return;

        m_clickThroughEnabled = enabled;

#if defined(_WIN32)
        HWND     hwnd    = static_cast<HWND>(GetNativeHandle());
        LONG_PTR exStyle = ::GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        if(enabled) {
            exStyle |= WS_EX_TRANSPARENT;
        } else {
            exStyle &= ~WS_EX_TRANSPARENT;
        }
        ::SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle);
#endif
    }

    //--------------------------------------------------------------
    //! @brief 登録済みの HitTestCallback を使って
    //!        クリック透過の有効/無効を更新する関数
    //--------------------------------------------------------------
    void Window::UpdateClickThroughFromHitTest(int screenX, int screenY) {
        if(!m_hitTestCallback)
            return;

        bool wantsInput = m_hitTestCallback(screenX, screenY);
        SetClickThroughEnabled(!wantsInput);
    }

    //--------------------------------------------------------------
    //! @brief 動的に最前面表示を切り替える関数
    //--------------------------------------------------------------
    void Window::SetTopmost(bool enable) {
        m_isTopmost = enable;

        if(!m_window)
            return;

        SDL_SetWindowAlwaysOnTop(m_window, enable);
    }

    //------------------------------------------------------------------
    //! @brief フックの管理をウィンドウ側に寄せるためのロジック変更
    //------------------------------------------------------------------
    void Window::SetUpdateMode(UpdateMode mode) {
        m_updateMode = mode;

        //--------------------------------------------------------------
        // AlwaysResident なら常にフックを掛ける。
        // ActiveOnly なら自分が前面にあるときだけ掛ける。
        //--------------------------------------------------------------
        const bool shouldInstall = (m_updateMode == UpdateMode::AlwaysResident) || IsFocused();

        UpdateHookState(shouldInstall);
    }

    //--------------------------------------------------------------
    //! @brief クリックスルーの場合に、フックを有効化する関数
    //--------------------------------------------------------------
    void Window::EnableHooksIfClickThrough() {
#if defined(_WIN32)
        if(m_style == WindowStyle::ClickThrough) {
            g_instance = this;
            InstallHooks();
        }
#endif
    }

    //------------------------------------------------------------------
    //! @brief フックの状態を更新する関数
    //------------------------------------------------------------------
    void Window::UpdateHookState(bool shouldInstall) {
        if(m_style != WindowStyle::ClickThrough)
            return;

#if defined(_WIN32)
        if(shouldInstall) {
            if(!g_mouseHook && !g_kbHook) {    // フックが未登録の場合のみ
                g_instance = this;
                InstallHooks();
            }
        } else {
            if(g_mouseHook || g_kbHook) {    // フックが登録されている場合のみ
                UninstallHooks();
            }
            // フックが外れている間はヒットテストが走らないため、
            // クリック透過を「有効」に戻しておく（奪いっぱなしを防ぐ）
            SetClickThroughEnabled(true);
        }
#else
        (void)shouldInstall;
#endif
    }

    //--------------------------------------------------------------
    //! @brief 全画面表示の切り替え
    //--------------------------------------------------------------
    void Window::SetFullscreen(bool enable) {
        if(!m_window)
            return;
        if(m_isFullscreen == enable)
            return;

        m_isFullscreen = enable;

        if(m_style == WindowStyle::ClickThrough) {
            // ClickThroughの場合は「デスクトップ全体を覆う」挙動にする（最前面のまま）
            if(enable) {
                SDL_GetWindowPosition(m_window, &m_preFullscreenX, &m_preFullscreenY);
                SDL_GetWindowSize(m_window, &m_preFullscreenWidth, &m_preFullscreenHeight);

                SDL_Rect bounds{};
                if(SDL_GetDisplayBounds(SDL_GetDisplayForWindow(m_window), &bounds)) {
                    SDL_SetWindowPosition(m_window, bounds.x, bounds.y);
                    SDL_SetWindowSize(m_window, bounds.w, bounds.h);
                }
            } else {
                SDL_SetWindowPosition(m_window, m_preFullscreenX, m_preFullscreenY);
                SDL_SetWindowSize(m_window, m_preFullscreenWidth, m_preFullscreenHeight);
            }
        } else {
            // 通常のウィンドウは、デスクトップの解像度のまま枠なしで全画面にする
            SDL_SetWindowFullscreen(m_window, enable);
        }
    }

    //----------------------------------------------------------------------------
    //! 既定のブラウザでページを開きます。
    //----------------------------------------------------------------------------
    bool Window::OpenUrl(const std::string& url) {
        if(url.rfind("https://", 0) != 0 && url.rfind("http://", 0) != 0) {
            Log::Warn("Window::OpenUrl: only http and https addresses can be opened: " + url);
            return false;
        }
        if(!SDL_OpenURL(url.c_str())) {
            Log::Warn(std::string("Window::OpenUrl: ") + SDL_GetError());
            return false;
        }
        return true;
    }

    //----------------------------------------------------------------------------
    //! ウィンドウを閉じるよう頼みます。
    //----------------------------------------------------------------------------
    void Window::RequestClose() {
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&event);
    }

    //----------------------------------------------------------------------------
    //! ウィンドウの位置と大きさを取得します。
    //----------------------------------------------------------------------------
    Window::ScreenRect Window::GetBounds() const {
        if(m_pendingBounds.width > 0)
            return m_pendingBounds;
        ScreenRect bounds;
        if(m_window) {
            SDL_GetWindowPosition(m_window, &bounds.x, &bounds.y);
            SDL_GetWindowSize(m_window, &bounds.width, &bounds.height);
        }
        return bounds;
    }

    //----------------------------------------------------------------------------
    //! ウィンドウの位置と大きさを変えます。
    //----------------------------------------------------------------------------
    void Window::SetBounds(const ScreenRect& bounds) {
        if(!m_window || bounds.width <= 0 || bounds.height <= 0)
            return;
        // 最小化している間の変更は OS に届かず消えるので、元に戻るまで覚えておく
        if((SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED) != 0) {
            m_pendingBounds = bounds;
            return;
        }
        m_pendingBounds          = {};
        const ScreenRect current = GetBounds();
        if(bounds.width != current.width || bounds.height != current.height) {
            SDL_SetWindowSize(m_window, bounds.width, bounds.height);
        }
        if(bounds.x != current.x || bounds.y != current.y) {
            SDL_SetWindowPosition(m_window, bounds.x, bounds.y);
        }
    }

    //----------------------------------------------------------------------------
    //! ウィンドウのある画面の、隠れない四角を取得します。
    //----------------------------------------------------------------------------
    Window::ScreenRect Window::GetWorkArea() const {
        return GetWorkArea(GetBounds());
    }

    //----------------------------------------------------------------------------
    //! 渡した四角が重なる画面の、隠れない四角を取得します。
    //----------------------------------------------------------------------------
    Window::ScreenRect Window::GetWorkArea(const ScreenRect& bounds) const {
        const SDL_Rect rect{bounds.x, bounds.y, bounds.width, bounds.height};
        SDL_DisplayID  display = SDL_GetDisplayForRect(&rect);
        if(display == 0) {
            display = SDL_GetPrimaryDisplay();
        }
        SDL_Rect area{};
        if(!SDL_GetDisplayUsableBounds(display, &area))
            return bounds;
        return ScreenRect{area.x, area.y, area.w, area.h};
    }

    //----------------------------------------------------------------------------
    //! OS の拡大率を取得します。
    //----------------------------------------------------------------------------
    float Window::GetDisplayScale() const {
        const float scale = m_window ? SDL_GetWindowDisplayScale(m_window) : 0.0f;
        return scale > 0.0f ? scale : 1.0f;
    }

    //----------------------------------------------------------------------------
    //! カーソルの位置を取得します。
    //----------------------------------------------------------------------------
    void Window::GetCursorScreenPosition(int* x, int* y) {
        float cursorX = 0.0f, cursorY = 0.0f;
        SDL_GetGlobalMouseState(&cursorX, &cursorY);
        if(x)
            *x = static_cast<int>(std::lround(cursorX));
        if(y)
            *y = static_cast<int>(std::lround(cursorY));
    }

    //----------------------------------------------------------------------------
    //! タスクバーと Alt+Tab に出すかを切り替えます。
    //----------------------------------------------------------------------------
    void Window::SetTaskbarVisible([[maybe_unused]] bool visible) {
#if defined(_WIN32)
        HWND hwnd = static_cast<HWND>(GetNativeHandle());
        if(!hwnd)
            return;

        const LONG_PTR current = ::GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        const LONG_PTR style   = visible ? (current & ~WS_EX_TOOLWINDOW) : ((current & ~WS_EX_APPWINDOW) | WS_EX_TOOLWINDOW);
        if(style == current)
            return;

        // タスクバーは表示した瞬間のスタイルしか見ないので、いったん隠してから変える
        SDL_HideWindow(m_window);
        ::SetWindowLongPtr(hwnd, GWL_EXSTYLE, style);
        SDL_ShowWindow(m_window);
#endif
    }

    //----------------------------------------------------------------------------
    //! PC 全体のマウスボタンの通知を受け取ります。
    //----------------------------------------------------------------------------
    bool Window::SetGlobalMouseCallback(GlobalMouseCallback callback) {
        m_globalMouseCallback = std::move(callback);

#if defined(_WIN32)
        if(!m_globalMouseCallback) {
            if(m_globalMouseWindow) {
                CloseRawInputWindow(static_cast<HWND>(m_globalMouseWindow), kRawUsageMouse);
                m_globalMouseWindow = nullptr;
            }
            return true;
        }
        if(m_globalMouseWindow)
            return true;    // 通知先だけを差し替えた

        m_globalMouseWindow = OpenRawInputWindow(L"TsukinoGlobalMouse", GlobalMouseProc, kRawUsageMouse, &m_globalMouseCallback);
        if(!m_globalMouseWindow) {
            Log::Error("Window: Failed to register raw mouse input. Clicks on other applications are not reported.");
            m_globalMouseCallback = nullptr;
            return false;
        }
        return true;
#else
        const bool supported  = !m_globalMouseCallback;
        m_globalMouseCallback = nullptr;
        return supported;
#endif
    }

    //----------------------------------------------------------------------------
    //! PC のどこかでキーが押されたことの通知を受け取ります。
    //----------------------------------------------------------------------------
    bool Window::SetGlobalKeyPressCallback(GlobalKeyPressCallback callback) {
        m_globalKeyPressCallback = std::move(callback);

#if defined(_WIN32)
        if(!m_globalKeyPressCallback) {
            if(m_globalKeyWindow) {
                CloseRawInputWindow(static_cast<HWND>(m_globalKeyWindow), kRawUsageKeyboard);
                m_globalKeyWindow = nullptr;
            }
            return true;
        }
        if(m_globalKeyWindow)
            return true;    // 通知先だけを差し替えた

        g_globalKeysDown.reset();
        m_globalKeyWindow = OpenRawInputWindow(L"TsukinoGlobalKey", GlobalKeyProc, kRawUsageKeyboard, &m_globalKeyPressCallback);
        if(!m_globalKeyWindow) {
            Log::Error("Window: Failed to register raw keyboard input. Key presses on other applications are not reported.");
            m_globalKeyPressCallback = nullptr;
            return false;
        }
        return true;
#else
        const bool supported     = !m_globalKeyPressCallback;
        m_globalKeyPressCallback = nullptr;
        return supported;
#endif
    }

    //--------------------------------------------------------------
    //! @brief OSカーソルの表示/非表示を切り替える関数
    //--------------------------------------------------------------
    void Window::SetCursorVisible(bool visible) {
        if(m_cursorVisible == visible)
            return;

        m_cursorVisible = visible;
        if(visible) {
            SDL_ShowCursor();
        } else {
            SDL_HideCursor();
        }
    }

    //--------------------------------------------------------------
    //! @brief ウィンドウがフォアグラウンドかを取得する関数
    //--------------------------------------------------------------
    bool Window::IsFocused() const {
        return m_window && (SDL_GetWindowFlags(m_window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    }

    //--------------------------------------------------------------
    //! @brief OSカーソルをクライアント領域の中央へ移動する関数
    //--------------------------------------------------------------
    void Window::CenterCursor() {
        if(!m_window)
            return;

        // SDL_WarpMouseInWindow はウィンドウ座標（拡大率で縮んだ座標）で受け取る
        int windowWidth = 0, windowHeight = 0;
        SDL_GetWindowSize(m_window, &windowWidth, &windowHeight);
        SDL_WarpMouseInWindow(m_window, static_cast<float>(windowWidth) * 0.5f, static_cast<float>(windowHeight) * 0.5f);
    }
}    // namespace Tsukino::Core
