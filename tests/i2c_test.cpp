#include <hal/i2c.hpp>

#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/let_value.hpp>
#include <async/sync_wait.hpp>
#include <async/then.hpp>
#include <async/variant_sender.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;

namespace {

constexpr std::uint8_t present = 0x48;
constexpr std::byte    answer{42};
constexpr std::uint8_t absent = 0x49;

/// A bus with one device: a register pointer and four registers.
struct fake_i2c : hal::i2c {
  std::array<std::byte, 4> registers{};
  std::size_t              pointer = 0;

  auto transfer_impl(std::uint8_t               address,
                     std::span<const std::byte> tx,
                     std::span<std::byte>       rx) -> async::sender auto {
    return async::just_result_of([=, this] {
             return run(address, tx, rx);
           }) |
           async::let_value([](bool acknowledged) {
             return async::make_variant_sender(
               acknowledged,
               [] {
                 return async::just();
               },
               [] {
                 return async::just_error(hal::Error::nack);
               });
           });
  }

private:
  auto run(std::uint8_t               address,
           std::span<const std::byte> tx,
           std::span<std::byte>       rx) -> bool {
    if (address != present) {
      return false;
    }
    if (!tx.empty()) {
      pointer = std::to_integer<std::size_t>(tx.front());
      std::ranges::copy(tx.subspan(1), registers.begin() + pointer);
    }
    std::ranges::copy(std::span{registers}.subspan(pointer, rx.size()),
                      rx.begin());
    return true;
  }
};

struct no_hook : hal::i2c {};

static_assert(hal::i2c_driver<fake_i2c>);
static_assert(!hal::i2c_driver<no_hook>);

/// The error a sender ends with, if any.
auto error_of(async::sender auto &&sender) -> std::optional<hal::Error> {
  std::optional<hal::Error> seen;
  auto                      done = sender | async::then([](auto &&...) {}) |
                                   async::let_error([&seen](hal::Error error) {
                return async::just_result_of([&seen, error] {
                  seen = error;
                });
                                   }) |
                                   async::sync_wait();
  expect(done.has_value());
  return seen;
}

} // namespace

auto main() -> int {
  "write, read and write_read"_test = [] {
    fake_i2c                 bus;
    const std::array         tx{std::byte{1}, std::byte{10}, std::byte{11}};
    const std::array         reg{std::byte{1}};
    std::array<std::byte, 2> rx{};
    const std::array         expected{std::byte{10}, std::byte{11}};
    expect(!error_of(bus.write(present, tx)).has_value());
    expect(!error_of(bus.read(present, rx)).has_value());
    expect(rx == expected);
    rx          = {};
    bus.pointer = 0;
    expect(!error_of(bus.write_read(present, reg, rx)).has_value());
    expect(rx == expected);
  };

  "probe"_test = [] {
    fake_i2c bus;
    expect(!error_of(bus.probe(present)).has_value());
    expect(error_of(bus.probe(absent)) == hal::Error::nack);
  };

  "registers"_test = [] {
    fake_i2c bus;
    expect(
      !error_of(bus.write_register(present, std::byte{2}, answer)).has_value());
    expect(bus.registers[2] == answer);
    std::byte value{};
    expect(!error_of(bus.read_register(present, std::byte{2}) |
                     async::then([&value](std::byte read) {
                       value = read;
                     }))
              .has_value());
    expect(value == answer);
  };

  "registers report an error"_test = [] {
    fake_i2c bus;
    expect(error_of(bus.read_register(absent, std::byte{2})) ==
           hal::Error::nack);
    expect(error_of(bus.write_register(absent, std::byte{2}, std::byte{1})) ==
           hal::Error::nack);
  };
}
