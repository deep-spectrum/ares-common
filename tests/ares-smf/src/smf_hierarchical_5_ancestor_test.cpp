/**
 * @file smf_hierarchical_5_ancestor_test.cpp
 *
 * @brief Hierarchical 5-ancestor test:
 *
 * Hierarchy: P05 > P04 > P03 > P02 > P01 > {A, B}, C (root), D (root)
 *
 * set_initial(A): P05_ENTRY .. P01_ENTRY, A_ENTRY
 *
 * Run 0: A_RUN (transitions to B, sibling under P01)
 *         -> A_EXIT, transition(A,B), B_ENTRY
 * Run 1: B_RUN (propagate), P01_RUN..P05_RUN (P05 transitions to C)
 *         -> B_EXIT, P01_EXIT..P05_EXIT, transition(B,C), C_ENTRY
 * Run 2: C_RUN (transitions to D)
 *         -> C_EXIT, transition(C,D), D_ENTRY
 *
 * @date 12/4/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares/smf/smf.hpp>
#include <ares/util.hpp>
#include <gtest/gtest.h>

static constexpr int32_t SMF_RUN = 3;
constexpr size_t TEST_MAX_ACTION_RECORDS = 64;
constexpr size_t TEST_MAX_TRANSITION_RECORDS = 16;
constexpr size_t TEST_MAX_ERROR_RECORDS = 4;

namespace {
enum test_state : size_t {
    P05 = 0,
    P04 = 1,
    P03 = 2,
    P02 = 3,
    P01 = 4,
    A = 5,
    B = 6,
    C = 7,
    D = 8,
};

struct action_record {
    const ares::smf::state<test_state, int32_t, 9, true> *state = nullptr;
    ares::smf::action_type action = ares::smf::ACTION_ENTRY;
};

struct transition_record {
    const ares::smf::state<test_state, int32_t, 9, true> *source = nullptr;
    const ares::smf::state<test_state, int32_t, 9, true> *dest = nullptr;
    int action_count = 0;
};

struct test_object {
    ares::smf::state_machine<test_state, int32_t, 9, true> ctx;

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
p05_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
p05_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
p05_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
p04_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
p04_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
p04_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
p03_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
p03_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
p03_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
p02_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
p02_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
p02_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
p01_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
p01_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
p01_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
state_a_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
state_a_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
state_b_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
state_b_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
state_c_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);
static void
state_c_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

static void
state_d_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx);

using HierarchicalState = ares::smf::state<test_state, int32_t, 9, true>;

static const std::array<const HierarchicalState, 9> test_states = {
    HierarchicalState{
        .id = P05,
        .entry = p05_entry,
        .run = p05_run,
        .exit = p05_exit,
        .parent = nullptr,
    },
    HierarchicalState{
        .id = P04,
        .entry = p04_entry,
        .run = p04_run,
        .exit = p04_exit,
        .parent = ares::smf::parent_ptr(test_states, P05),
    },
    HierarchicalState{
        .id = P03,
        .entry = p03_entry,
        .run = p03_run,
        .exit = p03_exit,
        .parent = ares::smf::parent_ptr(test_states, P04),
    },
    HierarchicalState{
        .id = P02,
        .entry = p02_entry,
        .run = p02_run,
        .exit = p02_exit,
        .parent = ares::smf::parent_ptr(test_states, P03),
    },
    HierarchicalState{
        .id = P01,
        .entry = p01_entry,
        .run = p01_run,
        .exit = p01_exit,
        .parent = ares::smf::parent_ptr(test_states, P02),
    },
    HierarchicalState{
        .id = A,
        .entry = state_a_entry,
        .run = state_a_run,
        .exit = state_a_exit,
        .parent = ares::smf::parent_ptr(test_states, P01),
    },
    HierarchicalState{
        .id = B,
        .entry = state_b_entry,
        .run = state_b_run,
        .exit = state_b_exit,
        .parent = ares::smf::parent_ptr(test_states, P01),
    },
    HierarchicalState{
        .id = C,
        .entry = state_c_entry,
        .run = state_c_run,
        .exit = state_c_exit,
        .parent = nullptr,
    },
    HierarchicalState{
        .id = D,
        .entry = state_d_entry,
        .run = nullptr,
        .exit = nullptr,
        .parent = nullptr,
    },
};

void p05_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
p05_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    test_object *o = ares::container_of(&ctx, &test_object::ctx);
    o->ctx.set_state(C);
    return ares::smf::EVENT_PROPAGATE;
}

void p05_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void p04_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
p04_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void p04_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void p03_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
p03_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void p03_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void p02_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
p02_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void p02_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void p01_entry(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
p01_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void p01_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void state_a_entry(
    ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_a_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    test_object *o = ares::container_of(&ctx, &test_object::ctx);
    o->ctx.set_state(B);
    return ares::smf::EVENT_PROPAGATE;
}

void state_a_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void state_b_entry(
    ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_b_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
    return ares::smf::EVENT_PROPAGATE;
}

void state_b_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void state_c_entry(
    ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

ares::smf::state_result
state_c_run(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    test_object *o = ares::container_of(&ctx, &test_object::ctx);
    o->ctx.set_state(D);
    return ares::smf::EVENT_PROPAGATE;
}

void state_c_exit(ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

void state_d_entry(
    ares::smf::state_machine<test_state, int32_t, 9, true> &ctx) {
    (void)ctx;
}

static void
on_action(const ares::smf::state_machine<test_state, int32_t, 9, true> &ctx,
          const ares::smf::state<test_state, int32_t, 9, true> &state,
          ares::smf::action_type type) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 9, true> *>(
            &ctx),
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

static void
on_transition(const ares::smf::state_machine<test_state, int32_t, 9, true> &ctx,
              const ares::smf::state<test_state, int32_t, 9, true> *src,
              const ares::smf::state<test_state, int32_t, 9, true> *dest) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 9, true> *>(
            &ctx),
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

static void
on_error(const ares::smf::state_machine<test_state, int32_t, 9, true> &ctx,
         ares::smf::error_code code) {
    test_object *obj = ares::container_of(
        const_cast<ares::smf::state_machine<test_state, int32_t, 9, true> *>(
            &ctx),
        &test_object::ctx);

    if (obj->instrumentation.error_log_count < TEST_MAX_ERROR_RECORDS) {
        obj->instrumentation
            .error_record[obj->instrumentation.error_log_count] = code;
        obj->instrumentation.error_log_count++;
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

static void run_fsm(test_object &test_obj) {
    test_obj.ctx.set_initial(test_obj.ctx.states[A]);

    for (int32_t i = 0; i < SMF_RUN; i++) {
        if (!test_obj.ctx.run_state()) {
            break;
        }
    }
}

TEST(smf_tests, test_smf_hierarchical_5_ancestors_instrumented) {
    test_object test_obj{
        .ctx = ares::smf::state_machine(
            test_states,
            ares::smf::instrumentation_hooks<test_state, int32_t, 9, true>{
                .on_transition = on_transition,
                .on_action = on_action,
                .on_error = on_error})};

    run_fsm(test_obj);

    /*
     * Expected action trace:
     *
     * Run 0: A_RUN (transitions to B, sibling under P01)
     *   A_RUN, A_EXIT, B_ENTRY
     *
     * Run 1: B_RUN (propagate), then ancestor runs bubble up,
     *   P05_RUN transitions to C
     *   B_RUN, P01_RUN, P02_RUN, P03_RUN, P04_RUN, P05_RUN
     *   then exits: B_EXIT, P01_EXIT, P02_EXIT, P03_EXIT, P04_EXIT, P05_EXIT
     *   then entry: C_ENTRY
     *
     * Run 2: C_RUN (transitions to D)
     *   C_RUN, C_EXIT, D_ENTRY
     */
    const std::array expected = {
        /* Initial + Run 0 */
        action_record{.state = &test_obj.ctx.states[P05],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[P04],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[P03],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[P02],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[P01],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[A],
                      .action = ares::smf::ACTION_ENTRY},
        action_record{.state = &test_obj.ctx.states[A],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[A],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[B],
                      .action = ares::smf::ACTION_ENTRY},
        /* Run 1: leaf + ancestor runs */
        action_record{.state = &test_obj.ctx.states[B],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[P01],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[P02],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[P03],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[P04],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[P05],
                      .action = ares::smf::ACTION_RUN},
        /* Run 1: exit chain (current=B, up to NULL) */
        action_record{.state = &test_obj.ctx.states[B],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[P01],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[P02],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[P03],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[P04],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[P05],
                      .action = ares::smf::ACTION_EXIT},
        /* Run 1: entry into C */
        action_record{.state = &test_obj.ctx.states[C],
                      .action = ares::smf::ACTION_ENTRY},
        /* Run 2 */
        action_record{.state = &test_obj.ctx.states[C],
                      .action = ares::smf::ACTION_RUN},
        action_record{.state = &test_obj.ctx.states[C],
                      .action = ares::smf::ACTION_EXIT},
        action_record{.state = &test_obj.ctx.states[D],
                      .action = ares::smf::ACTION_ENTRY},
    };

    check_action_log(expected, test_obj);

    ASSERT_EQ(test_obj.instrumentation.transition_log_count, 3);

    ASSERT_EQ(test_obj.instrumentation.transition_records[0].source,
              &test_obj.ctx.states[A]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[0].dest,
              &test_obj.ctx.states[B]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[1].source,
              &test_obj.ctx.states[B]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[1].dest,
              &test_obj.ctx.states[C]);

    ASSERT_EQ(test_obj.instrumentation.transition_records[2].source,
              &test_obj.ctx.states[C]);
    ASSERT_EQ(test_obj.instrumentation.transition_records[2].dest,
              &test_obj.ctx.states[D]);

    ASSERT_EQ(test_obj.ctx.current_leaf_state()->id, D);

    ASSERT_EQ(test_obj.instrumentation.error_log_count, 0);
}
