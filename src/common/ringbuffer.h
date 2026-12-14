#pragma once

#include <iostream>
#include <vector>

namespace Common {

template <typename T> class Ringbuffer {
  public:
    Ringbuffer(size_t capacity = 10)
        : m_buffer(), m_head(0), m_tail(0), m_capacity(capacity), m_full(false) {
        m_buffer.resize(m_capacity);
    }

    void push_back(T data) {
        m_buffer[m_tail] = std::move(data);
        m_tail = (m_tail + 1) % m_capacity;

        // overwrite the oldest entry if buffer was full already
        if (m_full)
            m_head = (m_head + 1) % m_capacity;

        m_full = m_tail == m_head;
    }

    bool pop_front(T& result) {
        if (empty())
            return false;

        result = std::move(m_buffer[m_head]);
        m_head = (m_head + 1) % m_capacity;
        m_full = false;

        return true;
    }

    bool empty() const {
        return (!m_full) && (m_head == m_tail);
    }

    size_t size() const {
        if (m_full)
            return m_capacity;

        // tail is behind head
        else if (m_tail >= m_head)
            return m_tail - m_head;
        // tail is in front of head
        else
            return m_capacity + m_tail - m_head;
    }

    // Logical oldest-to-newest access for clipped views.
    T& operator[](size_t index) {
        return m_buffer[(m_head + index) % m_capacity];
    }
    const T& operator[](size_t index) const {
        return m_buffer[(m_head + index) % m_capacity];
    }

    void print() const {
        for (auto i = 0; i < m_capacity; i++)
            std::cout << m_buffer[i] << "\t";

        std::cout << std::endl;

        for (auto i = 0; i < m_capacity; i++) {
            if (i == m_head) {
                std::cout << "H";
                if (i == m_tail)
                    std::cout << "/T";
            } else if (i == m_tail)
                std::cout << "T";

            std::cout << "\t";
        }
        std::cout << "Size is " << size() << std::endl;
        std::cout << "\n---------------------------------------------------------------------------"
                     "--------------------"
                  << std::endl;
        std::cout << std::endl;
    }

    class iterator {
      public:
        iterator(Ringbuffer& ringbuffer, size_t index, bool isEnd = false)
            : ringbuffer(ringbuffer), index(index), doEnd(isEnd) {}

        // pre-increcment
        iterator& operator++() {
            index = (index + 1) % ringbuffer.m_capacity;
            // End of iteration
            if (index == ringbuffer.m_tail) {
                doEnd = true;
            }
            return *this;
        }

        // post-increment
        iterator& operator++(int) { // post-increment, return unmodified copy by value
            iterator copy(*this);
            ++(*this); // or operator++();
            return copy;
        }

        bool operator!=(const iterator& other) const {
            return !(doEnd && other.doEnd) || (index != other.index);
        }

        T& operator*() {
            return ringbuffer.m_buffer[index];
        }

      private:
        Ringbuffer& ringbuffer;
        size_t index;
        bool doEnd;
    };

    class reverse_iterator {
      public:
        reverse_iterator(Ringbuffer& ringbuffer, size_t index, bool isEnd = false)
            : ringbuffer(ringbuffer), index(index), doEnd(isEnd) {}

        // pre-increment
        reverse_iterator& operator++() {
            if (index == 0) {
                index = ringbuffer.m_capacity - 1;
            } else {
                index = (index - 1) % ringbuffer.m_capacity;
            }
            if (index == ringbuffer.m_head) {
                doEnd = true;
            }
            return *this;
        }

        // post-increment
        reverse_iterator& operator++(int) { // post-increment, return unmodified copy by value
            reverse_iterator copy(*this);
            ++(*this); // or operator++();
            return copy;
        }

        bool operator!=(const reverse_iterator& other) const {
            return !(doEnd && other.doEnd) || (index != other.index);
        }

        T& operator*() {
            return ringbuffer.m_buffer[index];
        }

      private:
        Ringbuffer& ringbuffer;
        size_t index;
        bool doEnd;
    };

    auto begin() {
        return iterator(*this, m_head, empty());
    }

    auto end() {
        return iterator(*this, m_tail, true);
    }

    auto rbegin() {
        size_t startIndex = m_tail == 0 ? m_capacity - 1 : m_tail - 1;
        return reverse_iterator(*this, startIndex, empty());
    }

    auto rend() {
        size_t endIndex = m_head == 0 ? m_capacity - 1 : m_head - 1;
        return reverse_iterator(*this, endIndex, true);
    }

  private:
    std::vector<T> m_buffer;
    size_t m_head;
    size_t m_tail;
    size_t m_capacity;
    bool m_full;
};
} // namespace Common