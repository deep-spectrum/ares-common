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

static constexpr int32_t SMF_RUN = 3;
constexpr size_t TEST_MAX_ACTION_RECORDS = 64;
constexpr size_t TEST_MAX_TRANSITION_RECORDS = 16;
constexpr size_t TEST_MAX_ERROR_RECORDS = 4;
