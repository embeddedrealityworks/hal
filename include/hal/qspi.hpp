#pragma once

// Quad/octal SPI interface (QUADSPI, OCTOSPI, XSPI): command phases with
// their own line counts, indirect transfers, and memory-mapped reads of a
// flash (then a hal::memory_bank at base()).
//
//   template <auto G, hal::qspi_config C>
//   struct qspi {                                              // stm32hal
//     static auto init() -> hal::result<>;
//     static auto transfer(hal::qspi_command const &, std::span<std::uint8_t const> tx,
//                          std::span<std::uint8_t> rx, hal::milliseconds) -> hal::result<>;
//     static auto map(hal::qspi_command const &read) -> hal::result<>; // mapped mode
//     static auto base() -> std::byte const *;
//   };
//
// shortcut: guessed, no implementation yet (no board here has the IP).
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {

// Lines a phase uses; none leaves the phase out.
enum class QspiLines : std::uint8_t { none, single, dual, quad, octal };

struct qspi_command {
  std::uint8_t  instruction = 0;
  QspiLines     instruction_lines = QspiLines::single;
  std::uint32_t address = 0;
  std::uint8_t  address_bytes = 3;
  QspiLines     address_lines = QspiLines::none;
  std::uint8_t  dummy_cycles = 0;
  QspiLines     data_lines = QspiLines::none;
};

struct qspi_config {
  hertz_t      max_speed  = 50'000'000 * mp_units::si::hertz;
  std::uint8_t size_log2  = 24; // flash bytes, as 2^n
};

template <typename T>
concept qspi_bus = requires(T const &q, qspi_command const &c,
                            std::span<std::uint8_t const> tx,
                            std::span<std::uint8_t> rx, milliseconds t) {
  { q.init() } -> std::same_as<result<>>;
  { q.transfer(c, tx, rx, t) } -> std::same_as<result<>>;
  { q.map(c) } -> std::same_as<result<>>;
  { q.base() } -> std::same_as<std::byte const *>;
};

} // namespace erworks::hal
