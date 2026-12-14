#pragma once

namespace Core {
class Event;

class StateBase {
  public:
    virtual ~StateBase() = default;

    virtual void onEnter() = 0;
    virtual void onExit() = 0;

    virtual void onEvent(Event& event) = 0;
    virtual void onUpdate(double deltaTime) = 0;
    virtual const char* toString() const = 0;
}; // class StateBase

} // namespace Core