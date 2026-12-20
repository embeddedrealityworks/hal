#include <hal/gpio.hpp>

#include <cib/top.hpp>

#include <boost/ut.hpp>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;
using hal::Level;

namespace {

struct input_pin : hal::gpio {
  Level level = Level::low;

  [[nodiscard]] auto read_impl() const -> Level {
    return level;
  }
};

struct output_pin : hal::gpio {
  Level driven = Level::low;

  auto write_impl(Level level) -> void {
    driven = level;
  }

  [[nodiscard]] auto driven_impl() const -> Level {
    return driven;
  }
};

/// An open-drain pin on a line that another device can hold low.
struct open_drain_pin : output_pin {
  bool held_low = false;

  [[nodiscard]] auto read_impl() const -> Level {
    return held_low ? Level::low : driven;
  }
};

template <typename T>
concept readable = requires(T &pin) { pin.read(); };

template <typename T>
concept writable = requires(T &pin) {
  pin.write(Level::high);
  pin.toggle();
};

static_assert(readable<input_pin> && !writable<input_pin>);
static_assert(!readable<output_pin> && writable<output_pin>);
static_assert(readable<open_drain_pin> && writable<open_drain_pin>);
static_assert(readable<const input_pin>);

using changed = hal::gpio_changed<input_pin>;

struct button {
  static inline int presses = 0;

  constexpr static auto config =
    cib::config(cib::exports<changed>, cib::extend<changed>([] {
                  ++presses;
                }));
};

} // namespace

auto main() -> int {
  "read"_test = [] {
    input_pin pin;
    expect(pin.read() == Level::low);
    pin.level = Level::high;
    expect(pin.read() == Level::high);
  };

  "write and toggle"_test = [] {
    output_pin pin;
    pin.write(Level::high);
    expect(pin.driven == Level::high);
    pin.toggle();
    expect(pin.driven == Level::low);
    pin.toggle();
    expect(pin.driven == Level::high);
  };

  "toggle ignores a line held low"_test = [] {
    open_drain_pin pin;
    pin.write(Level::high);
    pin.held_low = true;
    expect(pin.read() == Level::low);
    pin.toggle();
    expect(pin.driven == Level::low);
  };

  "an edge reaches the application"_test = [] {
    cib::nexus<button>::init();
    cib::service<changed>();
    expect(button::presses == 1);
  };
}
