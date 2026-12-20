#include <hal/error.hpp>
#include <hal/gpio.hpp>
#include <hal/spi.hpp>

#include <async/concepts.hpp>
#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/schedulers/trigger_manager.hpp>
#include <async/schedulers/trigger_scheduler.hpp>
#include <async/sequence.hpp>
#include <async/start_detached.hpp>
#include <async/sync_wait.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;

namespace {

/// MOSI wired to MISO.
struct loopback_spi : hal::spi {
  std::size_t clocked = 0;

  auto transfer_impl(std::span<const std::byte> tx, std::span<std::byte> rx)
    -> async::sender auto {
    return async::just_result_of([=, this] {
      clocked = std::max(tx.size(), rx.size());
      std::ranges::fill(rx, hal::defaults::spi_filler);
      std::ranges::copy(tx.first(std::min(tx.size(), rx.size())), rx.begin());
    });
  }
};

struct no_hook : hal::spi {};

static_assert(hal::spi_driver<loopback_spi>);
static_assert(!hal::spi_driver<no_hook>);

/// Logs each level it is driven to: 'L' or 'H'.
struct logging_pin : hal::gpio {
  std::string log;

  auto write_impl(hal::Level level) -> void {
    log += level == hal::Level::low ? 'L' : 'H';
  }

  [[nodiscard]] auto driven_impl() const -> hal::Level {
    return log.ends_with('L') ? hal::Level::low : hal::Level::high;
  }
};

/// A stand-in for a transfer: logs 'T' between the pin's levels.
auto logged_transfer(logging_pin &pin) -> async::sender auto {
  return async::just_result_of([&pin] {
    pin.log += 'T';
  });
}

constexpr std::array data{std::byte{1}, std::byte{2}, std::byte{3}};

} // namespace

auto main() -> int {
  "transfer"_test = [] {
    loopback_spi             bus;
    std::array<std::byte, 3> rx{};
    expect((bus.transfer(data, rx) | async::sync_wait()).has_value());
    expect(rx == data);
  };

  "write passes only tx"_test = [] {
    loopback_spi bus;
    expect((bus.write(data) | async::sync_wait()).has_value());
    expect(bus.clocked == 3);
  };

  "read passes only rx"_test = [] {
    loopback_spi             bus;
    std::array<std::byte, 2> rx{};
    expect((bus.read(rx) | async::sync_wait()).has_value());
    expect(bus.clocked == 2);
    expect(std::ranges::all_of(rx, [](std::byte value) {
      return value == hal::defaults::spi_filler;
    }));
  };

  "chip select surrounds a real transfer"_test = [] {
    loopback_spi             bus;
    logging_pin              pin;
    std::array<std::byte, 3> rx{};
    const auto sender = hal::with_chip_select(pin, bus.transfer(data, rx));
    expect(pin.log.empty());
    expect((sender | async::sync_wait()).has_value());
    expect(rx == data);
    expect(pin.log == "LH");
  };

  "chip select stays low across a sequence"_test = [] {
    logging_pin pin;
    expect((hal::with_chip_select(pin, logged_transfer(pin) |
                                         async::seq(logged_transfer(pin))) |
            async::sync_wait())
             .has_value());
    expect(pin.log == "LTTH");
  };

  "chip select is released on an error"_test = [] {
    logging_pin               pin;
    std::optional<hal::Error> seen;
    const auto                done =
      hal::with_chip_select(pin, async::just_error(hal::Error::bus)) |
      async::let_error([&seen](hal::Error error) {
        return async::just_result_of([&seen, error] {
          seen = error;
        });
      }) |
      async::sync_wait();
    expect(done.has_value());
    expect(seen == hal::Error::bus);
    expect(pin.log == "LH");
  };

  "chip select waits for the interrupt"_test = [] {
    logging_pin pin;
    const auto  started =
      hal::with_chip_select(pin,
                            async::trigger_scheduler<"spi_done">{}.schedule()) |
      async::start_detached();
    expect(static_cast<bool>(started));
    expect(pin.log == "L");
    async::run_triggers<"spi_done">();
    expect(pin.log == "LH");
  };

  "chip select is released when cancelled"_test = [] {
    logging_pin pin;
    auto        started = hal::with_chip_select(
                            pin, async::trigger_scheduler<"spi_never">{}.schedule()) |
                          async::start_detached();
    expect(static_cast<bool>(started));
    expect(pin.log == "L");
    async::cancel_triggers<"spi_never">();
    expect(pin.log == "LH");
  };
}
