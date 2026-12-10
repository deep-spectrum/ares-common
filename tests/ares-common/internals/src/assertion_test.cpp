/**
 * @file assertion_test.cpp
 *
 * @brief
 *
 * @date 12/10/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares/assert.h>
#include <gtest/gtest.h>

TEST(assert_tests, assert_true) {
    ASSERT(true);
    ASSERT(true, "This is a message");
    ASSERT(true, "This is a formatted message. The value is %d", 42);
    ASSERT_NO_MSG(true);
}

static void unreachable() {
    ASSERT_UNREACHABLE();
}

TEST(assert_tests, assert_unreachable) {
    EXPECT_EXIT(unreachable(), ::testing::KilledBySignal(SIGABRT), ".*");
}

static void plain() {
    ASSERT(false);
}

static void with_message() {
    ASSERT(false, "This is a message");
}

static void with_formatted_message() {
    ASSERT(false, "This is a formatted message. The value is %d", 42);
}

static void no_message() {
    ASSERT_NO_MSG(false);
}

TEST(assert_tests, assert_false) {
    EXPECT_EXIT(plain(), ::testing::KilledBySignal(SIGABRT), ".*");
    EXPECT_EXIT(with_message(), ::testing::KilledBySignal(SIGABRT), ".*");
    EXPECT_EXIT(with_formatted_message(), ::testing::KilledBySignal(SIGABRT), ".*");
    EXPECT_EXIT(no_message(), ::testing::KilledBySignal(SIGABRT), ".*");
}
