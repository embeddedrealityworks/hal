#include "clock.hpp"

#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/schedulers/timer_manager_interface.hpp>
#include <async/start_detached.hpp>
#include <async/then.hpp>

#include <boost/ut.hpp>

#include <cstdint>
#include <limits>
#include <optional>
#include <utility>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;
using namespace hal::units;

static_assert(async::timer_manager<async::generic_timer_manager<test_timer>>);

auto main() -> int {
  "time points compare across the wrap"_test = [] {
    constexpr hal::time_point before{std::numeric_limits<std::uint32_t>::max() *
                                     ms};
    constexpr auto            after = before + 2 * ms;
    static_assert(before < after and not(after < before));
    static_assert(after - before == hal::milliseconds{2 * ms});
  };

  "delay lasts at least its time, across the wrap"_test = [] {
    test_clock::time = (std::numeric_limits<std::uint32_t>::max() - 1) * ms;
    bool done        = false;
    expect(bool{hal::delay(3 * ms) | async::then([&] {
                  done = true;
                }) |
                async::start_detached()});
    pass(3 * ms);
    expect(not done);
    pass(1 * ms);
    expect(done);
    expect(async::timer_mgr::is_idle());
  };

  "delays end in order of time"_test = [] {
    int order = 0;
    expect(bool{hal::delay(5 * ms) | async::then([&] {
                  order = order * 10 + 5;
                }) |
                async::start_detached()});
    expect(bool{hal::delay(2 * ms) | async::then([&] {
                  order = order * 10 + 2;
                }) |
                async::start_detached()});
    pass(10 * ms);
    expect(order == 25);
  };

  "timeout_after stops a slow sender"_test = [] {
    std::optional<hal::Error> error;
    bool                      done = false;
    expect(bool{hal::delay(100 * ms) | async::then([&] {
                  done = true;
                }) |
                hal::timeout_after(10 * ms) |
                async::let_error([&](hal::Error e) {
                  return async::just_result_of([&, e] {
                    error = e;
                  });
                }) |
                async::start_detached()});
    pass(10 * ms);
    expect(error == hal::Error::timeout and not done);
    expect(async::timer_mgr::is_idle());
  };

  "timeout_after leaves a fast sender alone"_test = [] {
    bool done = false;
    expect(bool{hal::delay(1 * ms) | async::then([&] {
                  done = true;
                }) |
                hal::timeout_after(10 * ms) | async::let_error([](hal::Error) {
                  return async::just_result_of([] {});
                }) |
                async::start_detached()});
    pass(5 * ms);
    expect(done and async::timer_mgr::is_idle());
  };

  "a task cancelled as its tick begins does not take the next one along"_test =
    [] {
      struct cancelling_manager {
        test_timer::task_t *victim;

        auto service_task() -> void {
          if (auto *const t = std::exchange(victim, nullptr); t != nullptr) {
            async::injected_timer_manager<>.cancel(
              *t); // an interrupt, just now
          }
          async::injected_timer_manager<>.service_task();
        }
      };

      bool early = false;
      auto first = async::injected_timer_manager<>.create_task([] {});
      auto later = async::injected_timer_manager<>.create_task([&] {
        early = true;
      });
      async::injected_timer_manager<>.run_after(first, 1 * ms);
      async::injected_timer_manager<>.run_after(later, 100 * ms);
      test_clock::time += 1 * ms;
      cancelling_manager manager{&first};
      test_timer::tick(manager);
      expect(not early);
      async::injected_timer_manager<>.cancel(later);
    };
}
