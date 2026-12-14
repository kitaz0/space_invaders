#pragma once

// class DeviceBase;
#include <type_traits>

class DeviceObjectBase {
  public:
    virtual ~DeviceObjectBase() = default;

    // virtual DeviceBase getDevice() const = 0;

    template <typename T> T* as() {
        static_assert(std::is_base_of_v<DeviceObjectBase, T>);
        return static_cast<T*>(this);
    }
};