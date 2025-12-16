#include <gtest/gtest.h>
#include <memory_resource>
#include <vector>
#include <string>
#include "../include/QaS.h"

TEST(CustomMemoryResource, AllocateAndDeallocate)
{
    CustomMemoryResource cmr;

    void* p1 = cmr.allocate(32);
    ASSERT_NE(p1, nullptr);

    void* p2 = cmr.allocate(16);
    ASSERT_NE(p2, nullptr);

    cmr.deallocate(p1, 32);
    cmr.deallocate(p2, 16);
}

TEST(CustomMemoryResource, ReuseFreedBlock)
{
    CustomMemoryResource cmr;

    void* p1 = cmr.allocate(64);
    size_t offset1 = reinterpret_cast<char*>(p1) - reinterpret_cast<char*>(&cmr);

    cmr.deallocate(p1, 64);

    void* p2 = cmr.allocate(64);
    size_t offset2 = reinterpret_cast<char*>(p2) - reinterpret_cast<char*>(&cmr);

    ASSERT_EQ(offset1, offset2);
}

// ----------------------
//     Queue<int>
// ----------------------

TEST(QueueInt, PushPopBasic)
{
    CustomMemoryResource cmr;
    std::pmr::polymorphic_allocator<int> alloc(&cmr);

    Queue<int, decltype(alloc)> q(alloc);

    EXPECT_TRUE(q.empty());

    q.push(10);
    q.push(20);

    EXPECT_EQ(q.size(), 2);
    EXPECT_EQ(q.front(), 10);

    q.pop();
    EXPECT_EQ(q.front(), 20);
    EXPECT_EQ(q.size(), 1);

    q.pop();
    EXPECT_TRUE(q.empty());
}

TEST(QueueInt, IteratorWorks)
{
    CustomMemoryResource cmr;
    std::pmr::polymorphic_allocator<int> alloc(&cmr);

    Queue<int, decltype(alloc)> q(alloc);

    q.push(1);
    q.push(2);
    q.push(3);

    std::vector<int> v;
    for (int x : q) v.push_back(x);

    ASSERT_EQ(v.size(), 3);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 2);
    EXPECT_EQ(v[2], 3);
}

TEST(QueueInt, FrontThrowsOnEmpty)
{
    CustomMemoryResource cmr;
    std::pmr::polymorphic_allocator<int> alloc(&cmr);

    Queue<int, decltype(alloc)> q(alloc);

    EXPECT_THROW(q.front(), std::out_of_range);
}

// ----------------------
//  Queue<random_struct>
// ----------------------

TEST(QueueStruct, PushPopComplex)
{
    CustomMemoryResource cmr;
    std::pmr::polymorphic_allocator<random_struct> alloc(&cmr);

    Queue<random_struct, decltype(alloc)> q(alloc);

    q.push(random_struct(1, 3.14, "aaa"));
    q.push(random_struct(2, 2.71, "bbb"));

    EXPECT_EQ(q.front().a, 1);
    EXPECT_EQ(q.front().b, 3.14);
    EXPECT_STREQ(q.front().c, "aaa");

    q.pop();
    EXPECT_EQ(q.front().a, 2);
    EXPECT_STREQ(q.front().c, "bbb");
}

TEST(QueueStruct, IteratorComplex)
{
    CustomMemoryResource cmr;
    std::pmr::polymorphic_allocator<random_struct> alloc(&cmr);

    Queue<random_struct, decltype(alloc)> q(alloc);

    q.push(random_struct(5, 1.1, "x"));
    q.push(random_struct(6, 2.2, "y"));
    q.push(random_struct(7, 3.3, "z"));

    std::vector<int> collected_a;
    for (auto& r : q)
        collected_a.push_back(r.a);

    ASSERT_EQ(collected_a.size(), 3);
    EXPECT_EQ(collected_a[0], 5);
    EXPECT_EQ(collected_a[1], 6);
    EXPECT_EQ(collected_a[2], 7);
}