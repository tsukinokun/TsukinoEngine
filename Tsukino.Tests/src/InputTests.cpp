//----------------------------------------------------------------------------
//! @file   InputTests.cpp
//! @brief  ゲームパッドのスロットの単体テスト（SDL の仮想ゲームパッドを使う）
//----------------------------------------------------------------------------
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <SDL3/SDL.h>

using Tsukino::Input::GamepadButton;
using Tsukino::Input::InputSystem;

namespace {
    //! 仮想ゲームパッドを1台つなぎます。
    SDL_JoystickID Attach(const char* name) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type     = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes    = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.name     = name;
        return SDL_AttachVirtualJoystick(&desc);
    }

    //! 接続を確かめ直す間隔より長く進めます。
    void Step(InputSystem& input) {
        SDL_PumpEvents();
        input.PollGamepads(2.0f, true);
    }

    //! その1台のボタン A を押している間、押されていると読めるスロットの組（ビット）を返します。
    int SlotsOf(InputSystem& input, SDL_JoystickID id) {
        SDL_Joystick* joystick = SDL_OpenJoystick(id);
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
        SDL_UpdateJoysticks();
        Step(input);
        int slots = 0;
        for(Tsukino::u32 i = 0; i < Tsukino::Input::kMaxGamepads; ++i) {
            if(input.GetGamepad(i).IsButtonDown(GamepadButton::A))
                slots |= 1 << i;
        }
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, false);
        SDL_UpdateJoysticks();
        Step(input);
        SDL_CloseJoystick(joystick);
        return slots;
    }
}    // namespace

// 1台が抜けても、残りのスロットは変わらず、つなぎ直した1台は空いたスロットへ戻ること
TEST(GamepadsKeepTheirSlots) {
    InputSystem input;
    Step(input);    // ここで SDL のゲームパッド機能が使えるようになる
    if(input.IsAnyGamepadConnected()) {
        std::printf("  skipped: a real gamepad is connected\n");
        return;
    }
    const SDL_JoystickID first = Attach("first"), second = Attach("second");
    CHECK(first != 0 && second != 0);
    Step(input);
    CHECK(SlotsOf(input, first) == 1 && SlotsOf(input, second) == 2);

    SDL_DetachVirtualJoystick(first);
    Step(input);
    Step(input);
    CHECK(!input.GetGamepad(0).IsConnected());
    CHECK(SlotsOf(input, second) == 2);

    const SDL_JoystickID again = Attach("first");
    Step(input);
    CHECK(SlotsOf(input, again) == 1 && SlotsOf(input, second) == 2);
    CHECK(!input.GetGamepad(2).IsConnected());

    SDL_DetachVirtualJoystick(again);
    SDL_DetachVirtualJoystick(second);
}

// 1フレームの間に押して離しても、押した瞬間と離した瞬間が1回ずつ読めること
TEST(ShortTapsAreNotLost) {
    using Tsukino::Input::KeyCode;
    InputSystem input;
    input.SetKeyState(KeyCode::LButton, true);
    input.SetKeyState(KeyCode::LButton, false);
    CHECK(input.IsKeyPressed(KeyCode::LButton));
    CHECK(input.IsKeyReleased(KeyCode::LButton));
    CHECK(input.AnyKeyPressed());
    CHECK(!input.IsKeyDown(KeyCode::LButton));
    input.Update();
    CHECK(!input.IsKeyPressed(KeyCode::LButton));
    CHECK(!input.IsKeyReleased(KeyCode::LButton));

    // 2フレームにまたがる普通のクリックは、今まで通り
    input.SetKeyState(KeyCode::LButton, true);
    CHECK(input.IsKeyPressed(KeyCode::LButton));
    CHECK(!input.IsKeyReleased(KeyCode::LButton));
    input.Update();
    CHECK(!input.IsKeyPressed(KeyCode::LButton));
    CHECK(input.IsKeyDown(KeyCode::LButton));
    input.SetKeyState(KeyCode::LButton, false);
    CHECK(!input.IsKeyPressed(KeyCode::LButton));
    CHECK(input.IsKeyReleased(KeyCode::LButton));
}
