// The interfaces that have no implementation yet: one fake per concept shows
// it can be met and its header compiles on its own.
#include <hal/analog.hpp>
#include <hal/block.hpp>
#include <hal/can.hpp>
#include <hal/crc.hpp>
#include <hal/exti.hpp>
#include <hal/memory.hpp>
#include <hal/qspi.hpp>
#include <hal/rng.hpp>
#include <hal/rtc.hpp>
#include <hal/timer.hpp>
#include <hal/touch.hpp>
#include <hal/usb.hpp>
#include <hal/watchdog.hpp>

#include <boost/ut.hpp>

namespace hal = erworks::hal;
using hal::milliseconds;
using hal::result;

namespace {
struct dog {
  static void start() {}
  static void kick() {}
};
static_assert(hal::watchdog<dog>);

struct key {
  static void init() {}
  static auto acquire(milliseconds) -> result<std::uint16_t> { return 1000; }
};
static_assert(hal::touch_sensor<key>);

struct sram {
  static inline std::array<std::byte, 16> mem{};
  static auto init(milliseconds) -> result<> { return {}; }
  static auto base() -> std::byte * { return mem.data(); }
  static constexpr std::size_t size = 16;
};
static_assert(hal::memory_bank<sram>);

struct nand {
  static auto init(milliseconds) -> result<> { return {}; }
  static auto read_page(std::uint32_t, std::span<std::byte>, milliseconds) -> result<> { return {}; }
  static auto program_page(std::uint32_t, std::span<std::byte const>, milliseconds) -> result<> {
    return {};
  }
  static auto erase_block(std::uint32_t, milliseconds) -> result<> { return {}; }
};
static_assert(hal::nand_flash<nand>);

struct flash {
  static auto init() -> result<> { return {}; }
  static auto transfer(hal::qspi_command const &, std::span<std::uint8_t const>,
                       std::span<std::uint8_t>, milliseconds) -> result<> {
    return {};
  }
  static auto map(hal::qspi_command const &) -> result<> { return {}; }
  static auto base() -> std::byte const * { return nullptr; }
};
static_assert(hal::qspi_bus<flash>);

struct pwm {
  static void init() {}
  static void duty(unsigned, std::uint16_t) {}
};
static_assert(hal::pwm_output<pwm>);

struct capture {
  static void init() {}
  static auto read(milliseconds) -> result<hal::pulse> { return hal::pulse{}; }
};
static_assert(hal::pulse_capture<capture>);

struct tick {
  static void start() {}
  static auto wait(milliseconds) -> result<> { return {}; }
};
static_assert(hal::periodic_timer<tick>);

struct button {
  static void enable() {}
  static void disable() {}
  static auto wait(milliseconds) -> result<> { return {}; }
};
static_assert(hal::pin_interrupt<button>);

struct rtc {
  static auto init(milliseconds) -> result<> { return {}; }
  static auto now() -> hal::date_time { return {}; }
  static auto set(hal::date_time const &, milliseconds) -> result<> { return {}; }
  static auto alarm(hal::date_time const &, milliseconds) -> result<> { return {}; }
  static auto backup(unsigned) -> std::uint32_t { return 0; }
  static void backup(unsigned, std::uint32_t) {}
};
static_assert(hal::real_time_clock<rtc>);

struct crc {
  static void reset() {}
  static auto feed(std::span<std::byte const>) -> std::uint32_t { return 0; }
};
static_assert(hal::crc_unit<crc>);

struct rng {
  static void init() {}
  static auto next(milliseconds) -> result<std::uint32_t> { return 4; }
};
static_assert(hal::random_source<rng>);

struct card {
  static auto init(milliseconds) -> result<> { return {}; }
  static auto block_count() -> std::uint32_t { return 0; }
  static auto read(std::uint32_t, std::span<std::byte>, milliseconds) -> result<> { return {}; }
  static auto write(std::uint32_t, std::span<std::byte const>, milliseconds) -> result<> {
    return {};
  }
};
static_assert(hal::block_device<card>);

struct cdc {
  static void init() {}
  static auto connected() -> bool { return false; }
  static auto write(std::span<std::uint8_t const>, milliseconds) -> result<> { return {}; }
  static auto read(std::span<std::uint8_t>, milliseconds) -> result<std::size_t> { return 0UZ; }
};
static_assert(hal::usb_serial<cdc>);

struct udc {
  static void init() {}
  static void connect(bool) {}
  static void set_address(std::uint8_t) {}
  static void open(std::uint8_t, hal::usb_ep_type, std::uint16_t) {}
  static void stall(std::uint8_t, bool) {}
  static auto write(std::uint8_t, std::span<std::uint8_t const>) -> bool { return true; }
  static auto read(std::uint8_t, std::span<std::uint8_t>) -> std::size_t { return 0; }
  static auto poll() -> hal::usb_event { return {}; }
};
static_assert(hal::usb_controller<udc>);

struct comp {
  static void init() {}
  static auto output() -> bool { return true; }
};
static_assert(hal::analog_comparator<comp>);

struct amp {
  static void init() {}
};
static_assert(hal::analog_opamp<amp>);

struct fdcan {
  static auto init() -> result<> { return {}; }
  static auto send(hal::canfd_frame const &, milliseconds) -> result<> { return {}; }
  static auto receive(milliseconds) -> result<hal::canfd_frame> { return hal::canfd_frame{}; }
};
static_assert(hal::canfd_bus<fdcan>);
static_assert(not hal::can_bus<fdcan>);
} // namespace

auto main() -> int {
  using boost::ut::expect;
  using boost::ut::operator""_test;
  "a memory bank is plain memory at base()"_test = [] {
    sram::base()[3] = std::byte{0x5A};
    expect(sram::mem[3] == std::byte{0x5A});
  };
}
