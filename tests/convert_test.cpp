// adc_base and dac_base on mock converters.
#include <hal/adc.hpp>
#include <hal/dac.hpp>

#include <boost/ut.hpp>

#include <cstdint>

namespace hal = erworks::hal;
using namespace hal::units;

namespace {
std::uint16_t code{};
unsigned      channel{};
hal::result<> outcome{};

// 12 bits at 3300 mV, like the stm32 ADC on a 3.3 V supply.
struct mock_adc : hal::adc_base {
  static constexpr unsigned        bits       = 12;
  static constexpr hal::millivolts full_scale = 3300 * mV;
  static auto convert(unsigned ch, hal::milliseconds)
    -> hal::result<std::uint16_t> {
    channel = ch;
    if (not outcome) {
      return std::unexpected(outcome.error());
    }
    return code;
  }
};

// 12 bits at 2048 mV, like the MCP4822 at gain 1x.
struct mock_dac : hal::dac_base {
  static constexpr unsigned        channels   = 2;
  static constexpr unsigned        bits       = 12;
  static constexpr hal::millivolts full_scale = 2048 * mV;
  static auto write(unsigned ch, std::uint16_t c, hal::milliseconds)
    -> hal::result<> {
    channel = ch;
    code    = c;
    return outcome;
  }
};

static_assert(hal::adc_device<mock_adc>);
static_assert(hal::dac_device<mock_dac>);
static_assert(not hal::dac_device<mock_adc>);

auto mv(hal::millivolts v) -> std::uint32_t { return v.numerical_value_in(mV); }
} // namespace

auto main() -> int {
  using namespace boost::ut;

  "read_millivolts scales and rounds"_test = [] {
    outcome = {};
    code    = 2048; // half scale
    auto v  = mock_adc{}.read_millivolts(3, 2 * ms);
    expect(v.has_value() and mv(*v) == 1650_u and channel == 3_u);
    code = 4095; // top code: one step under full scale
    v    = mock_adc{}.read_millivolts(0, 2 * ms);
    expect(v.has_value() and mv(*v) == 3299_u);
    code = 1; // 0.8 mV
    v    = mock_adc{}.read_millivolts(0, 2 * ms);
    expect(v.has_value() and mv(*v) == 1_u);
    expect(mv(mock_adc{}.to_millivolts(2048)) == 1650_u); // a scan's code
  };

  "adc errors pass through"_test = [] {
    outcome      = std::unexpected(hal::Error::timeout);
    auto const v = mock_adc{}.read_millivolts(0, 2 * ms);
    expect(not v and v.error() == hal::Error::timeout);
    outcome = {};
  };

  "write_millivolts picks the nearest code"_test = [] {
    expect(mock_dac{}.write_millivolts(1, 1000 * mV, 2 * ms).has_value());
    expect(code == 2000_u and channel == 1_u); // 1 mV per half code
    expect(mock_dac{}.write_millivolts(0, 0 * mV, 2 * ms).has_value());
    expect(code == 0_u);
  };

  "write_millivolts clamps to the top code"_test = [] {
    expect(mock_dac{}.write_millivolts(0, 2048 * mV, 2 * ms).has_value());
    expect(code == 4095_u);
    expect(mock_dac{}.write_millivolts(0, 5000 * mV, 2 * ms).has_value());
    expect(code == 4095_u);
  };
}
