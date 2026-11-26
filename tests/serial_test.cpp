// serial_base write/read on a mock port and a mock clock (1 ms per now()).
#include <hal/serial.hpp>

#include <async/start_detached.hpp>
#include <async/then.hpp>
#include <boost/ut.hpp>

#include <array>

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>

namespace hal = erworks::hal;
using namespace hal::units;

namespace {
std::uint32_t mock_ms{};

struct mock_clock : hal::clock_base {
  static auto now() -> hal::milliseconds { return mock_ms++ * ms; }
};

std::string                         sent;
int                                 busy_puts{}; // try_put fails this often first
bool                                done{true};
std::deque<hal::result<std::uint8_t>> line;    // what try_get will see

struct mock_port : hal::serial_base<mock_clock> {
  static auto try_put(std::uint8_t b) -> bool {
    if (busy_puts > 0) {
      --busy_puts;
      return false;
    }
    sent.push_back(static_cast<char>(b));
    return true;
  }
  static auto flushed() -> bool { return done; }
  static auto try_get() -> hal::result<std::optional<std::uint8_t>> {
    if (line.empty()) {
      return std::nullopt;
    }
    auto const r = line.front();
    line.pop_front();
    if (not r) {
      return std::unexpected(r.error());
    }
    return *r;
  }
};

static_assert(hal::serial_port<mock_port>);

// A port with a transmit interrupt: the test plays the ISR.
bool tx_irq_on{};

struct irq_port : mock_port {
  static constexpr auto tx_trigger = stdx::ct_string{"mock_tx"};
  static void           tx_irq(bool on) { tx_irq_on = on; }
};

static_assert(hal::irq_serial_port<irq_port>);
static_assert(not hal::irq_serial_port<mock_port>);
} // namespace

auto main() -> int {
  using namespace boost::ut;

  "write sends every char"_test = [] {
    sent.clear();
    busy_puts = 3;
    done      = true;
    expect(mock_port{}.write(std::string_view{"tick\r\n"}, 10 * ms).has_value());
    expect(sent == "tick\r\n");
  };

  "write times out when TX stays full"_test = [] {
    sent.clear();
    busy_puts = 1000;
    auto const r = mock_port{}.write(std::string_view{"x"}, 5 * ms);
    expect(not r and r.error() == hal::Error::timeout);
    expect(sent.empty());
    busy_puts = 0;
  };

  "write times out when the last byte never leaves"_test = [] {
    done         = false;
    auto const r = mock_port{}.write(std::string_view{"x"}, 5 * ms);
    expect(not r and r.error() == hal::Error::timeout);
    done = true;
  };

  "read fills the buffer"_test = [] {
    line = {std::uint8_t{'o'}, std::uint8_t{'k'}};
    std::array<std::uint8_t, 2> rx{};
    expect(mock_port{}.read(rx, 10 * ms).has_value());
    expect(rx[0] == 'o' and rx[1] == 'k');
  };

  "read times out on a quiet line"_test = [] {
    line.clear();
    std::array<std::uint8_t, 1> rx{};
    auto const r = mock_port{}.read(rx, 5 * ms);
    expect(not r and r.error() == hal::Error::timeout);
  };

  "read stops at a line error"_test = [] {
    line = {std::uint8_t{'a'}, std::unexpected(hal::Error::overrun)};
    std::array<std::uint8_t, 2> rx{};
    auto const r = mock_port{}.read(rx, 10 * ms);
    expect(not r and r.error() == hal::Error::overrun);
    expect(rx[0] == 'a');
  };

  "async_write completes from the interrupt"_test = [] {
    sent.clear();
    busy_puts                       = 1; // first IRQ finds TX full
    bool                       done = false;
    std::array<std::uint8_t, 2> const tx{'h', 'i'};
    auto const started = async::start_detached(
      irq_port{}.async_write(tx) | async::then([&] { done = true; }));
    expect(started and tx_irq_on);
    int irqs = 0;
    while (tx_irq_on and irqs < 10) {
      irq_port{}.on_tx_irq();
      ++irqs;
    }
    expect(done);
    expect(sent == "hi");
    expect(irqs == 4_i); // busy, 'h', 'i', end
  };
}
