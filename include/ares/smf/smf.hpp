/**
 * @file smf.hpp
 *
 * @brief
 *
 * @date 12/3/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SMF_HPP
#define ARES_SMF_HPP

#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <type_traits>
#include <unordered_set>

namespace ares::smf {
enum action_type {
    ACTION_ENTRY,
    ACTION_RUN,
    ACTION_EXIT,
};

enum error_code {
    ERR_NONE,
    ERR_TRANSITION_IN_EXIT,
    ERR_NULL_TRANSITION,
};

enum state_result {
    EVENT_HANDLED,
    EVENT_PROPAGATE,
};

template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
class state_machine;

template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
struct state {
    T id;
    std::function<void(state_machine<T, result_t, array_size, hierarchical,
                                     initial_transition> &ctx)>
        entry = nullptr;
    std::function<state_result(
        state_machine<T, result_t, array_size, hierarchical, initial_transition>
            &ctx)>
        run = nullptr;
    std::function<void(state_machine<T, result_t, array_size, hierarchical,
                                     initial_transition> &ctx)>
        exit = nullptr;

    std::conditional_t<hierarchical, state *, std::nullptr_t> parent = nullptr;
    std::conditional_t<hierarchical && initial_transition, state *,
                       std::nullptr_t>
        initial = nullptr;
};

template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
struct instrumentation_hooks {
    std::function<void(
        const state_machine<T, result_t, array_size, hierarchical,
                            initial_transition> &ctx,
        const state<T, result_t, array_size> *src,
        const state<T, result_t, array_size> *dest)>
        on_transition = nullptr;
    std::function<void(
        const state_machine<T, result_t, array_size, hierarchical,
                            initial_transition> &ctx,
        const state<T, result_t, array_size> &state, action_type type)>
        on_action = nullptr;
    std::function<void(
        const state_machine<T, result_t, array_size, hierarchical,
                            initial_transition> &ctx,
        error_code code)>
        on_error = nullptr;
};

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
class state_machine {
  public:
    using state_t =
        state<T, result_t, array_size, hierarchical, initial_transition>;
    using instrument_t =
        instrumentation_hooks<T, result_t, array_size, hierarchical,
                              initial_transition>;
    using states_t = std::array<const state_t, array_size>;

    const states_t states;

    explicit state_machine(const states_t &states_arr,
                           const instrument_t &instrumentation = instrument_t())
        : states(states_arr), _hooks(instrumentation) {
        _check_states();
    }

    void set_initial(T init_state);
    void set_initial(const state_t *init_state);
    void set_initial(const state_t &init_state);

    // ideal for small state machines
    void set_state(T next_state);
    void set_state(const state_t *next_state);
    void set_state(const state_t &next_state);

    void set_terminate(result_t result);

    bool run_state();

    const state_t *current_leaf_state() const;

    const state_t *current_executing_state() const;

  private:
    const state_t *_current_state = nullptr;
    const state_t *_prev_state = nullptr;
    const state_t *_executing = nullptr;

    result_t _terminate_val;

    bool _new_state = false;
    bool _terminate = false;
    bool _is_exit = false;
    bool _handled = false;

    const instrument_t _hooks;

    void _check_states() const;

    const state_t *_find_state_from_id(const T &id) const;
    void _clear_internal_state();

    void _invoke_action(action_type action);
    void _invoke_error(error_code code);
    void _invoke_transition();

    void _invoke_entry();
    void _invoke_exit();
    void _invoke_run();

    void _set_initial_hierarchical();
    void _set_initial_flat();

    void _set_state_hierarchical(const state_t *next_state);
    void _set_state_flat(const state_t *next_state);

    void _run_state_hierarchical();
    void _run_state_flat();

    const state_t *_get_initial_transition(const state_t *state_);

    bool _is_descendent_of(const state_t *test_state,
                           const state_t *target_state);
    const state_t *_get_child_of(const state_t *states, const state_t *parent);
    const state_t *_get_lca_of(const state_t *src, const state_t *dest);
    bool _execute_all_entry_actions(const state_t *new_state,
                                    const state_t *topmost);
    void _execute_ancestor_run_actions();
    bool _execute_all_exit_actions(const state_t *topmost);
};

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
state_machine(const std::array<state<T, result_t, array_size, hierarchical,
                                     initial_transition>,
                               array_size> &,
              const instrumentation_hooks<T, result_t, array_size, hierarchical,
                                          initial_transition> &)
    -> state_machine<T, result_t, array_size, hierarchical, initial_transition>;

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_initial(T init_state) {

    _clear_internal_state();
    _current_state = _get_initial_transition(_find_state_from_id(init_state));
    _prev_state = nullptr;

    if constexpr (hierarchical) {
        // todo: figure out what is needed for hierarchical support
        _set_initial_hierarchical();
    } else {
        _set_initial_flat();
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_state(T next_state) {
    const state<T, result_t, array_size> *next_state_ =
        _find_state_from_id(next_state);
    set_state(next_state_);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_state(const state_t *next_state) {
    if (!next_state) {
        _invoke_error(ERR_NULL_TRANSITION);
        return;
    }

    if (_is_exit) {
        _invoke_error(ERR_TRANSITION_IN_EXIT);
        return;
    }

    if constexpr (hierarchical) {
        _set_state_hierarchical(next_state);
    } else {
        _set_state_flat(next_state);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_state(const state_t &next_state) {
    set_state(&next_state);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_terminate(result_t result) {
    _terminate = true;
    _terminate_val = result;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::run_state() {
    if (_terminate) {
        return false;
    }

    /* Executing a states run function could cause a transition, so clear the
     * internal state to ensure that the transition is handled correctly.
     */
    _clear_internal_state();

    if constexpr (hierarchical) {
        _run_state_hierarchical();
    } else {
        _run_state_flat();
    }

    return !_terminate;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical,
              initial_transition>::current_leaf_state() const {
    return _current_state;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical,
              initial_transition>::current_executing_state() const {
    if constexpr (hierarchical) {
        return _executing;
    } else {
        return _current_state;
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_check_states() const {
    std::unordered_set<T> seen;

    for (const auto &it : states) {
        // "contains" breaks with custom types
        // ReSharper disable once CppUseAssociativeContains
        if (seen.find(it.id) != seen.end()) {
            std::cerr << "Duplicate states detected\n";
            std::abort();
        }

        seen.insert(it.id);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical,
              initial_transition>::_find_state_from_id(const T &id) const {
    auto it = std::find_if(states.begin(), states.end(),
                           [id](const state<T, result_t, array_size> &item) {
                               return id == item.id;
                           });

    if (it != states.end()) {
        return &(*it);
    }

    return nullptr;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_clear_internal_state() {
    _is_exit = false;
    _terminate = false;
    _handled = false;
    _new_state = false;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_action(action_type action) {
    if (_hooks.on_action) {
        _hooks.on_action(*this, *_current_state, action);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_error(error_code code) {
    if (_hooks.on_error) {
        _hooks.on_error(*this, code);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_transition() {
    if (_hooks.on_transition) {
        _hooks.on_transition(*this, _prev_state, _current_state);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_entry() {
    if (_current_state->entry) {
        _invoke_action(ACTION_ENTRY);
        _current_state->entry(*this);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_exit() {
    if (_current_state->exit) {
        _is_exit = true;
        _invoke_action(ACTION_EXIT);
        _current_state->exit(*this);
        _is_exit = false;
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_run() {
    if (_current_state->run) {
        _invoke_action(ACTION_RUN);
        _current_state->run(*this);
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_set_initial_hierarchical() {
    _executing = _current_state;
    const state<T, result_t, array_size, hierarchical, initial_transition>
        *topmost = _get_child_of(_current_state, nullptr);

    // todo
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_set_initial_flat() {
    _invoke_entry();
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _set_state_flat(const state_t *next_state) {
    _invoke_exit();

    if (_terminate) {
        return;
    }

    _prev_state = _current_state;
    _current_state = next_state;

    _invoke_transition();

    _invoke_entry();
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_run_state_flat() {
    _invoke_run();
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _get_initial_transition(const state_t *state_) {
    if constexpr (hierarchical && initial_transition) {
        const state<T, result_t, array_size, hierarchical, initial_transition>
            *ret = state_;
        /*
         * The final target will be the deepest leaf state that
         * the target contains. Set that as the real target.
         */
        while (ret->initial != nullptr) {
            ret = ret->initial;
        }

        return ret;
    } else {
        return state_;
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _is_descendent_of(const state_t *test_state, const state_t *target_state) {
    for (const state_t *state_ = test_state; state_ != nullptr;
         state_ = state_->parent) {
        if (target_state->id == state_->id) {
            return true;
        }
    }

    return false;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical,
              initial_transition>::_get_child_of(const state_t *states,
                                                 const state_t *parent) {
    if (hierarchical) {
        const state_t *state_ = states;

        while (state_ != nullptr) {
            // TODO: Figure out how to deal with comparing states
            if (state_->parent == parent) {
                return state_;
            }

            state_ = state_->parent;
        }
    }

    return nullptr;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
const typename state_machine<T, result_t, array_size, hierarchical,
                             initial_transition>::state_t *
state_machine<T, result_t, array_size, hierarchical,
              initial_transition>::_get_lca_of(const state_t *src,
                                               const state_t *dest) {
    for (state_t *ancestor = src->parent; ancestor != nullptr;
         ancestor = ancestor->parent) {
        /* First common ancestor */
        if (_is_descendent_of(dest, ancestor)) {
            return ancestor;
        }
    }

    return nullptr;
}
} // namespace ares::smf

#endif // ARES_SMF_HPP
