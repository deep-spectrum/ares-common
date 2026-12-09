/**
 * @file smf_self_transition_test.cpp
 *
 * @brief Hierarchical self-transition test:
 *
 * Topology: ROOT > {PARENT_AB > {A, B}, PARENT_C > {C}, D}
 *   ROOT has initial = PARENT_AB
 *   PARENT_AB has initial = STATE_A
 *   PARENT_C has initial = STATE_C
 *
 * Normal flow:
 *   set_initial(PARENT_AB): follows initials to A, entry order ROOT,
 *   PARENT_AB, A (not captured — hooks installed after init)
 *
 *   Run 0: A_RUN (transitions to B, sibling)
 *           -> A_EXIT, transition(A,B), B_ENTRY
 *   Run 1: B_RUN (1st time, HANDLED — no propagation)
 *   Run 2: B_RUN (2nd time, PROPAGATE), PARENT_AB_RUN (transitions to STATE_C)
 *           -> B_EXIT, PARENT_AB_EXIT, transition(B,C), PARENT_C_ENTRY, C_ENTRY
 *   Run 3: C_RUN (1st time, propagate), PARENT_C_RUN (self-transition to
 * PARENT_C)
 *           -> C_EXIT, PARENT_C_EXIT(self), transition(C,C),
 *              PARENT_C_ENTRY(self), C_ENTRY
 *   Run 4: C_RUN (2nd time, transitions to D)
 *           -> C_EXIT, PARENT_C_EXIT, transition(C,D), D_ENTRY
 *
 * @date 12/4/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares/smf/smf.hpp>
#include <ares/util.hpp>
#include <gtest/gtest.h>

static constexpr int32_t SMF_RUN = 5;
constexpr size_t TEST_MAX_ACTION_RECORDS = 64;
constexpr size_t TEST_MAX_TRANSITION_RECORDS = 16;
constexpr size_t TEST_MAX_ERROR_RECORDS = 4;

namespace {
enum test_state : size_t {
    ROOT = 0,
    PARENT_AB = 1,
    PARENT_C = 2,
    STATE_A = 3,
    STATE_B = 4,
    STATE_C = 5,
    STATE_D = 6,
};

enum terminate_action {
    NONE,
    PARENT_ENTRY,
    PARENT_RUN,
    PARENT_EXIT,
    ENTRY,
    RUN,
    EXIT,
};

struct action_record {
    const ares::smf::state<test_state, int32_t, 7, true, true> *state = nullptr;
    ares::smf::action_type action = ares::smf::ACTION_ENTRY;
};

struct transition_record {
    const ares::smf::state<test_state, int32_t, 7, true, true> *source =
        nullptr;
    const ares::smf::state<test_state, int32_t, 7, true, true> *dest = nullptr;
    int action_count = 0;
};

struct test_object {
    ares::smf::state_machine<test_state, int32_t, 7, true, true> ctx;
    terminate_action terminate = NONE;
    int b_run_count = 0;
    int c_run_count = 0;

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

static void
root_entry(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
root_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void
root_exit(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void parent_ab_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result parent_ab_run(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void parent_ab_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void parent_c_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
parent_c_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void parent_c_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void state_a_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void
state_a_exit(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void state_b_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void
state_b_exit(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void state_c_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void
state_c_exit(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

static void state_d_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static ares::smf::state_result
state_d_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);
static void
state_d_exit(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx);

using HierarchicalState = ares::smf::state<test_state, int32_t, 7, true, true>;

static const std::array<const HierarchicalState, 7> test_states = {
    HierarchicalState{.id = ROOT,
                      .entry = root_entry,
                      .run = root_run,
                      .exit = root_exit,
                      .parent = nullptr,
                      .initial = ares::smf::parent_ptr(test_states, PARENT_AB)},
    HierarchicalState{.id = PARENT_AB,
                      .entry = parent_ab_entry,
                      .run = parent_ab_run,
                      .exit = parent_ab_exit,
                      .parent = ares::smf::parent_ptr(test_states, ROOT),
                      .initial = ares::smf::parent_ptr(test_states, STATE_A)},
    HierarchicalState{.id = PARENT_C,
                      .entry = parent_c_entry,
                      .run = parent_c_run,
                      .exit = parent_c_exit,
                      .parent = ares::smf::parent_ptr(test_states, ROOT),
                      .initial = ares::smf::parent_ptr(test_states, STATE_C)},
    HierarchicalState{.id = STATE_A,
                      .entry = state_a_entry,
                      .run = state_a_run,
                      .exit = state_a_exit,
                      .parent = ares::smf::parent_ptr(test_states, PARENT_AB),
                      .initial = nullptr},
    HierarchicalState{.id = STATE_B,
                      .entry = state_b_entry,
                      .run = state_b_run,
                      .exit = state_b_exit,
                      .parent = ares::smf::parent_ptr(test_states, PARENT_AB),
                      .initial = nullptr},
    HierarchicalState{.id = STATE_C,
                      .entry = state_c_entry,
                      .run = state_c_run,
                      .exit = state_c_exit,
                      .parent = ares::smf::parent_ptr(test_states, PARENT_C),
                      .initial = nullptr},
    HierarchicalState{.id = STATE_D,
                      .entry = state_d_entry,
                      .run = state_d_run,
                      .exit = state_d_exit,
                      .parent = ares::smf::parent_ptr(test_states, ROOT),
                      .initial = nullptr},
};

void root_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
root_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void root_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

void parent_ab_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == PARENT_ENTRY) {
        obj->ctx.set_terminate(-1);
    }
}

ares::smf::state_result parent_ab_run(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == PARENT_RUN) {
        obj->ctx.set_terminate(-1);
        return ares::smf::EVENT_PROPAGATE;
    }

    obj->ctx.set_state(STATE_C);
    return ares::smf::EVENT_HANDLED;
}

void parent_ab_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == PARENT_EXIT) {
        obj->ctx.set_terminate(-1);
    }
}

void parent_c_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result parent_c_run(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    /* Self-transition to PARENT_C */
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);
    obj->ctx.set_state(PARENT_C);
    return ares::smf::EVENT_PROPAGATE;
}

void parent_c_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

void state_a_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);
    if (obj->terminate == ENTRY) {
        obj->ctx.set_terminate(-1);
    }
}

ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);
    obj->ctx.set_state(STATE_B);
    return ares::smf::EVENT_PROPAGATE;
}

void state_a_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

void state_b_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == RUN) {
        obj->ctx.set_terminate(-1);
        return ares::smf::EVENT_PROPAGATE;
    }

    obj->b_run_count++;
    if (obj->b_run_count == 1) {
        /* First time: handle event, suppress propagation */
        return ares::smf::EVENT_HANDLED;
    }
    /* Second time: propagate to PARENT_AB */
    return ares::smf::EVENT_PROPAGATE;
}

void state_b_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

void state_c_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    obj->c_run_count++;
    if (obj->c_run_count == 1) {
        /* First time: propagate to parent (PARENT_C does self-transition) */
        return ares::smf::EVENT_PROPAGATE;
    }
    /* Second time: transition to D */
    obj->ctx.set_state(STATE_D);
    return ares::smf::EVENT_PROPAGATE;
}

void state_c_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == EXIT) {
        obj->ctx.set_terminate(-1);
    }
}

void state_d_entry(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_d_run(ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void state_d_exit(
    ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx) {
    (void)ctx;
}

static void on_action(
    const ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx,
    const ares::smf::state<test_state, int32_t, 7, true, true> &state,
    ares::smf::action_type type) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 7, true, true>
                       *>(&ctx),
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

static void on_transition(
    const ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx,
    const ares::smf::state<test_state, int32_t, 7, true, true> *src,
    const ares::smf::state<test_state, int32_t, 7, true, true> *dest) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 7, true, true>
                       *>(&ctx),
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

static void on_error(
    const ares::smf::state_machine<test_state, int32_t, 7, true, true> &ctx,
    ares::smf::error_code code) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 7, true, true>
                       *>(&ctx),
        &test_object::ctx);

    if (obj->instrumentation.error_log_count < TEST_MAX_ERROR_RECORDS) {
        obj->instrumentation
            .error_record[obj->instrumentation.error_log_count] = code;
        obj->instrumentation.error_log_count++;
    }
}

static void run_fsm(test_object &test_obj, terminate_action action) {
    test_obj.terminate = action;
    test_obj.ctx.set_initial(&test_obj.ctx.states[PARENT_AB]);

    for (int32_t i = 0; i < SMF_RUN; i++) {
        if (!test_obj.ctx.run_state()) {
            break;
        }
    }
}

template <size_t N>
static void
check_action_log(const std::array<action_record, N> &expected_actions,
                 test_object &test_obj) {
    ASSERT_EQ(test_obj.instrumentation.action_log_count,
              expected_actions.size())
        << "Expected " << expected_actions.size() << " action hooks";

    for (size_t i = 0; i < expected_actions.size(); i++) {
        ASSERT_EQ(test_obj.instrumentation.action_records[i].state,
                  expected_actions[i].state)
            << "Action " << i << ": wrong state";
        ASSERT_EQ(test_obj.instrumentation.action_records[i].action,
                  expected_actions[i].action)
            << "Action " << i << ": wrong action type";
    }
}

TEST(smf_tests, test_smf_self_transition_instrumented_normal) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, NONE);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 1: B_RUN (1st time, HANDLED — no propagation, no transition) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},

        /* Run 2: B_RUN (2nd, PROPAGATE) -> PARENT_AB_RUN (transitions to C) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 3: C_RUN (1st, PROPAGATE) -> PARENT_C_RUN (self-transition) */
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 4: C_RUN (2nd, transitions to D) */
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_D],
                      .action = ares::smf::ACTION_ENTRY},
    };

    check_action_log(expected_actions, test_obj);

    /* Transitions: A->B, B->C, C->C (self via parent), C->D */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 4);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[2].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[2].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[3].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[3].dest,
              &test_obj.ctx.states[STATE_D]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].action_count, 5);
    ASSERT_EQ(test_obj.instrumentation.transition_records[1].action_count, 11);
    ASSERT_EQ(test_obj.instrumentation.transition_records[2].action_count, 17);
    ASSERT_EQ(test_obj.instrumentation.transition_records[3].action_count, 22);

    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_D);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_parent_entry_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, PARENT_ENTRY);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 0);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_child_entry_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, ENTRY);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 0);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_parent_run_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, PARENT_RUN);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 1: B_RUN (1st time, HANDLED — no propagation, no transition) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},

        /* Run 2: B_RUN (2nd, PROPAGATE) -> PARENT_AB_RUN (transitions to C) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 1);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_parent_exit_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, PARENT_EXIT);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 1: B_RUN (1st time, HANDLED — no propagation, no transition) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},

        /* Run 2: B_RUN (2nd, PROPAGATE) -> PARENT_AB_RUN (transitions to C) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_EXIT},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 1);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_child_run_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, RUN);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 1: B_RUN (1st time, HANDLED — no propagation, no transition) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 1);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

TEST(smf_tests, test_smf_self_transition_instrumented_child_exit_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states, ares::smf::instrumentation_hooks<test_state, int32_t,
                                                          7, true, true>{
                             .on_transition = on_transition,
                             .on_action = on_action,
                             .on_error = on_error})};

    run_fsm(test_obj, EXIT);

    const std::array expected_actions = {
        /* Run 0: A_RUN transitions to B (sibling under PARENT_AB) */
        action_record{.state = &test_obj.ctx.states[ROOT],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 1: B_RUN (1st time, HANDLED — no propagation, no transition) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},

        /* Run 2: B_RUN (2nd, PROPAGATE) -> PARENT_AB_RUN (transitions to C) */
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_AB],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_ENTRY},

        /* Run 3: C_RUN (1st, PROPAGATE) -> PARENT_C_RUN (self-transition) */
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[PARENT_C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[STATE_C],
                      .action = ares::smf::ACTION_EXIT},
    };

    check_action_log(expected_actions, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 2);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}
