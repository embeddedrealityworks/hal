#include <hal/spi.hpp>

#include <async/just_result_of.hpp>
#include <async/sync_wait.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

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
}
