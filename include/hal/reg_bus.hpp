#pragma once

// A groov bus for the registers inside an I2C or SPI chip, so a chip is a
// groov::group like the MCU's peripherals:
//
//   using regs = groov::group<"chip", hal::reg_bus<hal::device_for<i2c1,
//   0x20>>,
//                             groov::reg<"ctrl", std::uint8_t, 0x0A, ...>>;
//   hal::write(regs{}("ctrl.en"_f = true));    // result<>
//   auto v = hal::read(regs{} / "status"_r);   // result<...>, converts to the
//   value
//
// A register is reg addressed by Proto's header, then sizeof(T) data bytes in
// Order. A write that leaves bits of a register unnamed first reads it over the
// bus (groov's read-modify-write). A write naming several registers is one
// transaction per register.
#include <hal/detail/names.hpp>
#include <hal/device.hpp>
#include <hal/error.hpp>
#include <hal/sender.hpp>

#include <async/just.hpp>
#include <async/let_value.hpp>
#include <async/then.hpp>
#include <groov/groov.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace erworks::hal {

// The register address alone: I2C chips.
struct reg_address {
  static constexpr auto header(std::uint8_t reg, bool /*read*/)
    -> std::array<std::uint8_t, 1> {
    return {reg};
  }
};

// Bit 7 of the address byte set to read, clear to write: most SPI sensors
// (BME280, BMI088, LIS3DH without auto-increment...).
struct spi_bit7_read {
  static constexpr auto header(std::uint8_t reg, bool read)
    -> std::array<std::uint8_t, 1> {
    return {static_cast<std::uint8_t>(read ? reg | 0x80U : reg & 0x7FU)};
  }
};

template <auto Dev,
          typename Proto    = reg_address,
          std::endian Order = std::endian::big>
requires device<decltype(Dev)>
struct reg_bus {
  template <stdx::ct_string, auto Mask>
  static auto read(auto reg) -> async::sender auto {
    using T = decltype(Mask);
    return async::just(std::array<std::uint8_t, sizeof(T)>{}) |
           async::let_value([reg](auto &buf) {
             return read_block(static_cast<std::uint8_t>(reg), buf) |
                    async::then([&buf] {
                      return decode<T>(buf);
                    });
           });
  }

  template <stdx::ct_string Name, auto Mask, auto IdMask, auto IdValue>
  static auto write(auto reg, auto value) -> async::sender auto {
    using T      = decltype(Mask);
    auto const r = static_cast<std::uint8_t>(reg);
    auto const v = static_cast<T>((value & Mask) | IdValue);
    if constexpr (static_cast<T>(Mask | IdMask) == static_cast<T>(~T{})) {
      return put<T>(r, v);
    } else {
      return read<Name, static_cast<T>(~T{})>(reg) |
             async::let_value([r, v](T old) {
               return put<T>(r, static_cast<T>(v | (old & ~(Mask | IdMask))));
             });
    }
  }

  // Bursts outside the register map (FIFOs, calibration blocks, a sensor's
  // data registers read in one go so they come from one sample). rx must
  // outlive the sender.
  static auto read_block(std::uint8_t reg, std::span<std::uint8_t> rx)
    -> async::sender auto {
    return async::just(Proto::header(reg, true)) |
           async::let_value([rx](auto &hdr) {
             return Dev.write_read(hdr, rx);
           });
  }

private:
  template <typename T>
  static constexpr auto decode(std::span<std::uint8_t const, sizeof(T)> b)
    -> T {
    T v{};
    for (std::size_t i = 0; i < sizeof(T); ++i) {
      auto const byte = Order == std::endian::big ? b[i] : b[sizeof(T) - 1 - i];
      v               = static_cast<T>((v << 8U) | byte);
    }
    return v;
  }

  template <typename T>
  static auto put(std::uint8_t reg, T v) -> async::sender auto {
    constexpr auto                          n = Proto::header(0, false).size();
    std::array<std::uint8_t, n + sizeof(T)> frame{};
    auto const                              hdr = Proto::header(reg, false);
    for (std::size_t i = 0; i < n; ++i) {
      frame[i] = hdr[i];
    }
    for (std::size_t i = 0; i < sizeof(T); ++i) {
      auto const shift =
        8 * (Order == std::endian::big ? sizeof(T) - 1 - i : i);
      frame[n + i] = static_cast<std::uint8_t>(v >> shift);
    }
    return async::just(frame) | async::let_value([](auto &f) {
             return Dev.write(f);
           });
  }
};

// A register of numbered one-bit fields, e.g. a GPIO port:
// bit_reg<"iodira", std::uint8_t, 0x00, "io"> has fields io0..io7.
namespace detail {
  template <stdx::ct_string Name,
            typename T,
            auto            Addr,
            stdx::ct_string Bit,
            typename W,
            typename Is>
  struct bit_reg;

  template <stdx::ct_string Name,
            typename T,
            auto            Addr,
            stdx::ct_string Bit,
            typename W,
            std::size_t... I>
  struct bit_reg<Name, T, Addr, Bit, W, std::index_sequence<I...>> {
    using type = groov::
      reg<Name, T, Addr, W, groov::field<indexed<Bit, I>, bool, I, I, W>...>;
  };
} // namespace detail

template <stdx::ct_string Name,
          typename T,
          auto            Addr,
          stdx::ct_string Bit,
          typename W = groov::w::replace>
using bit_reg = typename detail::
  bit_reg<Name, T, Addr, Bit, W, std::make_index_sequence<8 * sizeof(T)>>::type;

using read_only = groov::read_only<groov::w::ignore>;

// Blocking groov access through a chip's bus, keeping its errors:
// hal::write(spec) gives result<>, hal::read(spec) a result whose value
// converts to the field or register read.
template <typename Spec>
auto write(Spec const &s) {
  return wait(groov::write(s));
}

template <typename Spec>
auto read(Spec const &s) {
  return wait(groov::read(s));
}

} // namespace erworks::hal
