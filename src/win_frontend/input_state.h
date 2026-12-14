#pragma once

#include "virtual_key_codes.h"

#include <array>

namespace Core {

class InputState {
  public:
    static constexpr size_t VIRTUAL_KEY_NUM = 0xFF;

    InputState() {
        reset();
    }

    ~InputState() = default;

    InputState(InputState& other) = delete;
    InputState(InputState&& other) = delete;
    InputState& operator=(InputState& other) = delete;
    InputState& operator=(InputState&& other) = delete;

    [[nodiscard]] bool isPressed(VirtualKey keyCode) const {
        return m_inputState[static_cast<uint8_t>(keyCode)];
    }

    /**
     * @todo should only be visible by application
     */
    void setState(uint8_t keyCode, bool state) {
        m_inputState[keyCode] = state;
    }

    /**
     * @todo should only be visible by application
     */
    void reset() {
        for (auto& virtualKey : m_inputState)
            virtualKey = false;
    }

  private:
    std::array<bool, VIRTUAL_KEY_NUM> m_inputState;
};

} // namespace Core