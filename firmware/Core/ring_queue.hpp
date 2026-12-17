#ifndef RING_QUEUE_HPP
#define RING_QUEUE_HPP

#include <array>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>

namespace ring {

/**
 * Fixed-capacity FIFO queue that never allocates.
 *
 * Storage lives inside the object (std::array), so the queue can sit in static
 * memory on an MCU and its size is known at compile time. Slots are value
 * initialized, so T must be default-constructible (fine for ints and plain
 * sensor structs; keep it that way on the STM32).
 *
 * All methods are constexpr: the same code can run at runtime or be checked
 * by the compiler. push()/pop() are single-threaded like a normal container;
 * for an ISR-to-task queue add a critical section or use FreeRTOS queues.
 */
template <typename T, std::size_t Capacity>
class RingQueue {
    static_assert(Capacity > 0U, "RingQueue capacity must be at least 1");
    static_assert(std::is_default_constructible_v<T>,
                  "RingQueue needs a default-constructible element type");

public:
    using value_type = T;
    using size_type = std::size_t;

    [[nodiscard]] static constexpr size_type capacity() noexcept { return Capacity; }
    [[nodiscard]] constexpr bool empty() const noexcept { return count_ == 0U; }
    [[nodiscard]] constexpr bool full() const noexcept { return count_ == Capacity; }
    [[nodiscard]] constexpr size_type size() const noexcept { return count_; }

    /**
     * Append an item at the back.
     * @return false if the queue is full (the oldest item stays intact).
     */
    [[nodiscard]] constexpr bool push(const T& value)
        noexcept(std::is_nothrow_copy_assignable_v<T>) {
        if (full()) {
            return false;
        }
        storage_[tail_] = value;
        tail_ = next(tail_);
        ++count_;
        return true;
    }

    /** Move an item in (avoids a copy for larger structs). */
    [[nodiscard]] constexpr bool push(T&& value)
        noexcept(std::is_nothrow_move_assignable_v<T>) {
        if (full()) {
            return false;
        }
        storage_[tail_] = std::move(value);
        tail_ = next(tail_);
        ++count_;
        return true;
    }

    /**
     * Remove the oldest item.
     * @return the item, or std::nullopt if the queue is empty.
     */
    [[nodiscard]] constexpr std::optional<T> pop()
        noexcept(std::is_nothrow_move_constructible_v<T>) {
        if (empty()) {
            return std::nullopt;
        }
        T value = std::move(storage_[head_]);
        head_ = next(head_);
        --count_;
        return value;
    }

    /**
     * Look at the oldest item without removing it.
     * @return pointer to the item, or nullptr if the queue is empty.
     *         Invalidated by pop() (and by the next push() if the queue is empty).
     */
    [[nodiscard]] constexpr const T* front() const noexcept {
        return empty() ? nullptr : &storage_[head_];
    }

    /**
     * Access by logical order: 0 is the oldest item, size() - 1 the newest.
     * Precondition: index < size() (no exceptions on the MCU, so no bounds throw).
     */
    [[nodiscard]] constexpr const T& operator[](size_type index) const noexcept {
        return storage_[(head_ + index) % Capacity];
    }

    constexpr void clear() noexcept {
        head_ = 0U;
        tail_ = 0U;
        count_ = 0U;
    }

private:
    static constexpr size_type next(size_type index) noexcept {
        return (index + 1U == Capacity) ? 0U : (index + 1U);
    }

    std::array<T, Capacity> storage_{};
    size_type head_ = 0U;   // index of the oldest item
    size_type tail_ = 0U;   // index where the next push() goes
    size_type count_ = 0U;  // avoids full/empty ambiguity of head == tail
};

} // namespace ring

#endif /* RING_QUEUE_HPP */
