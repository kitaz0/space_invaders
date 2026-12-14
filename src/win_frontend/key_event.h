#pragma once

#include "common/string_util.h"
#include "event.h"

#include <iostream>
#include <sstream>
#include <string>

namespace Core {

class KeyDownEvent : public Event {
  public:
    KeyDownEvent(uint8_t keyCode, uint16_t repeatCount)
        : m_keyCode(keyCode), m_repeatCount(repeatCount) {}

    uint8_t getKeyCode() const {
        return m_keyCode;
    }

    constexpr static EventType getStaticType() {
        return EventType::KeyDown;
    }

    virtual const char* getName() const override {
        return "KeyDownEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryKeyboard;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": " << m_keyCode << ", repeat: " << m_repeatCount;
        return ss.str();
    }

  private:
    uint8_t m_keyCode;
    uint16_t m_repeatCount;
}; // class KeyDownEvent

class KeyUpEvent : public Event {
  public:
    KeyUpEvent(uint8_t keyCode) : m_keyCode(keyCode) {}

    uint8_t getKeyCode() const {
        return m_keyCode;
    }

    constexpr static EventType getStaticType() {
        return EventType::KeyUp;
    }

    virtual const char* getName() const override {
        return "KeyUpEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryKeyboard;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": " << m_keyCode;
        return ss.str();
    }

  private:
    uint8_t m_keyCode;
}; // class KeyUpEvent

class TextInputEvent : public Event {
  public:
    TextInputEvent(wchar_t characterCode, uint16_t repeatCount)
        : m_characterCode(characterCode), m_repeatCount(repeatCount) {}

    uint16_t getCharacterKeyCode() const {
        return m_characterCode;
    }

    constexpr static EventType getStaticType() {
        return EventType::KeyTextInput;
    }

    virtual const char* getName() const override {
        return "TextInputEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryKeyboard;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        std::wstring wstr(1, m_characterCode);
        ss << getName() << ": " << Common::wstringToString(wstr) << ", repeat: " << m_repeatCount;
        return ss.str();
    }

  private:
    wchar_t m_characterCode;
    uint16_t m_repeatCount;
}; // class TextInputEvent

} // namespace Core