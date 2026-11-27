// i2c_base and spi_base on mock buses that record the transfer.
#include <hal/i2c.hpp>
#include <hal/spi.hpp>

#include <async/start_detached.hpp>
#include <async/then.hpp>
#include <boost/ut.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace hal = erworks::hal;
using namespace hal::units;

namespace {
struct record {
  std::uint8_t              addr{};
  std::vector<std::uint8_t> tx;
  std::size_t               rx_size{};
};
record     last;
std::uint8_t reply{};
hal::result<> outcome{};

struct mock_i2c : hal::i2c_base {
  static auto transfer(std::uint8_t addr, std::span<std::uint8_t const> tx,
                       std::span<std::uint8_t> rx, hal::milliseconds)
    -> hal::result<> {
    last = {addr, {tx.begin(), tx.end()}, rx.size()};
    for (auto &b : rx) {
      b = reply;
    }
    return outcome;
  }
};

struct mock_spi : hal::spi_base {
  static auto transfer(std::span<std::uint8_t const> tx,
                       std::span<std::uint8_t> rx, hal::milliseconds)
    -> hal::result<> {
    last = {0, {tx.begin(), tx.end()}, rx.size()};
    return {};
  }
};

// The ISRs are played by the test: begin_write only records.
std::span<std::uint8_t const> begun;
struct irq_i2c : mock_i2c {
  static constexpr auto tx_trigger = stdx::ct_string{"mock_i2c_tx"};
  static void begin_write(std::uint8_t addr, std::span<std::uint8_t const> tx) {
    last.addr = addr;
    begun     = tx;
  }
};

static_assert(hal::i2c_bus<mock_i2c>);
static_assert(not hal::irq_i2c_bus<mock_i2c>);
static_assert(hal::irq_i2c_bus<irq_i2c>);
static_assert(hal::spi_bus<mock_spi>);
} // namespace

auto main() -> int {
  using namespace boost::ut;

  "read_reg sends the register, reads one byte"_test = [] {
    outcome      = {};
    reply        = 0x33;
    auto const v = mock_i2c{}.read_reg(0x48, 0x0F, 10 * ms);
    expect(v.has_value() and *v == 0x33);
    expect(last.addr == 0x48 and last.tx == std::vector<std::uint8_t>{0x0F});
    expect(last.rx_size == 1U);
  };

  "write_reg sends register and value"_test = [] {
    expect(mock_i2c{}.write_reg(0x20, 0x00, 0xFE, 10 * ms).has_value());
    expect(last.tx == std::vector<std::uint8_t>{0x00, 0xFE});
    expect(last.rx_size == 0U);
  };

  "probe only addresses the device"_test = [] {
    expect(mock_i2c{}.probe(0x50, 10 * ms).has_value());
    expect(last.addr == 0x50 and last.tx.empty() and last.rx_size == 0U);
  };

  "errors pass through"_test = [] {
    outcome      = std::unexpected(hal::Error::nack);
    auto const v = mock_i2c{}.read_reg(0x48, 0x0F, 10 * ms);
    expect(not v and v.error() == hal::Error::nack);
    outcome = {};
  };

  "async_write completes from the interrupt"_test = [] {
    std::array<std::uint8_t, 3> const tx{0x40, 1, 2};
    bool                              done = false;
    auto const started = async::start_detached(
      irq_i2c{}.async_write(0x3C, tx) | async::then([&] { done = true; }));
    expect(static_cast<bool>(started));
    expect(last.addr == 0x3C and begun.data() == tx.data() and not done);
    irq_i2c{}.complete_write({});
    expect(done);
  };

  "async_write passes the bus error on"_test = [] {
    std::array<std::uint8_t, 1> const tx{0};
    hal::Error                        got{};
    auto const started = async::start_detached(
      irq_i2c{}.async_write(0x3C, tx) |
      async::upon_error([&](hal::Error e) { got = e; }));
    expect(static_cast<bool>(started));
    irq_i2c{}.complete_write(std::unexpected(hal::Error::nack));
    expect(got == hal::Error::nack);
  };

  "spi read sends nothing, reads all"_test = [] {
    std::array<std::uint8_t, 3> rx{};
    expect(mock_spi{}.read(rx, 10 * ms).has_value());
    expect(last.tx.empty() and last.rx_size == 3U);
  };
}
