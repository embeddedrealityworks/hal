// pin_base on a mock pin whose registers are a groov group, swapped for
// groov's test bus: the pattern platform host tests follow.
#include <groov/test.hpp>

namespace groov::test {
using test_bus_list = make_test_bus_list<default_test_bus<"port">>;
} // namespace groov::test

#include <hal/error.hpp>
#include <hal/gpio.hpp>

#include <boost/ut.hpp>
#include <groov/groov.hpp>

#include <cstdint>

namespace hal = erworks::hal;
using namespace groov::literals;

namespace {
using odr  = groov::reg<"odr",
                        std::uint32_t,
                        0x4002'0014U,
                        groov::w::replace,
                        groov::field<"od5", bool, 5, 5>>;
using port = groov::group<"port", groov::mmio_bus<>, odr>;

struct mock_pin : hal::pin_base {
  void write(bool high) const { groov::sync_write(port{}("odr.od5"_f = high)); }

  // The test bus reads an optional: unset registers are X, read here as low.
  [[nodiscard]] auto driven() const -> bool {
    auto const r = groov::sync_read(port{} / "odr.od5"_f);
    return r and (*r)["odr.od5"_f];
  }
};

static_assert(hal::output_pin<mock_pin>);
static_assert(not hal::output_pin<int>);
static_assert(not hal::input_pin<mock_pin>);
static_assert(hal::result<int>{std::unexpected(hal::Error::nack)}.error() ==
              hal::Error::nack);

// The test store holds whole registers only.
auto odr_value() { return groov::test::get_value<port>("odr"_r).value_or(0U); }
} // namespace

auto main() -> int {
  using namespace boost::ut;

  "toggle flips only the pin's bit"_test = [] {
    groov::test::reset_store<port>();
    groov::test::set_value<port>("odr"_r, 0xFFFF'FFDFU); // all high but pin 5

    constexpr mock_pin pin{};
    pin.toggle();
    expect(odr_value() == 0xFFFF'FFFFU);
    pin.toggle();
    expect(odr_value() == 0xFFFF'FFDFU);
  };
}
