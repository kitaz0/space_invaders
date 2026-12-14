#pragma once

#include <string>

#define BIT(x) 1 << x

namespace Core {

enum class EventType {
    None,

    WindowClose,
    WindowSize,
    WindowSetFocus,
    WindowKillFocus,

    AppTick,

    KeyDown,
    KeyUp,
    KeyTextInput,

    MouseButtonDown,
    MouseButtonUp,
    MouseMove,
    MouseWheel
}; // enum class EventType

enum EventCategory {
    EventCategoryNull = 0,
    EventCategoryWindow = BIT(1),
    EventCategoryInput = BIT(2),
    EventCategoryKeyboard = BIT(3),
    EventCategoryMouse = BIT(4),
}; // enum EventCategory

/**
 * Note: A class implementing the event interface also has to satisfy some 'requirements':
 * as of now, it has to have the method
 *	constexpr static EventType getStaticType()
 * See https://en.cppreference.com/w/cpp/named_req for example usage
 * @todo C++20: Have a look at concepts!
 */
class Event {
  public:
    bool isHandled = false;
    virtual const char* getName() const = 0;
    virtual int getEventCategoryFlags() const = 0;
    virtual EventType getEventType() const = 0;
    virtual std::string toString() const = 0;

    bool isInCategory(EventCategory category) {
        return getEventCategoryFlags() & category;
    }

    // category/ priority: input, window, domain specific: dmg, heal, ...
    // time stamp: this frame, next frame, periodic: TTL, periodic, valid ...
    // broadcast, multicast, single cast ...

}; // class Event

class EventDispatcher {
  public:
    EventDispatcher(Event& event) : m_event(event) {}

    /*
     * T		type of event
     * F		callback
     */
    template <typename T, typename F> bool dispatch(const F& fn) {
        if (m_event.getEventType() == T::getStaticType()) {
            m_event.isHandled |= fn(static_cast<T&>(m_event));
            return true;
        }

        return false;
    }

  private:
    Event& m_event;
}; // class EventDispatcher

} // namespace Core