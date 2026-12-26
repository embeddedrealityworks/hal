// The examples of docs/usage.adoc, on a board made of fakes. The tag comments
// mark what the manual shows.
#include "clock.hpp"

#include <hal/error.hpp>
#include <hal/gpio.hpp>
#include <hal/serial.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>
#include <hal/wait.hpp>

#include <async/incite_on.hpp>
#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/let_value.hpp>
#include <async/schedulers/trigger_manager.hpp>
#include <async/schedulers/trigger_scheduler.hpp>
#include <async/sequence.hpp>
#include <async/start_detached.hpp>
#include <async/then.hpp>
#include <async/variant_sender.hpp>
#include <cib/top.hpp>
#include <conc/concurrency.hpp>

#include <boost/ut.hpp>

#include <cstddef>
#include <span>
#include <utility>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;
using namespace hal::units;

namespace {
struct fake_pin : hal::gpio {
  static inline hal::Level level = hal::Level::low;

  auto write_impl(hal::Level l) const -> void {
    level = l;
  }

  auto driven_impl() const -> hal::Level {
    return level;
  }
};

struct fake_port : hal::serial {
  static inline std::size_t sent = 0;

  auto write_impl(std::span<std::byte const> data) const -> async::sender auto {
    return async::just([data] {
             sent += data.size();
           }) |
           async::incite_on(
             async::trigger_scheduler<"usage_tx", hal::result<>>{}) |
           async::let_value([](hal::result<> outcome) {
             return async::make_variant_sender(
               outcome.has_value(),
               [] {
                 return async::just();
               },
               [=] {
                 return async::just_error(outcome.error());
               });
           });
  }
};

struct board {
  using port_t   = fake_port;
  using button_t = fake_pin;
  static constexpr fake_pin  led{};
  static constexpr fake_port port{};

  constexpr static auto config = cib::config(
    cib::exports<hal::serial_received<port_t>, hal::gpio_changed<button_t>>);
};

int failures = 0;

auto report(hal::Error /*error*/) -> void {
  ++failures;
}

// tag::start[]
auto greet() -> bool {
  return bool{board::port.write("hello\n") | //
              async::then([] {
                board::led.write(hal::Level::high);
              }) |
              async::let_error([](hal::Error error) {
                return async::just_result_of([error] {
                  report(error);
                });
              }) |
              async::start_detached()};
}

// end::start[]

// tag::sequence[]
auto greet_later() -> bool {
  return bool{hal::delay(10 * ms) | //
              async::seq(board::port.write("later\n")) |
              hal::timeout_after(100 * ms) |
              async::let_error([](hal::Error error) {
                return async::just_result_of([error] {
                  report(error); // Error::timeout if it took 100 ms
                });
              }) |
              async::start_detached()};
}

// end::sequence[]

// tag::events[]
struct app {
  static inline std::size_t received = 0;
  static inline bool        pressed  = false;

  constexpr static auto config =
    cib::config(cib::extend<hal::serial_received<board::port_t>>(
                  [](hal::result<std::span<std::byte const>> bytes) {
                    if (bytes) {
                      received += bytes->size();
                    } else {
                      report(bytes.error());
                    }
                  }),
                cib::extend<hal::gpio_changed<board::button_t>>([] {
                  pressed = true;
                }));
};

// end::events[]

// tag::share[]
struct app_lock; // names the critical section

auto take_received() -> std::size_t {
  return conc::call_in_critical_section<app_lock>([] {
    return std::exchange(app::received, 0U);
  });
}

// end::share[]

struct project {
  constexpr static auto config = cib::components<board, app>;
};
} // namespace

auto main() -> int {
  cib::nexus<project> nexus{};
  nexus.init();

  "a write lights the LED when it is out"_test = [] {
    expect(greet());
    expect(board::led.driven_impl() == hal::Level::low);
    async::run_triggers<"usage_tx">(hal::result<>{});
    expect(board::led.driven_impl() == hal::Level::high);
  };

  "the delayed write starts after the delay"_test = [] {
    auto const before = fake_port::sent;
    expect(greet_later());
    pass(5 * ms);
    expect(fake_port::sent == before);
    pass(10 * ms);
    expect(fake_port::sent == before + 6);
    async::run_triggers<"usage_tx">(hal::result<>{});
    expect(failures == 0);
  };

  "a port that never answers is a timeout"_test = [] {
    expect(greet_later());
    pass(200 * ms);
    expect(failures == 1);
  };

  "events reach the application"_test = [] {
    std::byte const bytes[3]{};
    cib::service<hal::serial_received<board::port_t>>(
      hal::result<std::span<std::byte const>>{bytes});
    cib::service<hal::gpio_changed<board::button_t>>();
    expect(app::pressed);
    expect(take_received() == 3U and take_received() == 0U);
  };
}
