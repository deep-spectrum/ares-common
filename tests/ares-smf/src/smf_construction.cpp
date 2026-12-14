/**
 * @file smf_construction.cpp
 *
 * @brief
 *
 * @date 12/14/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares/smf/smf.hpp>
#include <ares/util.h>
#include <ares/util.hpp>
#include <gtest/gtest.h>

constexpr size_t TEST_MAX_ACTION_RECORDS = 64;
constexpr size_t TEST_MAX_TRANSITION_RECORDS = 16;
constexpr size_t TEST_MAX_ERROR_RECORDS = 4;

namespace {
enum test_state : size_t {
    PARENT_AB = 0,
    STATE_A = 1,
    STATE_B = 2,
    STATE_C = 3,
};

using state_t = ares::smf::state<test_state, int32_t, 4, true>;
using state_machine_t = ares::smf::state_machine<test_state, int32_t, 4, true>;
using debug_hooks_t =
    ares::smf::instrumentation_hooks<test_state, int32_t, 4, true>;
using state_array_t = std::array<const state_t, 4>;

struct action_record {
    const state_t *state = nullptr;
    ares::smf::action_type action = ares::smf::ACTION_ENTRY;
};

struct transition_record {
    const state_t *source = nullptr;
    const state_t *dest = nullptr;
    int action_count = 0;
};

struct test_object {
    state_machine_t ctx;

    struct {
        action_record action_records[TEST_MAX_ACTION_RECORDS];

        transition_record transition_records[TEST_MAX_TRANSITION_RECORDS];

        ares::smf::error_code error_record[TEST_MAX_ERROR_RECORDS] = {
            ares::smf::ERR_NONE};

        int action_log_count = 0;
        int transition_log_count = 0;
        int error_log_count = 0;
    } instrumentation;
};
} // namespace

static void parent_ab_entry(state_machine_t &ctx);
static ares::smf::state_result parent_ab_run(state_machine_t &ctx);
static void parent_ab_exit(state_machine_t &ctx);

static void state_a_entry(state_machine_t &ctx);
static ares::smf::state_result state_a_run(state_machine_t &ctx);
static void state_a_exit(state_machine_t &ctx);

static void state_b_entry(state_machine_t &ctx);
static ares::smf::state_result state_b_run(state_machine_t &ctx);
static void state_b_exit(state_machine_t &ctx);

static void state_c_entry(state_machine_t &ctx);
static ares::smf::state_result state_c_run(state_machine_t &ctx);
static void state_c_exit(state_machine_t &ctx);

static const state_array_t test_states = {
    state_t{
        .id = PARENT_AB,
        .entry = parent_ab_entry,
        .run = parent_ab_run,
        .exit = parent_ab_exit,
        .parent = nullptr,
    },
    state_t{
        .id = STATE_A,
        .entry = state_a_entry,
        .run = state_a_run,
        .exit = state_a_exit,
        .parent = ares::smf::state_ptr(test_states, PARENT_AB),
    },
    state_t{
        .id = STATE_B,
        .entry = state_b_entry,
        .run = state_b_run,
        .exit = state_b_exit,
        .parent = ares::smf::state_ptr(test_states, PARENT_AB),
    },
    state_t{
        .id = STATE_C,
        .entry = state_c_entry,
        .run = state_c_run,
        .exit = state_c_exit,
        .parent = nullptr,
    }};

void parent_ab_entry(state_machine_t &ctx) { ARG_UNUSED(ctx); }

ares::smf::state_result parent_ab_run(state_machine_t &ctx) {
    test_object *o = ares::container_of(&ctx, &test_object::ctx);
    o->ctx.set_state(STATE_B);
    return ares::smf::EVENT_PROPAGATE;
}

void parent_ab_exit(state_machine_t &ctx) { ARG_UNUSED(ctx); }

void state_a_entry(state_machine_t &ctx) { ARG_UNUSED(ctx); }

ares::smf::state_result state_a_run(state_machine_t &ctx) {
    ARG_UNUSED(ctx);
    return ares::smf::EVENT_PROPAGATE;
}

void state_a_exit(state_machine_t &ctx) { ARG_UNUSED(ctx); }

void state_b_entry(state_machine_t &ctx) { ARG_UNUSED(ctx); }

ares::smf::state_result state_b_run(state_machine_t &ctx) {
    test_object *o = ares::container_of(&ctx, &test_object::ctx);
    o->ctx.set_state(STATE_C);
    return ares::smf::EVENT_PROPAGATE;
}

void state_b_exit(state_machine_t &ctx) { ARG_UNUSED(ctx); }

void state_c_entry(state_machine_t &ctx) { ARG_UNUSED(ctx); }

ares::smf::state_result state_c_run(state_machine_t &ctx) {
    ARG_UNUSED(ctx);
    return ares::smf::EVENT_HANDLED;
}

void state_c_exit(state_machine_t &ctx) { ARG_UNUSED(ctx); }

static void on_action(const state_machine_t &ctx, const state_t &state,
                      ares::smf::action_type type) {
    test_object *obj = ares::container_of(const_cast<state_machine_t *>(&ctx),
                                          &test_object::ctx);

    if (obj->instrumentation.action_log_count < TEST_MAX_ACTION_RECORDS) {
        obj->instrumentation
            .action_records[obj->instrumentation.action_log_count]
            .state = &state;
        obj->instrumentation
            .action_records[obj->instrumentation.action_log_count]
            .action = type;
        obj->instrumentation.action_log_count++;
    }
}

static void on_transition(const state_machine_t &ctx, const state_t *src,
                          const state_t *dest) {
    test_object *obj = ares::container_of(const_cast<state_machine_t *>(&ctx),
                                          &test_object::ctx);

    if (obj->instrumentation.transition_log_count <
        TEST_MAX_TRANSITION_RECORDS) {
        obj->instrumentation
            .transition_records[obj->instrumentation.transition_log_count]
            .source = src;
        obj->instrumentation
            .transition_records[obj->instrumentation.transition_log_count]
            .dest = dest;
        obj->instrumentation
            .transition_records[obj->instrumentation.transition_log_count]
            .action_count = obj->instrumentation.action_log_count;
        obj->instrumentation.transition_log_count++;
    }
}

static void on_error(const state_machine_t &ctx, ares::smf::error_code code) {
    test_object *obj = ares::container_of(const_cast<state_machine_t *>(&ctx),
                                          &test_object::ctx);

    if (obj->instrumentation.error_log_count < TEST_MAX_ERROR_RECORDS) {
        obj->instrumentation
            .error_record[obj->instrumentation.error_log_count] = code;
        obj->instrumentation.error_log_count++;
    }
}

static void construct_smf_copy() {
    test_object obj0{
        .ctx = ares::smf::state_machine(
            test_states, debug_hooks_t{.on_transition = on_transition,
                                       .on_action = on_action,
                                       .on_error = on_error}),
    };

    test_object obj1{
        .ctx = ares::smf::state_machine(obj0.ctx),
    };

    exit(0);
}

static void construct_smf_move() {

    test_object obj0{
        .ctx = ares::smf::state_machine(
            test_states, debug_hooks_t{.on_transition = on_transition,
                                       .on_action = on_action,
                                       .on_error = on_error}),
    };

    obj0.ctx.set_initial(STATE_A);

    test_object obj1{
        .ctx = ares::smf::state_machine(std::move(obj0.ctx)),
    };

    exit(0);
}

/*
 * Test that the non-explicit constructors work and do not cause crashes.
 */
TEST(smf_tests, test_smf_construction) {
    EXPECT_EXIT(construct_smf_copy(), ::testing::ExitedWithCode(0), "");
    EXPECT_EXIT(construct_smf_move(), ::testing::ExitedWithCode(0), "");
}

template <size_t action_count, size_t transition_count, size_t error_count>
static void check_object_records(
    const test_object &obj,
    const std::array<action_record, action_count> &actions,
    const std::array<transition_record, transition_count> &transitions,
    const std::array<ares::smf::error_code, error_count> &errors,
    const test_state end_state) {
    EXPECT_EQ(obj.instrumentation.action_log_count, action_count);

    for (size_t i = 0; i < action_count; i++) {
        EXPECT_EQ(obj.instrumentation.action_records[i].state,
                  actions[i].state);
        EXPECT_EQ(obj.instrumentation.action_records[i].action,
                  actions[i].action);
    }

    EXPECT_EQ(obj.instrumentation.transition_log_count, transition_count);

    for (size_t i = 0; i < transition_count; i++) {
        EXPECT_EQ(obj.instrumentation.transition_records[i].source,
                  transitions[i].source);
        EXPECT_EQ(obj.instrumentation.transition_records[i].dest,
                  transitions[i].dest);
    }

    EXPECT_EQ(obj.instrumentation.error_log_count, error_count);

    for (size_t i = 0; i < error_count; i++) {
        EXPECT_EQ(obj.instrumentation.error_record[i], errors[i]);
    }

    EXPECT_EQ(obj.ctx.current_leaf_state(), &obj.ctx.states[end_state]);
}

/*
 * Test the copy semantics of the state machine, ensuring a fresh copy is
 * created.
 */
TEST(smf_tests, test_smf_copy_semantics) {
    test_object test_obj0{
        .ctx = ares::smf::state_machine(
            test_states, debug_hooks_t{.on_transition = on_transition,
                                       .on_action = on_action,
                                       .on_error = on_error}),
    };

    test_obj0.ctx.set_initial(STATE_A);

    // STATE_A -> STATE_B
    test_obj0.ctx.run_state();

    test_object test_obj1{
        .ctx = ares::smf::state_machine(test_obj0.ctx),
    };

    EXPECT_EQ(test_obj1.ctx.current_leaf_state(), nullptr);

    // STATE_B -> STATE_C
    test_obj0.ctx.run_state();

    EXPECT_EQ(test_obj1.ctx.current_leaf_state(), nullptr);
    test_obj1.ctx.set_initial(STATE_A);

    EXPECT_EQ(test_obj1.ctx.current_leaf_state(),
              &test_obj1.ctx.states[STATE_A]);

    test_obj1.ctx.run_state();

    // Check logs of object 0
    std::array obj0_expected_actions = {
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj0.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj0.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_ENTRY},
    };

    std::array obj0_expected_transitions = {
        transition_record{.source = &test_obj0.ctx.states[STATE_A],
                          .dest = &test_obj0.ctx.states[STATE_B]},
        transition_record{.source = &test_obj0.ctx.states[STATE_B],
                          .dest = &test_obj0.ctx.states[STATE_C]},
    };

    std::array<ares::smf::error_code, 0> obj0_expected_errors = {};

    check_object_records(test_obj0, obj0_expected_actions,
                         obj0_expected_transitions, obj0_expected_errors,
                         STATE_C);

    // Check logs of object 1
    std::array obj1_expected_actions = {
        action_record{.state = &test_obj1.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj1.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj1.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj1.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj1.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj1.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},
    };

    std::array obj1_expected_transitions = {
        transition_record{.source = &test_obj1.ctx.states[STATE_A],
                          .dest = &test_obj1.ctx.states[STATE_B]},
    };

    std::array<ares::smf::error_code, 0> obj1_expected_errors = {};

    check_object_records(test_obj1, obj1_expected_actions,
                         obj1_expected_transitions, obj1_expected_errors,
                         STATE_B);
}

/*
 * Test the move semantics of the state machine, ensuring the ownership is moved
 * to another object and the original is treated as a fresh copy.
 */
TEST(smf_tests, test_smf_move_semantics) {
    test_object test_obj0{
        .ctx = ares::smf::state_machine(
            test_states, debug_hooks_t{.on_transition = on_transition,
                                       .on_action = on_action,
                                       .on_error = on_error}),
    };

    test_obj0.ctx.set_initial(STATE_A);

    // STATE_A -> STATE_B
    test_obj0.ctx.run_state();

    EXPECT_EQ(test_obj0.ctx.current_leaf_state(),
              &test_obj0.ctx.states[STATE_B]);

    test_object test_obj1{
        .ctx = ares::smf::state_machine(std::move(test_obj0.ctx)),
    };

    EXPECT_NE(test_obj1.ctx.current_leaf_state(), nullptr);
    EXPECT_EQ(test_obj0.ctx.current_leaf_state(), nullptr);

    test_obj0.ctx.set_initial(STATE_A);

    // STATE_A -> STATE_B
    test_obj0.ctx.run_state();

    // STATE_B -> STATE_C
    test_obj1.ctx.run_state();

    // Check logs of object 0
    std::array obj0_expected_actions = {
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj0.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj0.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj0.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},
    };

    std::array obj0_expected_transitions = {
        transition_record{.source = &test_obj0.ctx.states[STATE_A],
                          .dest = &test_obj0.ctx.states[STATE_B]},
        transition_record{.source = &test_obj0.ctx.states[STATE_A],
                          .dest = &test_obj0.ctx.states[STATE_B]},
    };

    std::array<ares::smf::error_code, 0> obj0_expected_errors = {};

    check_object_records(test_obj0, obj0_expected_actions,
                         obj0_expected_transitions, obj0_expected_errors,
                         STATE_B);

    // Check logs of object 1
    std::array obj1_expected_actions = {
        action_record{.state = &test_obj1.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj1.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj1.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj1.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_ENTRY},
    };

    std::array obj1_expected_transitions = {
        transition_record{.source = &test_obj1.ctx.states[STATE_B],
                          .dest = &test_obj1.ctx.states[STATE_C]},
    };

    std::array<ares::smf::error_code, 0> obj1_expected_errors = {};

    check_object_records(test_obj1, obj1_expected_actions,
                         obj1_expected_transitions, obj1_expected_errors,
                         STATE_C);
}
