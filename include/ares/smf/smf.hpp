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
#include <exception>
#include <functional>
// #include <string>
// #include <utility>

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

// class state_exception : public std::exception {
//   public:
//     explicit state_exception(std::string msg) : _msg(std::move(msg)) {}
//
//     [[nodiscard]] const char *what() const noexcept override {
//         return _msg.c_str();
//     }
//
//   private:
//     std::string _msg;
// };

template <typename T, typename result_t, size_t array_size>
class state_machine;

template <typename T, typename result_t, size_t array_size>
struct state {
    T id;
    std::function<void(state_machine<T, result_t, array_size> &ctx)> entry =
        nullptr;
    std::function<state_result(state_machine<T, result_t, array_size> &ctx)>
        run = nullptr;
    std::function<void(state_machine<T, result_t, array_size> &ctx)> exit =
        nullptr;

    // todo: hierarchical state machines
    // const state *parent;
};

template <typename T, typename result_t, size_t array_size>
struct instrumentation_hooks {
    std::function<void(const state_machine<T, result_t, array_size> &ctx,
                       const state<T, result_t, array_size> *src,
                       const state<T, result_t, array_size> *dest)>
        on_transition = nullptr;
    std::function<void(const state_machine<T, result_t, array_size> &ctx,
                       const state<T, result_t, array_size> &state,
                       action_type type)>
        on_action = nullptr;
    std::function<void(const state_machine<T, result_t, array_size> &ctx,
                       error_code code)>
        on_error = nullptr;
};

template <typename T, typename result_t, size_t array_size>
class state_machine {
  public:
    explicit state_machine(
        const std::array<const state<T, result_t, array_size>, array_size>
            &states,
        const instrumentation_hooks<T, result_t, array_size> &instrumentation =
            instrumentation_hooks<T, result_t, array_size>())
        : _states(states), _hooks(instrumentation) {}

    void set_initial(T init_state);

    // ideal for small state machines
    void set_state(T next_state);

    void set_state(const state<T, result_t, array_size> *next_state);

    void set_terminate(result_t result);

    bool run_state();

    const state<T, result_t, array_size> *current_leaf_state() const;

    const state<T, result_t, array_size> *current_executing_state() const;

    const std::array<const state<T, result_t, array_size>, array_size> &
    states() const;

  private:
    const std::array<const state<T, result_t, array_size>, array_size> _states;

    const state<T, result_t, array_size> *_current_state = nullptr;
    const state<T, result_t, array_size> *_prev_state = nullptr;
    // todo: const state<T, result_t, array_size> *_executing = nullptr;

    result_t _terminate_val;

    bool _new_state = false;
    bool _terminate = false;
    bool _is_exit = false;
    bool _handled = false;

    const instrumentation_hooks<T, result_t, array_size> _hooks;

    const state<T, result_t, array_size> *
    _find_state_from_id(const T &id) const;
    void _clear_internal_state();

    void _invoke_action(action_type action);
    void _invoke_error(error_code code);
    void _invoke_transition();

    void _invoke_entry();
    void _invoke_exit();
    void _invoke_run();
};

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::set_initial(T init_state) {
    _clear_internal_state();
    _current_state = _find_state_from_id(init_state);
    _prev_state = nullptr;

    // todo: hierarchical support here

    _invoke_entry();
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::set_state(T next_state) {
    const state<T, result_t, array_size> *next_state_ =
        _find_state_from_id(next_state);
    set_state(next_state_);
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::set_state(
    const state<T, result_t, array_size> *next_state) {
    if (!next_state) {
        _invoke_error(ERR_NULL_TRANSITION);
        return;
    }

    if (_is_exit) {
        _invoke_error(ERR_TRANSITION_IN_EXIT);
        return;
    }

    // todo: hierarchical states

    // end todo

    _invoke_exit();

    if (_terminate) {
        return;
    }

    _prev_state = _current_state;
    _current_state = next_state;

    _invoke_transition();

    _invoke_entry();
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::set_terminate(result_t result) {
    _terminate = true;
    _terminate_val = result;
}

template <typename T, typename result_t, size_t array_size>
bool state_machine<T, result_t, array_size>::run_state() {
    if (_terminate) {
        return false;
    }

    /* Executing a states run function could cause a transition, so clear the
     * internal state to ensure that the transition is handled correctly.
     */
    _clear_internal_state();

    // todo: hierarchical states

    // end todo

    _invoke_run();

    return !_terminate;
}

template <typename T, typename result_t, size_t array_size>
const state<T, result_t, array_size> *
state_machine<T, result_t, array_size>::current_leaf_state() const {
    return _current_state;
}

template <typename T, typename result_t, size_t array_size>
const state<T, result_t, array_size> *
state_machine<T, result_t, array_size>::current_executing_state() const {
    // todo: hierarchical state machine
    return _current_state;
}

template <typename T, typename result_t, size_t array_size>
const std::array<const state<T, result_t, array_size>, array_size> &
state_machine<T, result_t, array_size>::states() const {
    return _states;
}

template <typename T, typename result_t, size_t array_size>
const state<T, result_t, array_size> *
state_machine<T, result_t, array_size>::_find_state_from_id(const T &id) const {
    auto it = std::find_if(_states.begin(), _states.end(),
                           [id](const state<T, result_t, array_size> &item) {
                               return id == item.id;
                           });

    if (it != _states.end()) {
        return &(*it);
    }

    return nullptr;
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_clear_internal_state() {
    _is_exit = false;
    _terminate = false;
    _handled = false;
    _new_state = false;
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_action(
    action_type action) {
    if (_hooks.on_action) {
        _hooks.on_action(*this, *_current_state, action);
    }
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_error(error_code code) {
    if (_hooks.on_error) {
        _hooks.on_error(*this, code);
    }
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_transition() {
    if (_hooks.on_transition) {
        _hooks.on_transition(*this, _prev_state, _current_state);
    }
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_entry() {
    if (_current_state->entry) {
        _invoke_action(ACTION_ENTRY);
        _current_state->entry(*this);
    }
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_exit() {
    if (_current_state->exit) {
        _is_exit = true;
        _invoke_action(ACTION_EXIT);
        _current_state->exit(*this);
        _is_exit = false;
    }
}

template <typename T, typename result_t, size_t array_size>
void state_machine<T, result_t, array_size>::_invoke_run() {
    if (_current_state->run) {
        _invoke_action(ACTION_RUN);
        _current_state->run(*this);
    }
}
} // namespace ares::smf

#endif // ARES_SMF_HPP
