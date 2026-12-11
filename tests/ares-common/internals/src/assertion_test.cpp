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

/*
 * Do not move these functions. If these functions are moved, it will break the
 * matcher for the assert_fail tests...
 */
static void plain(int test_val) {
    ASSERT(test_val == 0);
    exit(0);
}

static void with_message(int test_val) {
    ASSERT(test_val == 0, "This is the assertion error message");
    exit(0);
}

static void with_formatted_message(int test_val) {
    ASSERT(test_val == 0,
           "This is a formatted assertion message. The expected value is 0, "
           "but got %d instead.",
           test_val);
    exit(0);
}

static void no_message(int test_val) {
    ASSERT_NO_MSG(test_val == 0);
    exit(0);
}

static void unreachable() { ASSERT_UNREACHABLE(); }

/*
 * End of position sensitive code.
 */

/*
 * Tests to make sure true assertions do not abort nor print anything.
 */
TEST(assert_tests, assert_true) {
    EXPECT_EXIT(plain(0), ::testing::ExitedWithCode(0), "^$");
    EXPECT_EXIT(with_message(0), ::testing::ExitedWithCode(0), "^$");
    EXPECT_EXIT(with_formatted_message(0), ::testing::ExitedWithCode(0), "^$");
    EXPECT_EXIT(no_message(0), ::testing::ExitedWithCode(0), "^$");
}

/*
 * Tests to make sure false assertions cause programs to abort and print an
 * error message.
 */
TEST(assert_tests, assert_false) {
    EXPECT_EXIT(plain(42), ::testing::KilledBySignal(SIGABRT),
                "^([^\n]*(\\(|\\+0x|\\[0x)[^\n]*\n)+"
                "\n"
                "ASSERTION FAIL \\[test_val == 0\\] @ "
                ".*assertion_test\\.cpp:19 \\(plain\\)");
    EXPECT_EXIT(with_message(42), ::testing::KilledBySignal(SIGABRT),
                "^([^\n]*(\\(|\\+0x|\\[0x)[^\n]*\n)+"
                "\n"
                "This is the assertion error message\n"
                "ASSERTION FAIL \\[test_val == 0\\] @ "
                ".*assertion_test\\.cpp:24 \\(with_message\\)");
    EXPECT_EXIT(with_formatted_message(42), ::testing::KilledBySignal(SIGABRT),
                "^([^\n]*(\\(|\\+0x|\\[0x)[^\n]*\n)+"
                "\n"
                "This is a formatted assertion message. The expected value is "
                "0, but got 42 instead.\n"
                "ASSERTION FAIL \\[test_val == 0\\] @ "
                ".*assertion_test\\.cpp:29 \\(with_formatted_message\\)");
    EXPECT_EXIT(no_message(42), ::testing::KilledBySignal(SIGABRT),
                "^([^\n]*(\\(|\\+0x|\\[0x)[^\n]*\n)+"
                "\n"
                "ASSERTION FAIL \\[test_val == 0\\] @ "
                ".*assertion_test\\.cpp:37 \\(no_message\\)");
    EXPECT_EXIT(unreachable(), ::testing::KilledBySignal(SIGABRT),
                "^([^\n]*(\\(|\\+0x|\\[0x)[^\n]*\n)+"
                "\n"
                "Reached an unreachable line of code\n"
                "ASSERTION FAIL \\[false\\] @ "
                ".*assertion_test\\.cpp:41 \\(unreachable\\)");
}
