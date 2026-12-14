#pragma once

#include <memory>
#include <vector>

namespace Core {
class Event;

template <typename T> class StateStack {
  public:
    StateStack() {}
    ~StateStack() {
        for (auto& state : m_stack)
            state->onExit();
    }

    enum class Operation { Push, Pop };

    struct PendingOperation {
        Operation op;
        std::unique_ptr<T> state;
    };

    void push(std::unique_ptr<T> state) {
        // state->onEnter();
        // m_stack.push_back(std::move(state));
        m_pendingOperations.emplace_back(Operation::Push, std::move(state));
    }

    void pop() {

        // if (m_stack.empty())
        //     return nullptr;

        // auto result = std::move(m_stack.back());
        // result->onExit();
        // m_stack.pop_back();

        // return result;

        m_pendingOperations.emplace_back(Operation::Pop, nullptr);
    }

    void processPendingModifications() {
        // remove
        for (auto& pendingOperation : m_pendingOperations) {
            switch (pendingOperation.op) {
            case Operation::Push: {

                pendingOperation.state->onEnter();
                m_stack.push_back(std::move(pendingOperation.state));
                break;
            }
            case Operation::Pop: {

                if (m_stack.empty())
                    break;

                auto& state = m_stack.back();
                state->onExit();
                m_stack.pop_back();
                break;
            }
            default:
                break;
            }
        }

        m_pendingOperations.clear();
    }

    auto begin() {
        return m_stack.begin();
    }

    auto end() {
        return m_stack.end();
    }

    auto rbegin() {
        return m_stack.rbegin();
    }

    auto rend() {
        return m_stack.rend();
    }

    auto begin() const {
        return m_stack.begin();
    }

    auto end() const {
        return m_stack.end();
    }

    auto rbegin() const {
        return m_stack.rbegin();
    }

    auto rend() const {
        return m_stack.rend();
    }

  private:
    std::vector<std::unique_ptr<T>> m_stack{};
    std::vector<PendingOperation> m_pendingOperations{};
}; // class StateStack

} // namespace Core