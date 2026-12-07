//
//  InputManager.hpp
//  Moonlight
//
//  Created by Даниил Виноградов on 27.05.2021.
//

#pragma once

#include "Singleton.hpp"
#include "keyboard_view.hpp"
#include <borealis.hpp>
#include <atomic>
#include <chrono>
#if defined(PLATFORM_SWITCH) && !defined(__SWITCH2__)
#include <condition_variable>
#include <mutex>
#include <thread>
#endif
#include <optional>

// Moonlight ready gamepad
struct GamepadState {
    short buttonFlags = 0;
    unsigned char leftTrigger = 0;
    unsigned char rightTrigger = 0;
    short leftStickX = 0;
    short leftStickY = 0;
    short rightStickX = 0;
    short rightStickY = 0;

    bool is_equal(GamepadState other) {
        return buttonFlags == other.buttonFlags &&
               leftTrigger == other.leftTrigger &&
               rightTrigger == other.rightTrigger &&
               leftStickX == other.leftStickX &&
               leftStickY == other.leftStickY &&
               rightStickX == other.rightStickX &&
               rightStickY == other.rightStickY;
    }
};

struct MouseStateS {
    float scroll_y = 0;
    bool l_pressed = 0;
    bool m_pressed = 0;
    bool r_pressed = 0;
};

struct RumbleValues {
    unsigned short lowFreqMotor;
    unsigned short highFreqMotor;
    uint16_t leftTriggerMotor;
    uint16_t rightTriggerMotor;
};

class MoonlightInputManager : public Singleton<MoonlightInputManager> {
  public:
    MoonlightInputManager();
#if defined(PLATFORM_SWITCH) && !defined(__SWITCH2__)
    ~MoonlightInputManager();
    void startControllerPollThread();
    void stopControllerPollThread();
    void setControllerSendAllowed(bool allowed) {
        if (m_controller_send_allowed == allowed) {
            return;
        }
        std::lock_guard<std::mutex> lock(m_controller_mutex);
        m_controller_send_allowed = allowed;
    }
#endif
    void dropInput();
    void resetControllerState() { resetControllers = true; }
    void handleInput(bool ignoreTouch = false);
    void sendMouseScroll(brls::Point scroll);
    void handleRumble(unsigned short controller, unsigned short lowFreqMotor, unsigned short highFreqMotor);
    void handleRumbleTriggers(unsigned short controller, unsigned short lowFreqMotor, unsigned short highFreqMotor);
    void updateTouchScreenPanDelta(brls::PanGestureStatus panStatus);
    void reloadButtonMappingLayout();
    void setInputEnabled(bool enabled) {
#if defined(PLATFORM_SWITCH) && !defined(__SWITCH2__)
        std::lock_guard<std::mutex> lock(m_controller_mutex);
#endif
        inputEnabled = enabled;
    }
    static void leftMouseClick();
    static void rightMouseClick();

  private:
    enum class DesktopScrollAxis {
        None,
        Horizontal,
        Vertical,
    };

    RumbleValues rumbleCache[GAMEPADS_MAX];
    GamepadState lastGamepadStates[GAMEPADS_MAX];
    brls::ControllerButton mappingButtons[brls::_BUTTON_MAX];
    std::optional<brls::PanGestureStatus> panStatus;
    std::map<uint32_t, bool> activeTouchIDs;
    brls::Point desktopMouseRemainder = {0, 0};
    brls::Point desktopScrollRemainder = {0, 0};
    brls::Point scrollLogInput = {0, 0};
    int64_t scrollLogSentX = 0;
    int64_t scrollLogSentY = 0;
    unsigned scrollLogEvents = 0;
    float loggedScrollSensitivity = -1;
    std::chrono::steady_clock::time_point lastScrollLog = {};
    float pendingHorizontalScroll = 0;
    unsigned pendingHorizontalScrollEvents = 0;
    DesktopScrollAxis desktopScrollAxis = DesktopScrollAxis::None;
    std::chrono::steady_clock::time_point lastDesktopScrollEvent;
    std::atomic<bool> inputDropped{false};
    std::atomic<bool> inputEnabled{true};
    std::atomic<bool> resetControllers{true};
    int announcedControllerCount = -1;
#if defined(PLATFORM_SWITCH) && !defined(__SWITCH2__)
    std::mutex m_controller_mutex;
    std::mutex m_poll_lifecycle_mutex;
    std::mutex m_poll_thread_mutex;
    std::condition_variable m_poll_thread_cv;
    std::thread m_poll_thread;
    std::atomic<bool> m_poll_thread_running{false};
    std::atomic<bool> m_controller_send_allowed{true};
    std::atomic<bool> m_special_key{false};

    void controllerPollThreadLoop();
#endif

    brls::ControllerState mapController(brls::ControllerState controller);
    static short glfwKeyToVKKey(brls::BrlsKeyboardScancode key);
    void sendRelativeMouseMove(brls::Point offset);
    void handleDesktopMouseScroll(brls::Point scroll);

    GamepadState getControllerState(int controllerNum, bool specialKey);
    void handleControllers(bool specialKey);

    static short controllersToMap();
};
