#pragma once

/// @defgroup time Time
/// Time interface: a platform clock gives now(), a monotonic millisecond count
/// that wraps (uint32_t: about 49 days), and gets delay() and deadline() from
/// clock_base.
///
/// @code
/// struct clock : hal::clock_base {      // stm32hal: SysTick
///   static auto now() -> hal::milliseconds;
/// };
/// hal::clock{}.delay(500 * ms);        // using namespace hal::units
/// auto const expired = hal::clock{}.deadline(10 * ms);
/// while (not ready()) { if (expired()) return
/// std::unexpected(hal::Error::timeout); }
/// @endcode
///
/// Operations that return senders wait without blocking. `delay` completes
/// after a while, and `timeout_after` limits any sender:
/// @code
/// radio.receive(buffer) | hal::timeout_after(500 * ms) |
/// async::start_detached();
/// @endcode
/// Both need the platform's timer: it derives one from `tick_timer` and injects
/// it as `async::injected_timer_manager<>`.
#include <hal/error.hpp>
#include <hal/units.hpp>

#include <async/schedulers/time_scheduler.hpp>
#include <async/schedulers/timer_manager_interface.hpp>
#include <async/timeout_after.hpp>

#include <mp-units/systems/si.h>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup time
/// @{

/// A duration or time point in whole milliseconds (uint32_t: wraps after
/// about 49 days). Every timeout in the hal is one.
using milliseconds =
  mp_units::quantity<mp_units::si::milli<mp_units::si::second>, std::uint32_t>;

/// A platform clock: `now()` gives a monotonic millisecond count.
/// @tparam T the clock type.
template <typename T>
concept monotonic_clock = requires(T const &c) {
  { c.now() } -> std::same_as<milliseconds>;
};

/// Adds deadline() and delay() to a platform clock (a monotonic_clock that
/// derives from it).
struct clock_base {
  /// A callable that turns true once d has passed. Unsigned subtraction keeps
  /// the elapsed time right across the wrap.
  /// @param self the platform object (deducing this).
  /// @param d how long from now.
  /// @return a callable `bool()`: true once d has passed.
  [[nodiscard]] auto deadline(this monotonic_clock auto const &self,
                              milliseconds                     d) {
    return [clk = self, start = self.now(), d] {
      return clk.now() - start >= d;
    };
  }

  /// Busy-waits until d has passed.
  /// @param self the platform object (deducing this).
  /// @param d how long.
  void delay(this monotonic_clock auto const &self, milliseconds d) {
    auto const expired = self.deadline(d);
    while (not expired()) {}
  }
};

/// A moment on a millisecond clock. Moments less than 2^31 ms (24 days) apart
/// compare correctly across the wrap.
struct time_point {
  milliseconds count{}; ///< As `now()` gives it.

  friend constexpr auto operator==(time_point const &, time_point const &)
    -> bool = default;

  friend constexpr auto operator<(time_point const &a, time_point const &b)
    -> bool {
    return static_cast<std::int32_t>((a - b).numerical_value_in(
             mp_units::si::milli<mp_units::si::second>)) < 0;
  }

  friend constexpr auto operator-(time_point const &a, time_point const &b)
    -> milliseconds {
    return a.count - b.count;
  }

  friend constexpr auto operator+(time_point const &a, milliseconds d)
    -> time_point {
    return {a.count + d};
  }
};

/// The hal of an `async::generic_timer_manager` on a clock with a periodic
/// tick: the platform calls `tick(manager)` from the tick's interrupt.
/// @tparam Clock the platform clock.
template <monotonic_clock Clock>
struct tick_timer {
  using time_point_t = time_point;
  using task_t       = async::timer_task<time_point>;

  static auto now() -> time_point_t {
    return {Clock{}.now()};
  }

  static auto enable() -> void {
    armed = true;
  }

  static auto disable() -> void {
    armed = false;
  }

  static auto set_event_time(time_point_t t) -> void {
    next = t;
  }

  /// True once the first waiting task is due.
  [[nodiscard]] static auto due() -> bool {
    return armed and not(now() < next);
  }

  /// Runs every task that is due.
  static auto tick(auto &manager) -> void {
    while (due()) {
      manager.service_task();
    }
  }

private:
  // Written under the manager's lock, read by the tick.
  static inline bool volatile armed = false;
  static inline time_point next{};
};

/// Completes once at least d has passed.
// Not `auto`: deducing it would need the platform's timer before a driver
// template is instantiated.
template <typename Domain = async::timer_mgr::default_domain>
[[nodiscard]] auto delay(milliseconds d)
  -> decltype(async::time_scheduler_factory<Domain>(d).schedule()) {
  // The current tick is already partly over.
  constexpr milliseconds tick = 1 * mp_units::si::milli<mp_units::si::second>;
  return async::time_scheduler_factory<Domain>(d + tick).schedule();
}

/// Stops a sender that has not completed after d and fails with
/// `Error::timeout`: `sender | hal::timeout_after(d)`.
[[nodiscard]] inline auto timeout_after(milliseconds d) {
  return async::timeout_after(d, Error::timeout);
}

/// @}
} // namespace erworks::hal

/// @cond INTERNAL
template <>
struct async::timer_mgr::time_point_for<erworks::hal::milliseconds> {
  using type = erworks::hal::time_point;
};

/// @endcond
