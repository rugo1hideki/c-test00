#include <gtest/gtest.h>

#include "ring_queue.hpp"

namespace {

struct Sample {
    int x = 0;
    int y = 0;

    friend bool operator==(const Sample& a, const Sample& b) {
        return (a.x == b.x) && (a.y == b.y);
    }
};

TEST(RingQueue, StartsEmptyAndRejectsPop) {
    ring::RingQueue<int, 4> q;
    EXPECT_TRUE(q.empty());
    EXPECT_FALSE(q.full());
    EXPECT_EQ(q.size(), 0U);
    EXPECT_EQ(q.capacity(), 4U);
    EXPECT_EQ(q.front(), nullptr);
    EXPECT_FALSE(q.pop().has_value());
}

TEST(RingQueue, PopsInFifoOrder) {
    ring::RingQueue<int, 4> q;
    EXPECT_TRUE(q.push(1));
    EXPECT_TRUE(q.push(2));
    EXPECT_TRUE(q.push(3));
    EXPECT_EQ(q.size(), 3U);

    EXPECT_EQ(q.pop(), 1);
    EXPECT_EQ(q.pop(), 2);
    EXPECT_EQ(q.pop(), 3);
    EXPECT_FALSE(q.pop().has_value());
    EXPECT_TRUE(q.empty());
}

TEST(RingQueue, RejectsPushWhenFull) {
    ring::RingQueue<int, 3> q;
    EXPECT_TRUE(q.push(10));
    EXPECT_TRUE(q.push(20));
    EXPECT_TRUE(q.push(30));
    EXPECT_TRUE(q.full());
    EXPECT_FALSE(q.push(40));  // must not overwrite 10
    EXPECT_EQ(q.size(), 3U);
    EXPECT_EQ(q.pop(), 10);
    EXPECT_TRUE(q.push(40));  // space again after one pop
    EXPECT_EQ(q.pop(), 20);
    EXPECT_EQ(q.pop(), 30);
    EXPECT_EQ(q.pop(), 40);
}

TEST(RingQueue, WrapsAroundManyTimes) {
    ring::RingQueue<int, 3> q;
    int expected = 0;
    for (int round = 0; round < 10; ++round) {
        EXPECT_TRUE(q.push(expected));
        EXPECT_TRUE(q.push(expected + 1));
        EXPECT_EQ(q.pop(), expected);
        EXPECT_EQ(q.pop(), expected + 1);
        expected += 2;
    }
    EXPECT_TRUE(q.empty());
    EXPECT_EQ(q.size(), 0U);
}

TEST(RingQueue, FrontPeeksWithoutRemoving) {
    ring::RingQueue<int, 2> q;
    EXPECT_TRUE(q.push(7));
    EXPECT_TRUE(q.push(8));

    const int* first = q.front();
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(*first, 7);
    EXPECT_EQ(q.size(), 2U);

    EXPECT_EQ(q.pop(), 7);
    first = q.front();
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(*first, 8);
}

TEST(RingQueue, IndexAccessFollowsLogicalOrderAcrossWrap) {
    ring::RingQueue<int, 4> q;
    EXPECT_TRUE(q.push(1));
    EXPECT_TRUE(q.push(2));
    EXPECT_TRUE(q.push(3));
    EXPECT_EQ(q.pop(), 1);
    EXPECT_TRUE(q.push(4));  // storage now: [4, 2, 3, _], head_ = 1
    EXPECT_TRUE(q.push(5));  // full: logical order is 2, 3, 4, 5

    ASSERT_EQ(q.size(), 4U);
    EXPECT_EQ(q[0], 2);
    EXPECT_EQ(q[1], 3);
    EXPECT_EQ(q[2], 4);
    EXPECT_EQ(q[3], 5);
}

TEST(RingQueue, ClearEmptiesTheQueue) {
    ring::RingQueue<int, 4> q;
    EXPECT_TRUE(q.push(1));
    EXPECT_TRUE(q.push(2));
    q.clear();
    EXPECT_TRUE(q.empty());
    EXPECT_EQ(q.size(), 0U);
    EXPECT_EQ(q.front(), nullptr);
    EXPECT_TRUE(q.push(3));  // usable again after clear
    EXPECT_EQ(q.pop(), 3);
}

TEST(RingQueue, WorksWithStructsAndMoves) {
    ring::RingQueue<Sample, 2> q;
    Sample s{1, 2};
    EXPECT_TRUE(q.push(s));  // lvalue overload (copy)
    EXPECT_TRUE(q.push(Sample{3, 4}));  // rvalue overload (move)
    EXPECT_FALSE(q.push(Sample{5, 6}));
    EXPECT_EQ(q.pop(), (Sample{1, 2}));
    EXPECT_EQ(q.pop(), (Sample{3, 4}));
    EXPECT_FALSE(q.pop().has_value());
}

struct MoveOnly {
    int value = 0;

    MoveOnly() = default;  // RingQueue value-initializes its slots
    explicit MoveOnly(int v) : value(v) {}
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&&) = default;
    MoveOnly& operator=(MoveOnly&&) = default;
};

TEST(RingQueue, SupportsMoveOnlyTypes) {
    ring::RingQueue<MoveOnly, 2> q;
    EXPECT_TRUE(q.push(MoveOnly{5}));
    ASSERT_NE(q.front(), nullptr);
    EXPECT_EQ(q.front()->value, 5);

    const auto first = q.pop();
    if (first.has_value()) {
        EXPECT_EQ(first->value, 5);
    } else {
        ADD_FAILURE() << "pop() returned nullopt on a non-empty queue";
    }
    EXPECT_FALSE(q.pop().has_value());
}

// Modern C++ lets the compiler run the same queue code at compile time.
constexpr bool compile_time_check() {
    ring::RingQueue<int, 2> q;
    if (!q.push(10) || !q.push(20) || q.push(30)) {
        return false;
    }
    if ((q.size() != 2U) || !q.full() || (q[0] != 10) || (q[1] != 20)) {
        return false;
    }
    const auto first = q.pop();
    if (!first.has_value() || (*first != 10)) {
        return false;
    }
    return (q.front() != nullptr) && (*q.front() == 20);
}

TEST(RingQueue, WorksAtCompileTime) {
    static_assert(compile_time_check(), "RingQueue must be usable in constexpr");
    SUCCEED();
}

}  // namespace
