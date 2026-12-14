/**
 * @file smf_flat_test.cpp
 *
 * @brief Flat Test Transition:
 *
 * A_ENTRY --> A_RUN --> A_EXIT --> B_ENTRY --> B_RUN --|
 *                                                      |
 * |----------------------------------------------------|
 * |
 * |--> B_EXIT --> C_ENTRY --> C_RUN --> C_EXIT --> D_ENTRY
 *
 * This version uses the instrumentation hooks to verify the exact
 * sequence of actions and transitions.
 *
 * @date 12/4/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares/smf/smf.hpp>
#include <ares/util.hpp>
#include <gtest/gtest.h>

static constexpr int32_t SMF_RUN = 4;
constexpr size_t TEST_MAX_ACTION_RECORDS = 64;
constexpr size_t TEST_MAX_TRANSITION_RECORDS = 16;
constexpr size_t TEST_MAX_ERROR_RECORDS = 4;

namespace {
enum test_state : size_t {
    STATE_A = 0,
    STATE_B = 1,
    STATE_C = 2,
    STATE_D = 3,
    STATE_E = 4,
};

enum terminate_action {
    NONE,
    ENTRY,
    RUN,
    EXIT,
    ERROR,
    ERROR_PTR,
    ERROR_IN_EXIT,
};

struct test_object {
    ares::smf::state_machine<test_state, int32_t, 4> ctx;
    terminate_action terminate = NONE;

    struct {
        struct {
            const ares::smf::state<test_state, int32_t, 4> *state = nullptr;
            ares::smf::action_type action = ares::smf::ACTION_ENTRY;
        } action_record[TEST_MAX_ACTION_RECORDS];

        struct {
            const ares::smf::state<test_state, int32_t, 4> *source = nullptr;
            const ares::smf::state<test_state, int32_t, 4> *dest = nullptr;
            int action_count = 0;
        } transition_record[TEST_MAX_TRANSITION_RECORDS];

        ares::smf::error_code error_record[TEST_MAX_ERROR_RECORDS] = {
            ares::smf::ERR_NONE};

        int action_log_count = 0;
        int transition_log_count = 0;
        int error_log_count = 0;
    } instrumentation;
};
} // namespace

static void
state_a_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static void state_a_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx);

static void
state_b_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static void state_b_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx);

static void
state_c_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static void state_c_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx);

static void
state_d_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static ares::smf::state_result
state_d_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx);
static void state_d_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx);

static const std::array<const ares::smf::state<test_state, int32_t, 4>, 4>
    test_states = {
        ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                 .entry = state_a_entry,
                                                 .run = state_a_run,
                                                 .exit = state_a_exit},
        ares::smf::state<test_state, int32_t, 4>{.id = STATE_B,
                                                 .entry = state_b_entry,
                                                 .run = state_b_run,
                                                 .exit = state_b_exit},
        ares::smf::state<test_state, int32_t, 4>{.id = STATE_C,
                                                 .entry = state_c_entry,
                                                 .run = state_c_run,
                                                 .exit = state_c_exit},
        ares::smf::state<test_state, int32_t, 4>{.id = STATE_D,
                                                 .entry = state_d_entry,
                                                 .run = state_d_run,
                                                 .exit = state_d_exit},
};

void state_a_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == ENTRY) {
        obj->ctx.set_terminate(-1);
    }
}

ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);
    obj->ctx.set_state(STATE_B);
    return ares::smf::EVENT_HANDLED;
}

void state_a_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    (void)ctx;
}

void state_b_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == RUN) {
        obj->ctx.set_terminate(-1);
        return ares::smf::EVENT_HANDLED;
    }

    obj->ctx.set_state(&obj->ctx.states[STATE_C]);
    return ares::smf::EVENT_HANDLED;
}

void state_b_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    (void)ctx;
}

void state_c_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);
    obj->ctx.set_state(obj->ctx.states[STATE_D]);
    return ares::smf::EVENT_HANDLED;
}

void state_c_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == EXIT) {
        obj->ctx.set_terminate(-1);
    }
}

void state_d_entry(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_d_run(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == ERROR) {
        obj->ctx.set_state(STATE_E);
    }

    if (obj->terminate == ERROR_PTR) {
        obj->ctx.set_state(nullptr);
    }

    if (obj->terminate == ERROR_IN_EXIT) {
        obj->ctx.set_state(STATE_A);
    }

    return ares::smf::EVENT_HANDLED;
}

void state_d_exit(ares::smf::state_machine<test_state, int32_t, 4> &ctx) {
    test_object *obj = ares::container_of(&ctx, &test_object::ctx);

    if (obj->terminate == ERROR_IN_EXIT) {
        obj->ctx.set_state(STATE_B);
    }
}

static void
on_action(const ares::smf::state_machine<test_state, int32_t, 4> &ctx,
          const ares::smf::state<test_state, int32_t, 4> &state,
          ares::smf::action_type type) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 4> *>(&ctx),
        &test_object::ctx);

    if (obj->instrumentation.action_log_count < TEST_MAX_ACTION_RECORDS) {
        obj->instrumentation
            .action_record[obj->instrumentation.action_log_count]
            .state = &state;
        obj->instrumentation
            .action_record[obj->instrumentation.action_log_count]
            .action = type;
        obj->instrumentation.action_log_count++;
    }
}

static void
on_transition(const ares::smf::state_machine<test_state, int32_t, 4> &ctx,
              const ares::smf::state<test_state, int32_t, 4> *src,
              const ares::smf::state<test_state, int32_t, 4> *dest) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 4> *>(&ctx),
        &test_object::ctx);

    if (obj->instrumentation.transition_log_count <
        TEST_MAX_TRANSITION_RECORDS) {
        obj->instrumentation
            .transition_record[obj->instrumentation.transition_log_count]
            .source = src;
        obj->instrumentation
            .transition_record[obj->instrumentation.transition_log_count]
            .dest = dest;
        obj->instrumentation
            .transition_record[obj->instrumentation.transition_log_count]
            .action_count = obj->instrumentation.action_log_count;
        obj->instrumentation.transition_log_count++;
    }
}

static void
on_error(const ares::smf::state_machine<test_state, int32_t, 4> &ctx,
         ares::smf::error_code code) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 4> *>(&ctx),
        &test_object::ctx);

    if (obj->instrumentation.error_log_count < TEST_MAX_ERROR_RECORDS) {
        obj->instrumentation
            .error_record[obj->instrumentation.error_log_count] = code;
        obj->instrumentation.error_log_count++;
    }
}

static int32_t run_fsm(test_object &test_obj, test_state initial,
                       terminate_action term) {
    test_obj.terminate = term;
    test_obj.ctx.set_initial(initial);

    for (int32_t i = 0; i < SMF_RUN; i++) {
        if (!test_obj.ctx.run_state()) {
            return i;
        }
    }

    return SMF_RUN;
}

/*
 * Flat test: normal transitions A -> B -> C -> D
 *
 * set_initial(A):
 *
 * Run 0: A_RUN -> [A transitions to B] -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN -> [B transitions to C] -> B_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN -> [C transitions to D] -> C_EXIT, transition(C,D), D_ENTRY
 */
TEST(smf_tests, test_smf_flat_instrumented_normal) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, NONE), SMF_RUN);

    /* Verify action sequence */
    ASSERT_EQ(test_obj.instrumentation.action_log_count, 11)
        << "Expected 11 action hooks";

    /* Run -1: A_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    /* Run 0: A_ENTRY, A_RUN, A_EXIT, B_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    /* Run 1: B_RUN, B_EXIT, C_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[5].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[5].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[6].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[6].action,
              ares::smf::ACTION_ENTRY);

    /* Run 2: C_RUN, C_EXIT, D_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[7].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[7].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[8].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[8].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[9].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[9].action,
              ares::smf::ACTION_ENTRY);

    /* Run 3: D_RUN */
    ASSERT_EQ(test_obj.instrumentation.action_record[10].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[10].action,
              ares::smf::ACTION_RUN);

    /* Verify transition sequence */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 3)
        << "Expected 3 transitions";

    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[2].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[2].dest,
              &test_obj.ctx.states[STATE_D]);

    /* Verify no errors */
    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);

    /* Verify final state */
    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_D);
}

/*
 * Flat test: terminate in entry action of State A
 *
 * set_initial(A): state_a_entry terminates.
 * run_state returns immediately due to terminate flag.
 * No transitions are captured.
 */
TEST(smf_tests, test_smf_flat_instrumented_entry_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, ENTRY), 0)
        << "Run 0 should return the terminate value";

    ASSERT_EQ(test_obj.instrumentation.action_log_count, 1)
        << "Initial entry action should be recorded only";

    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 0)
        << "No transitions should occur";

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

/*
 * Flat test: terminate in run action of State B
 *
 * set_initial(A):
 * Run 0: A_RUN -> [A transitions to B] -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN (terminates), returns the terminate value
 */
TEST(smf_tests, test_smf_flat_instrumented_run_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, RUN), 1)
        << "Run 1 should return the terminate value";

    /* A_ENTRY, A_RUN, A_EXIT, B_ENTRY, B_RUN = 5 actions */
    ASSERT_EQ(test_obj.instrumentation.action_log_count, 5)
        << "Expected 5 action hooks before termination";

    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    /* STATE_A -> STATE_B */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 1);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

/*
 * Flat test: terminate in exit action of State C
 *
 * set_initial(A):
 * Run 0: A_RUN, A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN, B_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN, C_EXIT (terminates during exit), returns the terminate value
 */
TEST(smf_tests, test_smf_flat_instrumented_exit_terminate) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, EXIT), 2)
        << "Run 2 should return the terminate value";

    ASSERT_EQ(test_obj.instrumentation.action_log_count, 9)
        << "Expected 9 action hooks";

    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[5].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[5].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[6].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[6].action,
              ares::smf::ACTION_ENTRY);

    ASSERT_EQ(test_obj.instrumentation.action_record[7].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[7].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[8].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[8].action,
              ares::smf::ACTION_EXIT);

    /* Two transitions completed before the third was aborted by terminate in
     * exit */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 2)
        << "Expected 2 transitions";

    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}

/*
 * Flat test: erroneous transitions A -> B -> C -> D -> E
 *
 * set_initial(A):
 *
 * Run 0: A_RUN -> [A transitions to B] -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN -> [B transitions to C] -> B_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN -> [C transitions to D] -> C_EXIT, transition(C,D), D_ENTRY
 * Run 3: D_RUN -> [D transitions to E (does not exist)] -> D_RUN
 */
TEST(smf_tests, test_smf_flat_instrumented_bad_state) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, ERROR), 4)
        << "Run 4 should return the terminate value";

    /* Verify action sequence */
    ASSERT_EQ(test_obj.instrumentation.action_log_count, 11)
        << "Expected 11 action hooks";

    /* Run -1: A_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    /* Run 0: A_ENTRY, A_RUN, A_EXIT, B_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    /* Run 1: B_RUN, B_EXIT, C_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[5].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[5].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[6].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[6].action,
              ares::smf::ACTION_ENTRY);

    /* Run 2: C_RUN, C_EXIT, D_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[7].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[7].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[8].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[8].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[9].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[9].action,
              ares::smf::ACTION_ENTRY);

    /* Run 3: D_RUN */
    ASSERT_EQ(test_obj.instrumentation.action_record[10].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[10].action,
              ares::smf::ACTION_RUN);

    /* Verify transition sequence */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 3)
        << "Expected 3 transitions";

    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[2].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[2].dest,
              &test_obj.ctx.states[STATE_D]);

    /* Verify errors */
    ASSERT_EQ(test_obj.instrumentation.error_log_count, 1);
    ASSERT_EQ(test_obj.instrumentation.error_record[0],
              ares::smf::ERR_NULL_TRANSITION);

    /* Verify final state */
    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_D)
        << "Erroneous value should not cause a state change";
}

/*
 * Flat test: erroneous transitions A -> B -> C -> D -> NULL
 *
 * set_initial(A):
 *
 * Run 0: A_RUN -> [A transitions to B] -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN -> [B transitions to C] -> B_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN -> [C transitions to D] -> C_EXIT, transition(C,D), D_ENTRY
 * Run 3: D_RUN -> [D transitions to NULL (does not exist)] -> D_RUN
 */
TEST(smf_tests, test_smf_flat_instrumented_bad_state_ptr) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, ERROR_PTR), 4)
        << "Run 4 should return the terminate value";

    /* Verify action sequence */
    ASSERT_EQ(test_obj.instrumentation.action_log_count, 11)
        << "Expected 11 action hooks";

    /* Run -1: A_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    /* Run 0: A_ENTRY, A_RUN, A_EXIT, B_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    /* Run 1: B_RUN, B_EXIT, C_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[5].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[5].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[6].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[6].action,
              ares::smf::ACTION_ENTRY);

    /* Run 2: C_RUN, C_EXIT, D_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[7].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[7].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[8].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[8].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[9].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[9].action,
              ares::smf::ACTION_ENTRY);

    /* Run 3: D_RUN */
    ASSERT_EQ(test_obj.instrumentation.action_record[10].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[10].action,
              ares::smf::ACTION_RUN);

    /* Verify transition sequence */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 3)
        << "Expected 3 transitions";

    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[2].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[2].dest,
              &test_obj.ctx.states[STATE_D]);

    /* Verify errors */
    ASSERT_EQ(test_obj.instrumentation.error_log_count, 1);
    ASSERT_EQ(test_obj.instrumentation.error_record[0],
              ares::smf::ERR_NULL_TRANSITION);

    /* Verify final state */
    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_D)
        << "Erroneous value should not cause a state change";
}

/*
 * Flat test: erroneous transitions A -> B -> C -> D -> A
 *
 * set_initial(A):
 *
 * Run 0: A_RUN -> [A transitions to B] -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN -> [B transitions to C] -> B_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN -> [C transitions to D] -> C_EXIT, transition(C,D), D_ENTRY
 * Run 3: D_RUN -> [D transitions to A] -> D_EXIT, transition(D,A), A_ENTRY
 *
 * 1 error: D_EXIT (transition in exit)
 */
TEST(smf_tests, test_smf_flat_instrumented_transition_in_exit) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    ASSERT_EQ(run_fsm(test_obj, STATE_A, ERROR_IN_EXIT), 4)
        << "Run 4 should return the terminate value";

    /* Verify action sequence */
    ASSERT_EQ(test_obj.instrumentation.action_log_count, 13)
        << "Expected 13 action hooks";

    /* Run -1: A_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[0].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[0].action,
              ares::smf::ACTION_ENTRY);

    /* Run 0: A_ENTRY, A_RUN, A_EXIT, B_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[1].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[1].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[2].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[2].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[3].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[3].action,
              ares::smf::ACTION_ENTRY);

    /* Run 1: B_RUN, B_EXIT, C_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[4].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[4].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[5].state,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.action_record[5].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[6].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[6].action,
              ares::smf::ACTION_ENTRY);

    /* Run 2: C_RUN, C_EXIT, D_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[7].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[7].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[8].state,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.action_record[8].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[9].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[9].action,
              ares::smf::ACTION_ENTRY);

    /* Run 3: D_RUN, D_EXIT, A_ENTRY */
    ASSERT_EQ(test_obj.instrumentation.action_record[10].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[10].action,
              ares::smf::ACTION_RUN);

    ASSERT_EQ(test_obj.instrumentation.action_record[11].state,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.action_record[11].action,
              ares::smf::ACTION_EXIT);

    ASSERT_EQ(test_obj.instrumentation.action_record[12].state,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.action_record[12].action,
              ares::smf::ACTION_ENTRY);

    /* Verify transition sequence */
    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 4)
        << "Expected 4 transitions";

    ASSERT_EQ(test_obj.instrumentation.transition_record[0].source,
              &test_obj.ctx.states[STATE_A]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[0].dest,
              &test_obj.ctx.states[STATE_B]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[1].source,
              &test_obj.ctx.states[STATE_B]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[1].dest,
              &test_obj.ctx.states[STATE_C]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[2].source,
              &test_obj.ctx.states[STATE_C]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[2].dest,
              &test_obj.ctx.states[STATE_D]);

    ASSERT_EQ(test_obj.instrumentation.transition_record[3].source,
              &test_obj.ctx.states[STATE_D]);
    ASSERT_EQ(test_obj.instrumentation.transition_record[3].dest,
              &test_obj.ctx.states[STATE_A]);

    /* Verify errors */
    ASSERT_EQ(test_obj.instrumentation.error_log_count, 1);
    ASSERT_EQ(test_obj.instrumentation.error_record[0],
              ares::smf::ERR_TRANSITION_IN_EXIT);

    /* Verify final state */
    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_A)
        << "Trying to transition in exit should not cause a state change";
}

static void duplicate_test1() {
    const std::array<const ares::smf::state<test_state, int32_t, 4>, 4> test1 =
        {
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_a_entry,
                                                     .run = state_a_run,
                                                     .exit = state_a_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
        };

    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test1,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    // Should abort
}

static void duplicate_test2() {
    const std::array<const ares::smf::state<test_state, int32_t, 4>, 4> test2 =
        {
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_a_entry,
                                                     .run = state_a_run,
                                                     .exit = state_a_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_B,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_C,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
            ares::smf::state<test_state, int32_t, 4>{.id = STATE_A,
                                                     .entry = state_b_entry,
                                                     .run = state_b_run,
                                                     .exit = state_b_exit},
        };

    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test2,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    // Should abort
}

TEST(smf_tests, duplicate_states) {
    EXPECT_EXIT(duplicate_test1(), ::testing::KilledBySignal(SIGABRT), ".*");
    EXPECT_EXIT(duplicate_test2(), ::testing::KilledBySignal(SIGABRT), ".*");
}

TEST(smf_tests, bad_usage) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 4>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error}),
    };

    test_obj.ctx.set_initial(STATE_A);

    test_obj.ctx.set_state(STATE_B);
    test_obj.ctx.set_terminate(-1);

    /* Verify errors */
    ASSERT_EQ(test_obj.instrumentation.error_log_count, 2);
    ASSERT_EQ(test_obj.instrumentation.error_record[0],
              ares::smf::ERR_BAD_USAGE);

    ASSERT_EQ(test_obj.instrumentation.error_record[1],
              ares::smf::ERR_BAD_USAGE);

    /* Verify final state */
    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, STATE_A)
        << "Trying to set the state or terminate outside of state machine "
           "actions should not do anything";
}
