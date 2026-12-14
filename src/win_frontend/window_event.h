#pragma once

#include <sstream>

#include "event.h"

namespace Core {

class WindowCloseEvent : public Event {
  public:
    WindowCloseEvent() = default;

    constexpr static EventType getStaticType() {
        return EventType::WindowClose;
    }

    virtual const char* getName() const override {
        return "WindowCloseEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryWindow;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName();
        return ss.str();
    }
}; // class WindowCloseEvent

class WindowSizeEvent : public Event {
  public:
    WindowSizeEvent(unsigned int clientRectWidth, unsigned int clientRectHeight, bool isMinimized)
        : m_clientRectWidth(clientRectWidth), m_clientRectHeight(clientRectHeight),
          m_isMinimized(isMinimized) {}

    unsigned int getWidth() const {
        return m_clientRectWidth;
    }
    unsigned int getHeight() const {
        return m_clientRectHeight;
    }
    bool isMinimized() const {
        return m_isMinimized;
    }

    constexpr static EventType getStaticType() {
        return EventType::WindowSize;
    }

    virtual const char* getName() const override {
        return "WindowSizeEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryWindow;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": "
           << "(" << m_clientRectWidth << ", " << m_clientRectHeight << ") "
           << (m_isMinimized ? "(minimized)" : "");
        return ss.str();
    }

  private:
    unsigned int m_clientRectWidth;
    unsigned int m_clientRectHeight;
    bool m_isMinimized;
}; // class WindowSizeEvent

class WindowSetFocusEvent : public Event {
  public:
    WindowSetFocusEvent() = default;

    constexpr static EventType getStaticType() {
        return EventType::WindowSetFocus;
    }

    virtual const char* getName() const override {
        return "WindowSetFocusEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryWindow;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName();
        return ss.str();
    }
}; // class WindowSetFocusEvent

class WindowKillFocusEvent : public Event {
  public:
    WindowKillFocusEvent() = default;

    constexpr static EventType getStaticType() {
        return EventType::WindowKillFocus;
    }

    virtual const char* getName() const override {
        return "WindowKillFocusEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryWindow;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName();
        return ss.str();
    }
}; // class WindowKillFocusEvent

} // namespace Core
