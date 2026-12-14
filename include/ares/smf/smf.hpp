/**
 * @file smf.hpp
 *
 * @brief Ares state machine framework
 *
 * @date 12/3/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SMF_HPP
#define ARES_SMF_HPP

#include <algorithm>
#include <ares/assert.h>
#include <array>
#include <functional>
#include <iostream>
#include <type_traits>
#include <unordered_set>

namespace ares::smf {
/**
 * The different action types for state machine instrumentation.
 */
enum action_type {
    ACTION_ENTRY, ///< State entry function is being invoked.
    ACTION_RUN,   ///< State run function is being invoked.
    ACTION_EXIT,  ///< State exit function is being invoked.
};

/**
 * The different error codes for state machine instrumentation.
 */
enum error_code {
    ERR_NONE,               ///< No error.
    ERR_TRANSITION_IN_EXIT, ///< Attempted to transition to a different state
                            ///< from a state exit function.
    ERR_NULL_TRANSITION,    ///< Invalid transition detected.
    ERR_BAD_USAGE, ///< Attempted to transition to a new state or terminate the
                   ///< state machine from outside the state machine.
};

/**
 * The state run result.
 */
enum state_result {
    /**
     * State action handled. Returning this will stop run event propagation to
     * the parent states in a hierarchical state machine.
     */
    EVENT_HANDLED,

    /**
     * Propagate the event to the parent state. This has no effect in a flat
     * state machine.
     */
    EVENT_PROPAGATE,
};

template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
class state_machine;

/**
 * @struct state
 *
 * General state for a state machine.
 *
 * @tparam T The state id type. This is usually an enumeration.
 * @tparam result_t The result type.
 * @tparam array_size The array size for the array of states.
 * @tparam hierarchical Flag indicating if the state machine is flat or not.
 * @tparam initial_transition Flag indicating if the hierarchical state machine
 * uses initial transitions. This does nothing if the hierarchical flag is @p
 * false.
 */
template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
struct state {
    using state_machine_t = state_machine<T, result_t, array_size, hierarchical,
                                          initial_transition>;

    /**
     * The state id. This must be unique in the state machine.
     */
    T id;

    /**
     * Optional method that will be run when this state is entered.
     *
     * @param[in] ctx Reference to the state machine object.
     */
    std::function<void(state_machine_t &ctx)> entry = nullptr;

    /**
     * Optional method that will be run repeatedly during state machine loop.
     *
     * @param[in] ctx Reference to the state machine object.
     *
     * @return If the event should be propagated to parent states or not.
     * Ignored for flat state machines.
     */
    std::function<state_result(state_machine_t &ctx)> run = nullptr;

    /**
     * Optional method that will be run when this state exits.
     *
     * @param[in] ctx Reference to the state machine object.
     */
    std::function<void(state_machine_t &ctx)> exit = nullptr;

    /**
     * Optional parent state that contains common entry/run/exit implementation
     * among various child states.
     *
     * entry: Parent function executes BEFORE child function.
     * run: Parent function executes AFTER child function.
     * exit: Parent function executes AFTER child function.
     *
     * @note When transitioning between two child states with a shared parent,
     * that parent's entry and exit functions do not execute.
     */
    std::conditional_t<hierarchical, const state *, std::nullptr_t> parent =
        nullptr;

    /**
     * Optional initial transition state. nullptr for leaf states.
     */
    std::conditional_t<hierarchical && initial_transition, const state *,
                       std::nullptr_t>
        initial = nullptr;
};

/**
 * Helper function for retrieving state pointers for the parent state pointer
 * and initial state pointer.
 *
 * @tparam T The state type.
 * @tparam N The array size.
 * @param state_array The state array to retrieve the pointer from.
 * @param parent_index The index of the parent or initial state.
 * @return Pointer to the specified state.
 */
template <typename T, size_t N>
constexpr const typename std::array<T, N>::value_type *
state_ptr(const std::array<T, N> &state_array, size_t parent_index) {
    return &state_array[parent_index];
}

/**
 * @struct instrumentation_hooks
 *
 * Collection of optional instrumentation hooks.
 *
 * @tparam T The state id type. This is usually an enumeration.
 * @tparam result_t The result type.
 * @tparam array_size The state array size.
 * @tparam hierarchical Flag indicating if the state machine is flat or not.
 * @tparam initial_transition Flag indicating if the hierarchical state machine
 * uses initial transitions. This does nothing if the hierarchical flag is @p
 * false.
 */
template <typename T, typename result_t, size_t array_size,
          bool hierarchical = false, bool initial_transition = false>
struct instrumentation_hooks {
    using state_machine_t = state_machine<T, result_t, array_size, hierarchical,
                                          initial_transition>;
    using state_t =
        state<T, result_t, array_size, hierarchical, initial_transition>;

    /**
     * Hook called on transition.
     *
     * @param[in] ctx Reference to the state machine object.
     * @param[in] src Pointer to the state being transitioned from.
     * @param[in] dest Pointer to the state being transitioned to.
     */
    std::function<void(const state_machine_t &ctx, const state_t *src,
                       const state_t *dest)>
        on_transition = nullptr;

    /**
     * Hook called on entry/run/exit actions.
     *
     * @param[in] Reference to the state machine object.
     * @param[in] state Reference to the state whose action is about to execute.
     * @param[in] type Which action is about to execute.
     */
    std::function<void(const state_machine_t &ctx, const state_t &state,
                       action_type type)>
        on_action = nullptr;

    /**
     * Hook called when an invalid operation is detected.
     *
     * @param[in] Reference to the state machine object.
     * @param[in] code The invalid operation that took place.
     */
    std::function<void(const state_machine_t &ctx, error_code code)> on_error =
        nullptr;
};

/**
 * @class state_machine
 *
 * Class that handles running the state machine.
 *
 * @tparam T The state id type. This is usually an enumeration.
 * @tparam result_t The result type.
 * @tparam array_size The state array size.
 * @tparam hierarchical Flag indicating if the state machine is flat or not.
 * @tparam initial_transition Flag indicating if the hierarchical state machine
 * uses initial transitions. This does nothing if the hierarchical flag is @p
 * false.
 *
 * @note This class is not thread safe.
 */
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

  private:
    template <typename PtrT>
    static constexpr auto _remap_ptr(PtrT original, const state_t *src,
                                     const state_t *dest) {

        if constexpr (std::is_same_v<PtrT, std::nullptr_t>) {
            return nullptr;
        } else {
            if (original == nullptr) {
                return static_cast<const state_t *>(nullptr);
            }
            return static_cast<const state_t *>(dest + (original - src));
        }
    }

    bool _check_state_pointer_in_states(const state_t *ptr) const;
    [[nodiscard]] bool _verify_state_pointers() const;
    [[nodiscard]] bool _verify_execution_pointers() const;

    template <std::size_t... Is>
    constexpr state_machine(const states_t &src, const instrument_t &hooks,
                            std::index_sequence<Is...>)
        : states{state_t{
              .id = src[Is].id,
              .entry = src[Is].entry,
              .run = src[Is].run,
              .exit = src[Is].exit,
              .parent =
                  _remap_ptr(src[Is].parent, src.data(), this->states.data()),
              .initial =
                  _remap_ptr(src[Is].initial, src.data(), this->states.data()),
          }...},
          _hooks(hooks) {}

  public:
    /**
     * The states associated with the state machine object.
     */
    const states_t states;

    /**
     * Default constructor.
     *
     * Deleted since it does not make sense to have a state machine without any
     * states.
     */
    state_machine() = delete;

    /**
     * Copy constructor.
     *
     * This will create a copy of the given object, however, the copy is treated
     * as a completely new instance of the state machine (the current execution
     * context is not copied).
     *
     * @param[in] o The state machine object to copy.
     */
    state_machine(const state_machine &o)
        : state_machine(o.states, o._hooks,
                        std::make_index_sequence<array_size>{}) {
        ASSERT(_verify_state_pointers(),
               "State pointers did not remap correctly");
    }

    /**
     * Destructor.
     */
    ~state_machine() = default;

    /**
     * Move constructor.
     *
     * This will transfer ownership of the state machine to a different object
     * meaning the current execution context will get copied and the original
     * object's context will be cleared.
     *
     * @param[in] o The state machine object being moved.
     */
    state_machine(state_machine &&o) noexcept
        : state_machine(o.states, o._hooks,
                        std::make_index_sequence<array_size>{}) {

        ASSERT(_verify_state_pointers(),
               "State pointers did not remap correctly");

        this->_current_state =
            _remap_ptr(o._current_state, o.states.data(), this->states.data());
        this->_prev_state =
            _remap_ptr(o._prev_state, o.states.data(), this->states.data());
        this->_executing =
            _remap_ptr(o._executing, o.states.data(), this->states.data());

        ASSERT(_verify_execution_pointers(),
               "State execution pointers did not remap correctly");

        this->_terminate_val = o._terminate_val;
        this->_flags = o._flags;

        o._current_state = nullptr;
        o._prev_state = nullptr;
        o._executing = nullptr;
        o._flags = {};
    }

    /**
     * Assignment operator.
     *
     * Deleted since it does not make sense to assign a state machine to another
     * state machine.
     *
     * @return Deep copy of the state machine.
     */
    state_machine &operator=(const state_machine &) = delete;

    /**
     * Assignment operator.
     *
     * Deleted since it does not make sense to assign a state machine to another
     * state machine.
     *
     * @return Deep copy of the state machine.
     */
    state_machine &operator=(state_machine &&) = delete;

    /**
     * Constructor.
     *
     * @param[in] states_arr The array of states associated with the state
     * machine object.
     * @param[in] instrumentation Instrumentation hooks.
     */
    explicit state_machine(const states_t &states_arr,
                           const instrument_t &instrumentation = instrument_t())
        : state_machine(states_arr, instrumentation,
                        std::make_index_sequence<array_size>{}) {
        _check_states();
    }

    /**
     * Initializes the state machine object for a new run and sets its initial
     * state.
     *
     * @param[in] init_state The initial state ID.
     *
     * @note Using the ID is not recommended for performance critical state
     * machines.
     */
    void set_initial(T init_state);

    /**
     * Initializes the state machine object for a new run and sets its initial
     * state.
     *
     * @param[in] init_state Pointer to the initial state.
     *
     * @warning The pointer must be from the object's @p states attribute.
     * Anything else will result in an assertion or in undefined behavior if
     * assertions are turned off.
     */
    void set_initial(const state_t *init_state);

    /**
     * Initializes the state machine object for a new run and sets its initial
     * state.
     *
     * @param[in] init_state Reference to the initial state.
     *
     * @warning The reference must be from the object's @p states attribute.
     * Anything else will result in an assertion or in undefined behavior if
     * assertions are turned off.
     */
    void set_initial(const state_t &init_state);

    /**
     * Changes a state machines state. This handles exiting the previous state
     * and entering the target state. For HSMs the entry and exit actions of the
     * Least Common Ancestor will not be run.
     *
     * @param[in] next_state The ID of the state to transition to.
     *
     * @note Using the ID is not recommended for large state machines.
     */
    void set_state(T next_state);

    /**
     * Changes a state machines state. This handles exiting the previous state
     * and entering the target state. For HSMs the entry and exit actions of the
     * Least Common Ancestor will not be run.
     *
     * @param[in] next_state Pointer to the state to transition to.
     *
     * @warning The pointer must be from the object's @p states attribute.
     * Anything else will result in an assertion or in undefined behavior if
     * assertions are turned off.
     */
    void set_state(const state_t *next_state);

    /**
     * Changes a state machines state. This handles exiting the previous state
     * and entering the target state. For HSMs the entry and exit actions of the
     * Least Common Ancestor will not be run.
     *
     * @param[in] next_state Reference to the state to transition to.
     *
     * @warning The reference must be from the object's @p states attribute.
     * Anything else will result in an assertion or in undefined behavior if
     * assertions are turned off.
     */
    void set_state(const state_t &next_state);

    /**
     * Terminate the state machine.
     *
     * @param[in] result The termination value of the state machine.
     */
    void set_terminate(const result_t &result);

    /**
     * Terminate the state machine.
     *
     * @param[in] result The termination value of the state machine.
     */
    void set_terminate(result_t &&result);

    /**
     * Runs one iteration of a state machine (including any parent states)
     *
     * @return @p true of the state machine was terminated. @p false otherwise.
     */
    bool run_state();

    /**
     * Get the current leaf state.
     *
     * @return Pointer to the current leaf state.
     *
     * @note This may be a PARENT state if the HSM is malformed (i.e. the
     * initial transitions are not set up correctly).
     */
    const state_t *current_leaf_state() const;

    /**
     * Get the state that is currently executing. This may be a parent state.
     *
     * @return Pointer to the state that is currently executing.
     */
    const state_t *current_executing_state() const;

  private:
    const state_t *_current_state = nullptr;
    const state_t *_prev_state = nullptr;
    const state_t *_executing = nullptr;

    result_t _terminate_val;

    struct flags {
        bool new_state = false;
        bool terminate = true;
        bool is_exit = false;
        bool handled = false;
        bool invoking_action = false;
    };

    flags _flags;

    const instrument_t _hooks;

    void _check_states() const;

    const state_t *_find_state_from_id(const T &id) const;
    void _clear_internal_state();

    void _invoke_action(const state_t *state_, action_type action);
    void _invoke_error(error_code code);
    void _invoke_transition();

    void _invoke_entry(const state_t *state_);
    void _invoke_exit(const state_t *state_);
    bool _invoke_run(const state_t *state_, state_result &rc);

    void _set_initial_hierarchical(const state_t *init_state);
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
bool state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _check_state_pointer_in_states(const state_t *ptr) const {
    if (!ptr) {
        return true;
    }

    const state_t *begin = states.data();
    const state_t *end = states.data() + states.size();

    return std::less_equal<const state_t *>{}(begin, ptr) &&
           std::less<const state_t *>{}(ptr, end);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_verify_state_pointers() const {
    if constexpr (hierarchical) {
        for (const auto &it : states) {
            if (!_check_state_pointer_in_states(it.parent)) {
                return false;
            }
        }
    }

    if constexpr (hierarchical && initial_transition) {
        for (const auto &it : states) {
            if (!_check_state_pointer_in_states(it.initial)) {
                return false;
            }
        }
    }

    return true;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_verify_execution_pointers() const {
    return _check_state_pointer_in_states(_current_state) &&
           _check_state_pointer_in_states(_prev_state) &&
           _check_state_pointer_in_states(_executing);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_initial(T init_state) {
    set_initial(_find_state_from_id(init_state));
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_initial(const state_t *init_state) {
    ASSERT(_check_state_pointer_in_states(init_state),
           "init_state does not point to a valid state. Please use the states "
           "array associated with the object.");

    init_state = _get_initial_transition(init_state);

    _clear_internal_state();
    _current_state = init_state;
    _prev_state = nullptr;

    if constexpr (hierarchical) {
        _set_initial_hierarchical(init_state);
    } else {
        _set_initial_flat();
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_initial(const state_t &init_state) {
    set_initial(&init_state);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_state(T next_state) {
    const state_t *next_state_ = _find_state_from_id(next_state);
    set_state(next_state_);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_state(const state_t *next_state) {
    if (_flags.terminate) {
        return;
    }

    if (!next_state) {
        _invoke_error(ERR_NULL_TRANSITION);
        return;
    }

    if (!_flags.invoking_action) {
        _invoke_error(ERR_BAD_USAGE);
        return;
    }

    ASSERT(_check_state_pointer_in_states(next_state),
           "next_state does not point to a valid state. Please use the states "
           "array associated with the object.");

    if (_flags.is_exit) {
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
                   initial_transition>::set_terminate(const result_t &result) {
    if (!_flags.invoking_action) {
        _invoke_error(ERR_BAD_USAGE);
    }

    _flags.terminate = true;
    _terminate_val = result;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::set_terminate(result_t &&result) {
    if (!_flags.invoking_action) {
        _invoke_error(ERR_BAD_USAGE);
    }

    _flags.terminate = true;
    _terminate_val = std::move(result);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::run_state() {
    if (_flags.terminate) {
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

    return !_flags.terminate;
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
        ASSERT(seen.find(it.id) == seen.end(),
               "All the states in the states array must have unique IDs");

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
                           [id](const state_t &item) { return id == item.id; });

    if (it != states.end()) {
        return &(*it);
    }

    return nullptr;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_clear_internal_state() {
    _flags.is_exit = false;
    _flags.terminate = false;
    _flags.handled = false;
    _flags.new_state = false;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_action(const state_t *state_,
                                                       action_type action) {
    if (_hooks.on_action) {
        _hooks.on_action(*this, *state_, action);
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
                   initial_transition>::_invoke_entry(const state_t *state_) {
    if (state_->entry) {
        _flags.invoking_action = true;
        _invoke_action(state_, ACTION_ENTRY);
        state_->entry(*this);
        _flags.invoking_action = false;
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_exit(const state_t *state_) {
    if (state_->exit) {
        _flags.invoking_action = true;
        _flags.is_exit = true;
        _invoke_action(state_, ACTION_EXIT);
        state_->exit(*this);
        _flags.is_exit = false;
        _flags.invoking_action = false;
    }
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_invoke_run(const state_t *state_,
                                                    state_result &rc) {
    if (state_->run) {
        _flags.invoking_action = true;
        _invoke_action(state_, ACTION_RUN);
        rc = state_->run(*this);
        _flags.invoking_action = false;
        return true;
    }

    return false;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _set_initial_hierarchical(const state_t *init_state) {
    _executing = init_state;
    /* topmost is the root ancestor of init_state, its parent == NULL */
    const state_t *topmost = _get_child_of(init_state, nullptr);

    /* Execute topmost state entry action, since _execute_all_entry_actions()
     * doesn't
     */
    if (topmost->entry) {
        _executing = topmost;
        _invoke_entry(topmost);
        _executing = init_state;
    }

    if (_flags.terminate) {
        /* No need to continue if terminate was set */
        return;
    }

    _execute_all_entry_actions(init_state, topmost);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_set_initial_flat() {
    _invoke_entry(_current_state);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _set_state_hierarchical(const state_t *next_state) {
    const state_t *self = (_executing == next_state) ? next_state : nullptr;
    const state_t *topmost;

    if (_executing != next_state && _executing->parent == next_state->parent) {
        /* Optimize sibling transitions (different states under same parent) */
        topmost = _executing->parent;
    } else if (_is_descendent_of(_executing, next_state)) {
        /* new state is a parent of where we are now*/
        topmost = next_state;
    } else if (_is_descendent_of(next_state, _executing)) {
        /* we are a parent of the new state */
        topmost = _executing;
    } else {
        /* not directly related, find LCA */
        topmost = _get_lca_of(_executing, next_state);
    }

    _flags.is_exit = true;
    _flags.new_state = true;

    /* call all exit actions up to (but not including) the topmost */
    if (_execute_all_exit_actions(topmost)) {
        /* No need to continue if terminate was set in the exit action */
        return;
    }

    if (self != nullptr) {
        _invoke_exit(self);

        if (_flags.terminate) {
            return;
        }
    }

    _flags.is_exit = false;

    next_state = _get_initial_transition(next_state);

    _prev_state = _current_state;
    _current_state = next_state;
    _executing = next_state;

    _invoke_transition();

    if (self != nullptr && self->entry) {
        _executing = self;
        _invoke_entry(self);
        if (_flags.terminate) {
            return;
        }
    }

    _execute_all_entry_actions(next_state, topmost);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _set_state_flat(const state_t *next_state) {
    _invoke_exit(_current_state);

    if (_flags.terminate) {
        return;
    }

    _prev_state = _current_state;
    _current_state = next_state;

    _invoke_transition();

    _invoke_entry(_current_state);
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_run_state_hierarchical() {
    _executing = _current_state;

    state_result rc;
    _invoke_run(_current_state, rc);
    _flags.handled = rc == EVENT_HANDLED;

    _execute_ancestor_run_actions();
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_run_state_flat() {
    state_result rc;
    _invoke_run(_current_state, rc);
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
        if (target_state == state_) {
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
              initial_transition>::_get_child_of(const state_t *states_,
                                                 const state_t *parent) {
    if (hierarchical) {
        const state_t *state_ = states_;

        while (state_ != nullptr) {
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
    for (const state_t *ancestor = src->parent; ancestor != nullptr;
         ancestor = ancestor->parent) {
        /* First common ancestor */
        if (_is_descendent_of(dest, ancestor)) {
            return ancestor;
        }
    }

    return nullptr;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _execute_all_entry_actions(const state_t *new_state,
                               const state_t *topmost) {
    if (new_state == topmost) {
        /* There are no child states, so do nothing */
        return false;
    }

    for (const state_t *to_execute = _get_child_of(new_state, topmost);
         to_execute != nullptr && to_execute != new_state;
         to_execute = _get_child_of(new_state, to_execute)) {
        /* Keep track of the executing entry action in case it calls
         * set_state()
         */
        _executing = to_execute;
        _invoke_entry(to_execute);
        if (_flags.terminate) {
            _executing = _current_state;
            return true;
        }
    }

    _executing = new_state;
    _invoke_entry(new_state);
    if (_flags.terminate) {
        _executing = _current_state;
        return true;
    }

    _executing = _current_state;

    return false;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
void state_machine<T, result_t, array_size, hierarchical,
                   initial_transition>::_execute_ancestor_run_actions() {
    /* Execute all run actions in reverse order */

    /* Return if the current state terminated */
    if (_flags.terminate) {
        return;
    }

    /* The child state either transitioned or handled it. Either way, stop
     * propagating. */
    if (_flags.new_state || _flags.handled) {
        return;
    }

    /* Try to run parent run actions */
    for (const state_t *tmp_state = _current_state->parent;
         tmp_state != nullptr; tmp_state = tmp_state->parent) {
        /* Keep track of where we are in case an ancestor calls set_state()  */
        _executing = tmp_state;

        /* Execute parent run action */
        state_result rc;
        bool run_invoked = _invoke_run(tmp_state, rc);

        _flags.handled = run_invoked && rc == EVENT_HANDLED;

        /* No need to continue if terminate was set */
        if (_flags.terminate) {
            _executing = _current_state;
            return;
        }

        /* This state dealt with it. Stop propagating. */
        if (_flags.new_state || _flags.handled) {
            break;
        }
    }

    /* All done executing the run actions */
    _executing = _current_state;
}

template <typename T, typename result_t, size_t array_size, bool hierarchical,
          bool initial_transition>
bool state_machine<T, result_t, array_size, hierarchical, initial_transition>::
    _execute_all_exit_actions(const state_t *topmost) {
    const state_t *tmp_state = _executing;

    for (const state_t *to_execute = _current_state;
         to_execute != nullptr && to_execute != topmost;
         to_execute = to_execute->parent) {
        _invoke_exit(to_execute);
        if (_flags.terminate) {
            _executing = tmp_state;
            return true;
        }
    }

    _executing = tmp_state;

    return false;
}
} // namespace ares::smf

#endif // ARES_SMF_HPP
