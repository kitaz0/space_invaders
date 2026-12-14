#pragma once

#include "event.h"

#include <sstream>

namespace Core {

class MouseButtonDownEvent : public Event {
  public:
    MouseButtonDownEvent(uint8_t keyCode, int posX, int posY)
        : m_keyCode(keyCode), m_posX(posX), m_posY(posY) {}

    uint8_t getKeyCode() const {
        return m_keyCode;
    }
    int getPosX() const {
        return m_posX;
    }
    int getPosY() const {
        return m_posY;
    }

    constexpr static EventType getStaticType() {
        return EventType::MouseButtonDown;
    }

    virtual const char* getName() const override {
        return "MouseButtonDownEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryMouse;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": " << m_keyCode << ", (" << m_posX << ", " << m_posY << ")";
        return ss.str();
    }

  private:
    uint8_t m_keyCode;
    int m_posX;
    int m_posY;
}; // class MouseButtonDownEvent

class MouseButtonUpEvent : public Event {
  public:
    MouseButtonUpEvent(uint8_t keyCode, int posX, int posY)
        : m_keyCode(keyCode), m_posX(posX), m_posY(posY) {}

    uint8_t getKeyCode() const {
        return m_keyCode;
    }
    int getPosX() const {
        return m_posX;
    }
    int getPosY() const {
        return m_posY;
    }

    constexpr static EventType getStaticType() {
        return EventType::MouseButtonUp;
    }

    virtual const char* getName() const override {
        return "MouseButtonUpEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryMouse;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": " << m_keyCode << ", (" << m_posX << ", " << m_posY << ")";
        return ss.str();
    }

  private:
    uint8_t m_keyCode;
    int m_posX;
    int m_posY;
}; // class MouseButtonUpEvent

class MouseMoveEvent : public Event {
  public:
    MouseMoveEvent(int posX, int posY) : m_posX(posX), m_posY(posY) {}

    int getPosX() const {
        return m_posX;
    }
    int getPosY() const {
        return m_posY;
    }

    constexpr static EventType getStaticType() {
        return EventType::MouseMove;
    }

    virtual const char* getName() const override {
        return "MouseMoveEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryMouse;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": (" << m_posX << ", " << m_posY << ")";
        return ss.str();
    }

  private:
    int m_posX;
    int m_posY;
}; // class MouseMoveEvent

class MouseWheelEvent : public Event {
  public:
    MouseWheelEvent(float offsetX, float offsetY, int posX, int posY)
        : m_offsetX(offsetX), m_offsetY(offsetY), m_posX(posX), m_posY(posY) {}

    float getOffsetX() const {
        return m_offsetX;
    }
    float getOffsetY() const {
        return m_offsetY;
    }
    int getPosX() const {
        return m_posX;
    }
    int getPosY() const {
        return m_posY;
    }

    constexpr static EventType getStaticType() {
        return EventType::MouseWheel;
    }

    virtual const char* getName() const override {
        return "MouseWheelEvent";
    }
    virtual int getEventCategoryFlags() const override {
        return EventCategoryInput | EventCategoryMouse;
    }
    virtual EventType getEventType() const override {
        return getStaticType();
    }
    virtual std::string toString() const override {
        std::stringstream ss;
        ss << getName() << ": scroll_offset: (" << m_offsetX << ", " << m_offsetY << "), pos: ("
           << m_posX << ", " << m_posY << ")";
        return ss.str();
    }

  private:
    float m_offsetX;
    float m_offsetY;
    int m_posX;
    int m_posY;
}; // class MouseWheelEvent

} // namespace Core