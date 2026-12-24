#pragma once

/// @defgroup sender Senders
/// Small pieces for writing drivers whose operations return senders: a
/// `hal::result` as a sender, a check that fails with an Error, and a wait that
/// polls a device.
///
/// @code
/// return hal::check(address < size, hal::Error::denied) |
///        async::let_value([=] { return bus.write(device, bytes); }) |
///        async::seq(hal::poll_until(bus.read_register(device, status),
///        is_idle));
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <async/completes_synchronously.hpp>
#include <async/completion_tags.hpp>
#include <async/concepts.hpp>
#include <async/connect.hpp>
#include <async/debug_context.hpp>
#include <async/env.hpp>
#include <async/get_completion_signatures.hpp>
#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/let_stopped.hpp>
#include <async/let_value.hpp>
#include <async/repeat.hpp>
#include <async/sequence.hpp>
#include <async/start.hpp>
#include <async/stop_token.hpp>
#include <async/then.hpp>
#include <async/variant_sender.hpp>
#include <stdx/ct_string.hpp>
#include <stdx/type_traits.hpp>

#include <concepts>
#include <type_traits>
#include <utility>

namespace erworks::hal {
/// @addtogroup sender
/// @{

/// Completes with the value of r, or fails with its Error.
template <typename T>
[[nodiscard]] auto from_result(result<T> r) -> async::sender auto {
  auto const ok    = r.has_value();
  auto const error = ok ? Error{} : r.error();
  if constexpr (std::is_void_v<T>) {
    return async::make_variant_sender(
      ok,
      [] {
        return async::just();
      },
      [error] {
        return async::just_error(error);
      });
  } else {
    return async::make_variant_sender(
      ok,
      [&r] {
        return async::just(*std::move(r));
      },
      [error] {
        return async::just_error(error);
      });
  }
}

/// Calls f when started and completes with the `hal::result` it returns. For
/// operations that finish at once.
[[nodiscard]] auto result_of(std::invocable auto f) -> async::sender auto {
  return async::just_result_of(std::move(f)) |
         async::let_value([]<typename T>(result<T> const &r) {
           return from_result(r);
         });
}

/// Completes if ok, else fails with error.
[[nodiscard]] inline auto check(bool ok, Error error) -> async::sender auto {
  return from_result(ok ? result<>{} : result<>{std::unexpected(error)});
}

/// @cond INTERNAL
namespace detail {
  // Where a sealed operation reports its outcome: one function per signature.
  template <typename Sink, typename Sig>
  struct completion;

  template <typename Sink, typename Tag, typename... A>
  struct completion<Sink, Tag(A...)> {
    void (*function)(Sink &, A &&...);

    void operator()(Sink &sink, Tag, A &&...a) const {
      function(sink, std::forward<A>(a)...);
    }
  };

  template <typename Sink, typename Sigs>
  struct completions;

  template <typename Sink, typename... Sigs>
  struct completions<Sink, async::completion_signatures<Sigs...>> :
    completion<Sink, Sigs>... {
    using completion<Sink, Sigs>::operator()...;
  };

  template <typename Token>
  using sealed_env = async::prop<async::get_stop_token_t, Token>;

  // The part of the operation that S's receiver knows: nothing of the
  // receiver outside.
  template <typename S, typename Token>
  struct sealed_sink {
    using signatures = async::completion_signatures_of_t<S, sealed_env<Token>>;
    completions<sealed_sink, signatures> const *complete{};
    [[no_unique_address]] Token                 token{};
  };

  template <typename S, typename Token>
  struct sealed_receiver {
    using is_receiver = void;
    sealed_sink<S, Token> *sink;

    void set_value(auto &&...v) const {
      (*sink->complete)(*sink, async::set_value_t{},
                        std::forward<decltype(v)>(v)...);
    }

    void set_error(auto &&e) const {
      (*sink->complete)(*sink, async::set_error_t{},
                        std::forward<decltype(e)>(e));
    }

    void set_stopped() const {
      // async::repeat names this also where nothing can stop it.
      if constexpr (std::invocable<decltype(*sink->complete),
                                   sealed_sink<S, Token> &,
                                   async::set_stopped_t>) {
        (*sink->complete)(*sink, async::set_stopped_t{});
      }
    }

    [[nodiscard]] auto query(async::get_env_t) const -> sealed_env<Token> {
      return {{}, sink->token};
    }
  };

  template <typename S, typename Token, typename Rcvr>
  struct sealed_operation : sealed_sink<S, Token> {
    using sink  = sealed_sink<S, Token>;
    using inner = async::connect_result_t<S, sealed_receiver<S, Token>>;

    template <typename Sender>
    sealed_operation(Sender &&s, Rcvr r) :
      rcvr{std::move(r)},
      operation{async::connect(std::forward<Sender>(s),
                               sealed_receiver<S, Token>{this})} {}

    sealed_operation(sealed_operation &&) = delete;

    void start() & {
      // Not in the constructor: a chain connects its parts while the type of
      // the receiver is still incomplete.
      this->complete = &table<typename sink::signatures>;
      if constexpr (not async::unstoppable_token<Token>) {
        this->token = async::get_stop_token(async::get_env(rcvr));
      }
      async::start(operation);
    }

    // Lets a loop over s run as a loop instead of recursing.
    [[nodiscard]] static constexpr auto query(async::get_env_t) {
      return async::prop{async::completes_synchronously_t{},
                         std::bool_constant<async::synchronous<inner>>{}};
    }

  private:
    template <typename Tag, typename... A>
    static constexpr auto forward_to_receiver(Tag (*)(A...))
      -> completion<sink, Tag(A...)> {
      return {[](sink &s, A &&...a) {
        Tag{}(std::move(static_cast<sealed_operation &>(s).rcvr),
              std::forward<A>(a)...);
      }};
    }

    // A template, so that it is made when this class is complete.
    template <typename Sigs>
    static constexpr auto table = nullptr;
    template <typename... Sigs>
    static constexpr auto table<async::completion_signatures<Sigs...>> =
      completions<sink, async::completion_signatures<Sigs...>>{
        forward_to_receiver(static_cast<Sigs *>(nullptr))...};

    [[no_unique_address]] Rcvr rcvr;
    inner                      operation;
  };

  struct sealed_t; // names the operation for async's debug signals

  template <typename S, bool Stoppable>
  struct sealed_sender {
    using is_sender = void;
    [[no_unique_address]] S s;

    // Nothing else of the environment gets in.
    template <typename Env>
    using token = std::conditional_t<
      Stoppable and not async::unstoppable_token<async::stop_token_of_t<Env>>,
      async::inplace_stop_token,
      async::never_stop_token>;
    template <typename R>
    using operation =
      sealed_operation<S, token<async::env_of_t<R>>, std::remove_cvref_t<R>>;

    template <typename Env>
    [[nodiscard]] static constexpr auto
      get_completion_signatures(Env const &) noexcept ->
      typename sealed_sink<S, token<Env>>::signatures {
      return {};
    }

    template <async::receiver R>
    [[nodiscard]] auto connect(R &&r) && -> operation<R> {
      return {std::move(s), std::forward<R>(r)};
    }

    template <async::receiver R>
    requires async::
      multishot_sender<S, sealed_receiver<S, token<async::env_of_t<R>>>>
      [[nodiscard]] auto connect(R &&r) const & -> operation<R> {
      return {s, std::forward<R>(r)};
    }
  };
} // namespace detail

/// @endcond

/// s behind a fixed receiver type, so that the compiler builds it once and not
/// again for every chain it is part of. Put it around an operation that is
/// itself a long chain: without it, compile time and memory multiply with each
/// level of nesting. It costs an indirect call when s completes. Of the
/// receiver's environment, only the stop token reaches s.
template <async::sender S>
[[nodiscard]] auto sealed(S s) -> async::sender auto {
  return detail::sealed_sender<S, true>{std::move(s)};
}

/// Runs cleanup after s, whether s completes, fails or is stopped, and then
/// passes on the outcome of s. A stop request does not reach the cleanup, so
/// it can put a device in a safe state after a timeout. If the cleanup fails,
/// its Error is the outcome.
/// @param cleanup a sender that completes without a value and can be started
/// more than once.
template <async::sender S, async::sender Cleanup>
[[nodiscard]] auto with_cleanup(S s, Cleanup cleanup) -> async::sender auto {
  auto const after = detail::sealed_sender<Cleanup, false>{std::move(cleanup)};
  // The value comes last: a failing cleanup must not run a second one.
  return sealed(sealed(std::move(s)) | async::let_error([after](Error e) {
                  return after | async::seq(async::just_error(e));
                }) |
                async::let_stopped([after] {
                  return after | async::seq(async::just_stopped());
                }) |
                async::let_value([after](auto const &...v) {
                  return after | async::seq(async::just(v...));
                }));
}

/// How long `poll_until` pauses between two reads of a slow device.
inline constexpr milliseconds default_poll_interval =
  1 * mp_units::si::milli<mp_units::si::second>;

/// Repeats read until done(its value) is true, pausing in between so that other
/// work runs. Waits for as long as it takes: bound it with `timeout_after`.
/// @param read a sender that can be started more than once.
/// @param done a predicate on what read completes with.
/// @param interval the pause after a read that was not the last.
template <async::sender S, typename Done>
[[nodiscard]] auto
  poll_until(S read, Done done, milliseconds interval = default_poll_interval)
    -> async::sender auto {
  return sealed(sealed(std::move(read)) |
                async::let_value([done, interval](auto const &...v) {
                  bool const finished = done(v...);
                  return async::make_variant_sender(
                           finished,
                           [] {
                             return async::just();
                           },
                           [interval] {
                             return delay(interval);
                           }) |
                         async::then([finished] {
                           return finished;
                         });
                }) |
                async::repeat_until([](bool finished) {
                  return finished;
                }) |
                async::then([](bool) {}));
}

/// Runs step(state), a sender, again and again while more(state).
/// @param state kept until the end: step may refer to it.
template <typename State>
[[nodiscard]] auto repeat_while(State state, auto more, auto step)
  -> async::sender auto {
  return sealed(async::just(std::move(state)) |
                async::let_value([more, step](State &s) {
                  return async::make_optional_sender(more(s), [&s, more, step] {
                    return async::just() | async::let_value([&s, step] {
                             return step(s);
                           }) |
                           async::repeat_until([&s, more] {
                             return not more(s);
                           });
                  });
                }));
}

/// @}
} // namespace erworks::hal

/// @cond INTERNAL
template <typename S, typename Token, typename Rcvr>
struct async::debug::context_for<
  erworks::hal::detail::sealed_operation<S, Token, Rcvr>> {
  using tag  = erworks::hal::detail::sealed_t;
  using type = erworks::hal::detail::sealed_operation<S, Token, Rcvr>;
  constexpr static auto name = stdx::ct_string{"sealed"};
  using children =
    stdx::type_list<async::debug::erased_context_for<typename type::inner>>;
};

/// @endcond
