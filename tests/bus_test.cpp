// i2c_base and spi_base on mock buses that record the transfer.
#include <hal/i2c.hpp>
#include <hal/spi.hpp>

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

static_assert(hal::i2c_bus<mock_i2c>);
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

  "spi read sends nothing, reads all"_test = [] {
    std::array<std::uint8_t, 3> rx{};
    expect(mock_spi{}.read(rx, 10 * ms).has_value());
    expect(last.tx.empty() and last.rx_size == 3U);
  };
}
