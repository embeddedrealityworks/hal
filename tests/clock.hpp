#pragma once
// A clock that the test moves, and the platform timer on it.
#include <hal/time.hpp>

#include <async/schedulers/timer_manager.hpp>

struct test_clock : erworks::hal::clock_base {
  static inline erworks::hal::milliseconds time{};

  [[nodiscard]] static auto now() -> erworks::hal::milliseconds {
    return time;
  }
};

using test_timer = erworks::hal::tick_timer<test_clock>;

template <>
inline auto async::injected_timer_manager<> =
  async::generic_timer_manager<test_timer>{};

/// Lets d pass, one tick at a time.
inline auto pass(erworks::hal::milliseconds d) -> void {
  constexpr auto tick = 1 * mp_units::si::milli<mp_units::si::second>;
  for (auto const end = test_clock::time + d; test_clock::time != end;) {
    test_clock::time += tick;
    test_timer::tick(async::injected_timer_manager<>);
  }
}
