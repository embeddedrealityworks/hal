#include <hal/serial.hpp>

#include <async/incite_on.hpp>
#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/let_value.hpp>
#include <async/schedulers/trigger_manager.hpp>
#include <async/schedulers/trigger_scheduler.hpp>
#include <async/start_detached.hpp>
#include <async/then.hpp>
#include <async/variant_sender.hpp>
#include <cib/top.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string_view>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;

namespace {

constexpr std::string_view greeting = "hello";

/// Completes a write when the test runs the "serial_tx" trigger.
struct fake_serial : hal::serial {
  std::span<const std::byte> sent;

  auto write_impl(std::span<const std::byte> data) -> async::sender auto {
    return async::just([this, data] {
             sent = data;
           }) |
           async::incite_on(
             async::trigger_scheduler<"serial_tx", hal::result<>>{}) |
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

struct no_hook : hal::serial {};

static_assert(hal::serial_driver<fake_serial>);
static_assert(!hal::serial_driver<no_hook>);

using received = hal::serial_received<fake_serial>;

struct serial_component {
  constexpr static auto config = cib::config(cib::exports<received>);
};

struct application {
  static inline std::size_t               bytes = 0;
  static inline std::optional<hal::Error> error;

  constexpr static auto config = cib::config(
    cib::extend<received>([](hal::result<std::span<const std::byte>> data) {
      if (data) {
        bytes += data->size();
      } else {
        error = data.error();
      }
    }));
};

struct project {
  constexpr static auto config = cib::components<serial_component, application>;
};

struct outcome {
  bool                      done = false;
  std::optional<hal::Error> error;
};

auto start_write(fake_serial &port, outcome &out) -> bool {
  const auto started = port.write(greeting) | async::then([&out] {
                         out.done = true;
                       }) |
                       async::let_error([&out](hal::Error error) {
                         return async::just_result_of([&out, error] {
                           out.error = error;
                         });
                       }) |
                       async::start_detached();
  return static_cast<bool>(started);
}

} // namespace

auto main() -> int {
  "write completes from the interrupt"_test = [] {
    fake_serial port;
    outcome     out;
    expect(start_write(port, out));
    expect(std::ranges::equal(port.sent, std::as_bytes(std::span{greeting})));
    expect(!out.done);
    async::run_triggers<"serial_tx">(hal::result<>{});
    expect(out.done);
    expect(!out.error.has_value());
  };

  "write reports an error"_test = [] {
    fake_serial port;
    outcome     out;
    expect(start_write(port, out));
    async::run_triggers<"serial_tx">(
      hal::result<>{std::unexpected{hal::Error::bus}});
    expect(!out.done);
    expect(out.error == hal::Error::bus);
  };

  "received bytes and errors reach the application"_test = [] {
    const cib::nexus<project> nexus{};
    nexus.init();
    const std::array<std::byte, 3> data{};
    cib::service<received>(std::span{data});
    expect(application::bytes == 3);
    expect(!application::error.has_value());
    cib::service<received>(std::unexpected{hal::Error::overrun});
    expect(application::bytes == 3);
    expect(application::error == hal::Error::overrun);
  };
}
