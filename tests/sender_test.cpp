#include "clock.hpp"

#include <hal/error.hpp>
#include <hal/sender.hpp>
#include <hal/units.hpp>
#include <hal/wait.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>
#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/start_detached.hpp>
#include <async/sync_wait.hpp>
#include <async/then.hpp>

#include <boost/ut.hpp>

#include <chrono>
#include <expected>
#include <optional>
#include <stop_token>
#include <thread>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;
using namespace hal::units;

static_assert(async::sender_of<decltype(hal::from_result(hal::result<int>{})),
                               async::set_value_t(int)>);

namespace {

/// The error s fails with, if any.
auto error_of(async::sender auto s) -> std::optional<hal::Error> {
  std::optional<hal::Error> error;
  static_cast<void>(std::move(s) | async::let_error([&](hal::Error e) {
                      return async::just_result_of([&, e] {
                        error = e;
                      });
                    }) |
                    async::sync_wait());
  return error;
}

} // namespace

auto main() -> int {
  "from_result"_test = [] {
    int value = 0;
    expect(not error_of(hal::from_result(hal::result<int>{7}) |
                        async::then([&](int v) {
                          value = v;
                        })));
    expect(value == 7);
    expect(error_of(hal::from_result(hal::result<>{
             std::unexpected(hal::Error::crc)})) == hal::Error::crc);
  };

  "result_of runs when started"_test = [] {
    int  calls = 0;
    auto s     = hal::result_of([&] -> hal::result<> {
      ++calls;
      return std::unexpected(hal::Error::bus);
    });
    expect(calls == 0);
    expect(error_of(s) == hal::Error::bus);
    expect(calls == 1);
  };

  "check"_test = [] {
    expect(not error_of(hal::check(true, hal::Error::denied)));
    expect(error_of(hal::check(false, hal::Error::denied)) ==
           hal::Error::denied);
  };

  "poll_until pauses between reads"_test = [] {
    int  reads = 0;
    bool done  = false;
    expect(bool{hal::poll_until(
                  async::just_result_of([&] {
                    return ++reads;
                  }),
                  [](int n) {
                    return n == 3;
                  },
                  1 * ms) |
                async::then([&] {
                  done = true;
                }) |
                async::start_detached()});
    expect(reads == 1 and not done);
    pass(2 * ms);
    expect(reads == 2 and not done);
    pass(2 * ms);
    expect(reads == 3 and done);
  };

  "with_cleanup passes the outcome on after the cleanup"_test = [] {
    int        cleanups = 0;
    int        value    = 0;
    auto const cleanup  = async::just_result_of([&] {
      ++cleanups;
    });
    expect(not error_of(hal::with_cleanup(async::just(7), cleanup) |
                        async::then([&](int v) {
                          value = v;
                        })));
    expect(value == 7 and cleanups == 1);
    expect(error_of(hal::with_cleanup(hal::check(false, hal::Error::crc),
                                      cleanup)) == hal::Error::crc);
    expect(cleanups == 2);
  };

  "with_cleanup: a failing cleanup runs once"_test = [] {
    int        cleanups = 0;
    auto const cleanup  = hal::result_of([&] -> hal::result<> {
      ++cleanups;
      return std::unexpected(hal::Error::bus);
    });
    expect(error_of(hal::with_cleanup(async::just(), cleanup)) ==
           hal::Error::bus);
    expect(cleanups == 1);
  };

  "with_cleanup: a timeout does not stop the cleanup"_test = [] {
    std::optional<hal::Error> error;
    bool                      cleaned = false;
    expect(bool{hal::with_cleanup(hal::delay(100 * ms),
                                  hal::delay(5 * ms) | async::then([&] {
                                    cleaned = true;
                                  })) |
                hal::timeout_after(10 * ms) |
                async::let_error([&](hal::Error e) {
                  return async::just_result_of([&, e] {
                    error = e;
                  });
                }) |
                async::start_detached()});
    pass(12 * ms);
    expect(not cleaned and not error);
    pass(10 * ms);
    expect(cleaned and error == hal::Error::timeout);
  };

  "sealed senders in a chain: values, errors and a timeout"_test = [] {
    int        value = 0;
    auto const seven = hal::sealed(async::just(7));
    auto const one   = hal::sealed(hal::delay(1 * ms));
    expect(not error_of(seven | async::seq(seven) | async::then([&](int v) {
                          value = v;
                        }) |
                        async::seq(hal::sealed(async::just()))));
    expect(value == 7);
    expect(error_of(seven | async::seq(hal::sealed(hal::check(
                              false, hal::Error::crc)))) == hal::Error::crc);

    std::optional<hal::Error> error;
    expect(bool{one | async::seq(hal::sealed(hal::delay(100 * ms))) |
                hal::timeout_after(10 * ms) |
                async::let_error([&](hal::Error e) {
                  return async::just_result_of([&, e] {
                    error = e;
                  });
                }) |
                async::start_detached()});
    pass(20 * ms);
    expect(error == hal::Error::timeout);
  };

  "a loop over a sealed sender does not recurse"_test = [] {
    int n = 0;
    expect(not error_of(hal::sealed(async::just_result_of([&] {
                          return ++n;
                        })) |
                        async::repeat_until([](int v) {
                          return v == 1'000'000;
                        }) |
                        async::then([](int) {})));
    expect(n == 1'000'000);
  };

  "repeat_while: no step without work, a step's error ends it"_test = [] {
    int        steps = 0;
    auto const count = [&](int from, int fail_at) {
      return hal::wait(hal::repeat_while(
                         from,
                         [](int left) {
                           return left > 0;
                         },
                         [&steps, fail_at](int &left) {
                           ++steps;
                           return hal::check(--left != fail_at,
                                             hal::Error::crc);
                         }),
                       1 * ms);
    };
    expect(count(0, -1).has_value() and steps == 0);
    expect(count(3, -1).has_value() and steps == 3);
    expect(count(3, 1).error() == hal::Error::crc and steps == 5);
  };

  "wait returns the value, the error or a timeout"_test = [] {
    expect(hal::wait(async::just(7), 1 * ms) == hal::result<int>{7});
    expect(hal::wait(async::just(), 1 * ms).has_value());
    expect(hal::wait(hal::check(false, hal::Error::crc), 1 * ms).error() ==
           hal::Error::crc);
    // The clock moves while it waits, as from an interrupt.
    std::jthread const ticks{[](std::stop_token stop) {
      while (not stop.stop_requested()) {
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
        pass(1 * ms);
      }
    }};
    expect(hal::wait(hal::delay(1000 * ms), 5 * ms).error() ==
           hal::Error::timeout);
  };
}
