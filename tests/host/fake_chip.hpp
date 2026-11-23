#pragma once
// A chip's register file behind fake I2C and SPI buses, for driver tests: the
// drivers run through the real i2c_device / spi_device and reg_bus.
#include <hal/error.hpp>
#include <hal/sender.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace fake {
namespace hal = erworks::hal;

inline std::array<std::uint8_t, 256>          regs{};
inline std::uint8_t                           ptr = 0; // auto-incrementing
inline std::vector<std::vector<std::uint8_t>> writes;  // payloads, in order
inline int                                    reads = 0;

inline void reset() {
  regs = {};
  ptr  = 0;
  writes.clear();
  reads = 0;
}

// I2C: the first byte written sets the register pointer; a device at another
// address NACKs.
template <std::uint8_t Present>
struct i2c {
  static auto check(std::uint8_t addr) -> hal::result<> {
    if (addr != Present) {
      return std::unexpected(hal::Error::nack);
    }
    return {};
  }

  [[nodiscard]] auto write(std::uint8_t                  addr,
                           std::span<std::uint8_t const> tx) const {
    return hal::lift([=] -> hal::result<> {
      if (auto r = check(addr); !r) {
        return r;
      }
      writes.emplace_back(tx.begin(), tx.end());
      if (!tx.empty()) {
        ptr = tx[0];
        for (auto const b : tx.subspan(1)) {
          regs[ptr++] = b;
        }
      }
      return {};
    });
  }

  [[nodiscard]] auto read(std::uint8_t addr, std::span<std::uint8_t> rx) const {
    return hal::lift([=] -> hal::result<> {
      if (auto r = check(addr); !r) {
        return r;
      }
      ++reads;
      for (auto &b : rx) {
        b = regs[ptr++];
      }
      return {};
    });
  }

  [[nodiscard]] auto write_read(std::uint8_t                  addr,
                                std::span<std::uint8_t const> tx,
                                std::span<std::uint8_t>       rx) const {
    return hal::lift([=] -> hal::result<> {
      if (auto r = check(addr); !r) {
        return r;
      }
      ptr = tx[0];
      ++reads;
      for (auto &b : rx) {
        b = regs[ptr++];
      }
      return {};
    });
  }
};

// SPI, bit-7 protocol (BME280): after chip select falls, the first byte is
// the register with bit 7 set to read, clear to write; registers are 0x80
// and up.
inline bool frame_start = false;
inline bool reading     = false;

struct cs_pin {
  void write(bool high) const {
    frame_start = !high;
  }
};

struct spi {
  [[nodiscard]] auto transfer(std::span<std::uint8_t const> tx,
                              std::span<std::uint8_t>       rx) const {
    return hal::lift([=] -> hal::result<> {
      for (std::size_t i = 0; i < std::max(tx.size(), rx.size()); ++i) {
        std::uint8_t const out = i < tx.size() ? tx[i] : 0xFF;
        std::uint8_t       in  = 0xFF;
        if (frame_start) {
          frame_start = false;
          reading     = (out & 0x80U) != 0;
          ptr         = out | 0x80U;
          if (!reading) {
            writes.emplace_back(tx.begin(), tx.end());
          } else {
            ++reads;
          }
        } else if (reading) {
          in = regs[ptr++];
        } else {
          regs[ptr++] = out;
        }
        if (i < rx.size()) {
          rx[i] = in;
        }
      }
      return {};
    });
  }

  [[nodiscard]] auto write(std::span<std::uint8_t const> tx) const {
    return transfer(tx, {});
  }

  [[nodiscard]] auto read(std::span<std::uint8_t> rx) const {
    return transfer({}, rx);
  }
};

} // namespace fake
