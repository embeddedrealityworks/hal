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
// M17
#include <hal/adc.hpp>
#include <hal/audio.hpp>
#include <hal/camera.hpp>
#include <hal/cec.hpp>
#include <hal/crypto.hpp>
#include <hal/dac.hpp>
#include <hal/display.hpp>
#include <hal/multicore.hpp>
#include <hal/ethernet.hpp>
#include <hal/flash.hpp>
#include <hal/i3c.hpp>
#include <hal/led.hpp>
#include <hal/math.hpp>
#include <hal/onewire.hpp>
#include <hal/power.hpp>
#include <hal/radio.hpp>
#include <hal/sensor.hpp>
#include <hal/serial.hpp>
#include <hal/stream.hpp>
#include <hal/swp.hpp>
#include <hal/system.hpp>
#include <hal/usb_pd.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <optional>
#include <string_view>
#include <vector>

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
  static void init(hal::usb_config const &) {}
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

struct vref {
  static auto init() -> result<> { return {}; }
  static void off() {}
};
static_assert(hal::voltage_reference<vref>);

struct bkp_regs {
  static constexpr unsigned count = 32;
  static void init() {}
  static auto read(unsigned) -> std::uint32_t { return 0; }
  static void write(unsigned, std::uint32_t) {}
};
static_assert(hal::backup_registers<bkp_regs>);

struct glass {
  static constexpr unsigned coms = 4, segments = 32;
  static auto init(hal::milliseconds) -> hal::result<> { return {}; }
  static void set(unsigned, std::uint64_t) {}
  static auto update(hal::milliseconds) -> hal::result<> { return {}; }
};
static_assert(hal::segment_display<glass>);

struct sem {
  static constexpr unsigned count = 32;
  static auto try_lock(unsigned) -> bool { return true; }
  static void unlock(unsigned) {}
};
static_assert(hal::hardware_semaphore<sem>);

struct box {
  static constexpr unsigned channels = 6;
  static auto send(unsigned) -> bool { return true; }
  static auto pending(unsigned) -> bool { return false; }
  static void done(unsigned) {}
};
static_assert(hal::mailbox<box>);

struct cache_fake {
  static void enable() {}
  static void disable() {}
  static void flush() {}
};
static_assert(hal::cache<cache_fake>);

struct ecc_fake {
  static void init() {}
  static auto status() -> hal::ecc_status { return {}; }
  static void clear() {}
};
static_assert(hal::ecc_monitor<ecc_fake>);

struct ecdsa_fake {
  static auto init(hal::milliseconds) -> hal::result<> { return {}; }
  static auto verify(std::span<std::byte const, 32>, hal::p256_public_key const &, hal::p256_signature const &,
                     hal::milliseconds) -> hal::result<bool> {
    return false;
  }
};
static_assert(hal::ecdsa_verifier<ecdsa_fake>);

struct otfdec_fake {
  static auto region(std::uint8_t, hal::decrypt_region const &) -> hal::result<> { return {}; }
  static void disable(std::uint8_t) {}
};
static_assert(hal::memory_decryptor<otfdec_fake>);

struct fdcan {
  static auto init() -> result<> { return {}; }
  static auto send(hal::canfd_frame const &, milliseconds) -> result<> { return {}; }
  static auto receive(milliseconds) -> result<hal::canfd_frame> { return hal::canfd_frame{}; }
};
static_assert(hal::canfd_bus<fdcan>);
static_assert(not hal::can_bus<fdcan>);

// --- M17 ---
using namespace hal::units;
using stereo = hal::frame<std::int32_t, 2>;
struct tone {
  static void render(std::span<stereo> half) { std::ranges::fill(half, stereo{{1, -1}}); }
};
struct meter {
  static inline std::int64_t sum = 0;
  static void consume(std::span<stereo const> half) {
    for (auto const &f : half) { sum += f.ch[0]; }
  }
};
static_assert(hal::stream_source<tone, stereo> and not hal::stream_sink<tone, stereo>);
static_assert(hal::stream_sink<meter, stereo>);

// A port that runs its handler on demand, standing in for the DMA irq.
template <hal::audio_config C, typename H>
struct fake_audio {
  using frame_type = hal::audio_frame<C>;
  static constexpr hal::audio_config settings = C;
  static inline bool on = false;
  static void start() { on = true; }
  static void stop() { on = false; }
  static auto running() -> bool { return on; }
};
static_assert(hal::audio_port<fake_audio<hal::audio_config{}, tone>>);
static_assert(sizeof(hal::audio_frame<hal::audio_config{.bits = 16}>) == 4);
static_assert(sizeof(hal::audio_frame<hal::audio_config{.bits = 24, .channels = 8}>) == 32);

struct codec {
  static auto init(milliseconds) -> result<> { return {}; }
  static auto volume(std::int8_t, milliseconds) -> result<> { return {}; }
  static auto mute(bool, milliseconds) -> result<> { return {}; }
  static auto input(hal::audio_input, milliseconds) -> result<> { return {}; }
  static auto power(bool, milliseconds) -> result<> { return {}; }
};
static_assert(hal::audio_codec<codec>);

struct knob {
  static void init() {}
  static auto count() -> std::int32_t { return -4; }
  static void reset() {}
};
static_assert(hal::quadrature_encoder<knob>);
struct bridge {
  static void init() {}
  static void duty(unsigned, std::uint16_t) {}
  static void outputs(bool) {}
};
static_assert(hal::complementary_pwm<bridge> and hal::pwm_output<bridge>);
struct strobe {
  static void init(std::uint32_t) {}
  static void fire() {}
};
static_assert(hal::one_pulse<strobe>);

struct scan {
  using frame_type = hal::frame<std::uint16_t, 4>;
  static constexpr hal::adc_scan_config settings{.channels = 4};
  static void start() {}
  static void stop() {}
  static auto running() -> bool { return true; }
};
static_assert(hal::adc_stream<scan>);
struct chip_sensors {
  static auto temperature(milliseconds) -> result<hal::millicelsius> {
    return mp_units::delta<mp_units::si::milli<mp_units::si::degree_Celsius>>(25000);
  }
  static auto supply(milliseconds) -> result<hal::millivolts> { return 3300 * mV; }
};
static_assert(hal::adc_internal<chip_sensors> and hal::temperature_sensor<chip_sensors>);
struct wave {
  using frame_type = hal::frame<std::uint16_t, 1>;
  static constexpr hal::dac_wave_config settings{};
  static void start() {}
  static void stop() {}
  static auto running() -> bool { return false; }
};
static_assert(hal::dac_stream<wave>);

struct panel {
  using pixel = hal::rgb565;
  static constexpr std::uint16_t width = 240, height = 320;
  static auto init(milliseconds) -> result<> { return {}; }
  static auto fill(hal::rect, pixel, milliseconds) -> result<> { return {}; }
  static auto blit(hal::rect, std::span<pixel const>, milliseconds) -> result<> { return {}; }
  static auto flush(milliseconds) -> result<> { return {}; }
};
static_assert(hal::pixel_display<panel>);
static_assert(hal::rgb565::from(0xFF, 0xFF, 0xFF).v == 0xFFFF);
static_assert(hal::rgb565::from(0xFF, 0, 0).v == 0xF800 and hal::rgb565::from(0, 0, 0xFF).v == 0x001F);
struct lcd1602 {
  static constexpr std::uint8_t columns = 16, rows = 2;
  static auto init(milliseconds) -> result<> { return {}; }
  static auto clear(milliseconds) -> result<> { return {}; }
  static auto cursor(std::uint8_t, std::uint8_t, milliseconds) -> result<> { return {}; }
  static auto write(std::string_view, milliseconds) -> result<> { return {}; }
};
static_assert(hal::text_display<lcd1602>);
struct ltdc {
  using pixel = hal::rgb565;
  static constexpr std::uint16_t width = 480, height = 272;
  static void init() {}
  static void show(std::span<pixel const>) {}
  static auto vsync(milliseconds) -> result<> { return {}; }
};
static_assert(hal::framebuffer_display<ltdc>);
struct dma2d {
  using pixel = hal::rgb565;
  using surf  = hal::surface<pixel>;
  static auto fill(surf, hal::rect, pixel, milliseconds) -> result<> { return {}; }
  static auto copy(surf, hal::rect, surf, hal::point, milliseconds) -> result<> { return {}; }
  static auto blend(surf, hal::rect, surf, hal::point, std::uint8_t, milliseconds) -> result<> {
    return {};
  }
};
static_assert(hal::blitter<dma2d>);
struct ft6206 {
  static auto init(milliseconds) -> result<> { return {}; }
  static auto touch(milliseconds) -> result<std::optional<hal::point>> { return hal::point{3, 4}; }
};
static_assert(hal::touch_panel<ft6206>);
struct ws2812 {
  static auto write(std::span<hal::rgb888 const>, milliseconds) -> result<> { return {}; }
};
static_assert(hal::led_strip<ws2812>);

// A 4 KB flash with 1 KB pages, 2-byte programming, in RAM.
struct nor {
  static constexpr std::uint32_t size = 4096, program_size = 2;
  static inline std::array<std::byte, size> mem = [] {
    std::array<std::byte, size> m{};
    m.fill(std::byte{0xFF});
    return m;
  }();
  static auto block_at(std::uint32_t a) -> hal::flash_block { return {a / 1024 * 1024, 1024}; }
  static auto erase(std::uint32_t a, milliseconds) -> result<> {
    auto b = block_at(a);
    std::fill_n(mem.begin() + b.start, b.size, std::byte{0xFF});
    return {};
  }
  static auto program(std::uint32_t a, std::span<std::byte const> in, milliseconds) -> result<> {
    if (a % program_size != 0 or in.size() % program_size != 0) {
      return std::unexpected(hal::Error::denied);
    }
    std::ranges::copy(in, mem.begin() + a);
    return {};
  }
  static auto read(std::uint32_t a, std::span<std::byte> out, milliseconds) -> result<> {
    std::copy_n(mem.begin() + a, out.size(), out.begin());
    return {};
  }
};
static_assert(hal::flash_memory<nor>);
struct obytes {
  static auto protection() -> hal::readout_protection { return hal::readout_protection::none; }
  static auto protect(hal::readout_protection, milliseconds) -> result<> { return {}; }
  static auto boot_from_flash() -> bool { return true; }
  static auto set_boot_from_flash(bool, milliseconds) -> result<> { return {}; }
};
static_assert(hal::option_bytes<obytes>);

struct pwr {
  static void sleep() {}
  static auto stop(hal::wake_source w) -> hal::wake_source { return w & hal::wake_source::pin; }
  [[noreturn]] static void standby(hal::wake_source) { std::abort(); }
  static auto woke_from_standby() -> bool { return false; }
};
static_assert(hal::power_control<pwr>);
struct bkp {
  static inline std::array<std::byte, 4096> mem{};
  static void enable() {}
  static auto data() -> std::span<std::byte> { return mem; }
};
static_assert(hal::backup_memory<bkp>);
struct chip {
  static auto uid() -> std::array<std::uint8_t, 12> { return {}; }
  static auto flash_kb() -> std::uint32_t { return 128; }
  [[noreturn]] static void reset() { std::abort(); }
  [[noreturn]] static void enter_bootloader() { std::abort(); }
};
static_assert(hal::chip_info<chip>);

// A 1-Wire bus replaying bits, recording writes.
struct wire : hal::onewire_base {
  static inline std::vector<bool> written, to_read;
  static auto reset(milliseconds) -> result<> { return {}; }
  static void write_bit(bool b) { written.push_back(b); }
  static auto read_bit() -> bool {
    bool b = to_read.front();
    to_read.erase(to_read.begin());
    return b;
  }
};
static_assert(hal::onewire_bus<wire>);

struct radio {
  static auto init(hal::radio_config const &, milliseconds) -> result<> { return {}; }
  static auto send(std::span<std::byte const>, milliseconds) -> result<> { return {}; }
  static auto receive(std::span<std::byte>, milliseconds) -> result<std::size_t> { return 0UZ; }
  static auto rssi() -> std::int16_t { return -60; }
};
static_assert(hal::packet_radio<radio>);

struct mac {
  static auto init(hal::mac_address const &, milliseconds) -> result<> { return {}; }
  static auto link() -> bool { return true; }
  static auto send(std::span<std::byte const>, milliseconds) -> result<> { return {}; }
  static auto receive(std::span<std::byte>, milliseconds) -> result<std::size_t> { return 0UZ; }
};
static_assert(hal::ethernet_mac<mac>);
struct mdio {
  static auto read(std::uint8_t, std::uint8_t, milliseconds) -> result<std::uint16_t> {
    return std::uint16_t{0x7809};
  }
  static auto write(std::uint8_t, std::uint8_t, std::uint16_t, milliseconds) -> result<> {
    return {};
  }
};
static_assert(hal::mdio_bus<mdio>);

struct i3c {
  static auto assign(milliseconds) -> result<std::uint8_t> { return std::uint8_t{2}; }
  static auto transfer(std::uint8_t, std::span<std::byte const>, std::span<std::byte>,
                       milliseconds) -> result<> {
    return {};
  }
  static auto ccc(std::uint8_t, std::uint8_t, std::span<std::byte>, milliseconds) -> result<> {
    return {};
  }
  static auto ibi(milliseconds) -> result<std::uint8_t> { return std::uint8_t{0x08}; }
};
static_assert(hal::i3c_bus<i3c>);

struct cam {
  using frame_type = hal::frame<std::uint16_t, 320>;
  static constexpr hal::camera_config settings{};
  static void start() {}
  static void stop() {}
  static auto running() -> bool { return false; }
};
static_assert(hal::camera_port<cam>);

struct aes {
  static auto key(std::span<std::byte const>, milliseconds) -> result<> { return {}; }
  static auto run(hal::aes_mode, bool, std::span<std::byte const, 16>, std::span<std::byte const>,
                  std::span<std::byte>, milliseconds) -> result<> {
    return {};
  }
};
static_assert(hal::aes_cipher<aes>);
struct sha256 {
  static void begin() {}
  static auto update(std::span<std::byte const>, milliseconds) -> result<> { return {}; }
  static auto finish(milliseconds) -> result<std::array<std::byte, 32>> {
    return std::array<std::byte, 32>{};
  }
};
static_assert(hal::hash_unit<sha256>);
struct cordic {
  static auto sin_cos(std::int32_t) -> std::array<std::int32_t, 2> { return {}; }
  static auto atan2(std::int32_t, std::int32_t) -> std::int32_t { return 0; }
  static auto sqrt(std::int32_t) -> std::int32_t { return 0; }
};
static_assert(hal::cordic_unit<cordic>);
struct fir {
  static auto load(std::span<std::int16_t const>) -> result<> { return {}; }
  static auto run(std::span<std::int16_t const>, std::span<std::int16_t>, milliseconds)
    -> result<> {
    return {};
  }
};
static_assert(hal::filter_unit<fir>);
struct pd {
  static auto offer() -> hal::type_c_current { return hal::type_c_current::usb; }
  static auto request(hal::millivolts, std::uint16_t, milliseconds) -> result<> { return {}; }
};
static_assert(hal::pd_sink<pd>);
struct cec {
  static void init(std::uint8_t) {}
  static auto send(std::uint8_t, std::span<std::byte const>, milliseconds) -> result<> {
    return {};
  }
  static auto receive(std::span<std::byte>, milliseconds) -> result<hal::cec_frame> {
    return hal::cec_frame{};
  }
};
static_assert(hal::cec_bus<cec>);
struct swp {
  static auto activate(milliseconds) -> result<> { return {}; }
  static auto send(std::span<std::byte const>, milliseconds) -> result<> { return {}; }
  static auto receive(std::span<std::byte>, milliseconds) -> result<std::size_t> { return 0; }
  static void deactivate() {}
};
static_assert(hal::swp_link<swp>);
struct mdios {
  static void init(std::uint8_t) {}
  static void set(std::uint8_t, std::uint16_t) {}
  static auto get(std::uint8_t) -> std::uint16_t { return 0; }
  static auto written() -> std::uint32_t { return 0; }
  static auto fetched() -> std::uint32_t { return 0; }
};
static_assert(hal::mdio_target<mdios>);

struct otg_host {
  static void init() {}
  static auto connected() -> bool { return false; }
  static auto reset_port(milliseconds) -> result<hal::usb_speed> { return hal::usb_speed::full; }
  static auto control(std::uint8_t, std::span<std::uint8_t const, 8>, std::span<std::uint8_t>,
                      milliseconds) -> result<std::size_t> {
    return 0UZ;
  }
  static auto transfer(std::uint8_t, std::uint8_t, hal::usb_ep_type, std::span<std::uint8_t>,
                       milliseconds) -> result<std::size_t> {
    return 0UZ;
  }
};
static_assert(hal::usb_host_controller<otg_host>);

struct bme280 {
  static auto temperature(milliseconds) -> result<hal::millicelsius> {
    return mp_units::delta<mp_units::si::milli<mp_units::si::degree_Celsius>>(21500);
  }
  static auto pressure(milliseconds) -> result<hal::pascals> {
    return 101325U * mp_units::si::pascal;
  }
  static auto humidity(milliseconds) -> result<hal::permille_rh> { return std::uint16_t{455}; }
};
static_assert(hal::temperature_sensor<bme280> and hal::pressure_sensor<bme280> and
              hal::humidity_sensor<bme280> and not hal::accelerometer<bme280>);
struct imu {
  static auto acceleration(milliseconds) -> result<hal::vec3<hal::mm_per_s2>> {
    return hal::vec3<hal::mm_per_s2>{};
  }
  static auto angular_rate(milliseconds) -> result<hal::vec3<hal::mdeg_per_s>> {
    return hal::vec3<hal::mdeg_per_s>{};
  }
  static auto magnetic_field(milliseconds) -> result<hal::vec3<hal::nanotesla>> {
    return hal::vec3<hal::nanotesla>{};
  }
};
static_assert(hal::accelerometer<imu> and hal::gyroscope<imu> and hal::magnetometer<imu>);
struct bh1750 {
  static auto illuminance(milliseconds) -> result<hal::lux> { return 300U * mp_units::si::lux; }
};
static_assert(hal::light_sensor<bh1750>);

// The serial config keeps working as a template argument with new fields.
template <hal::serial_config C>
constexpr auto data_bits = C.data_bits;
static_assert(data_bits<hal::serial_config{}> == 8);
static_assert(data_bits<hal::serial_config{.parity = hal::parity::even}> == 8);
} // namespace

auto main() -> int {
  using boost::ut::expect;
  using boost::ut::operator""_test;
  "a memory bank is plain memory at base()"_test = [] {
    sram::base()[3] = std::byte{0x5A};
    expect(sram::mem[3] == std::byte{0x5A});
  };

  "a stream handler fills and takes halves"_test = [] {
    std::array<stereo, 4> half{};
    tone::render(half);
    meter::consume(half);
    expect(meter::sum == 4);
    fake_audio<hal::audio_config{}, tone>::start();
    expect(fake_audio<hal::audio_config{}, tone>::running());
  };

  "flash: erase sets 0xFF, programming is aligned"_test = [] {
    std::array<std::byte, 2> two{std::byte{1}, std::byte{2}};
    expect(nor::program(1024, two, {}).has_value());
    expect(not nor::program(1025, two, {}).has_value());
    expect(nor::mem[1025] == std::byte{2});
    expect(nor::erase(1500, {}).has_value());
    expect(nor::mem[1024] == std::byte{0xFF} and nor::block_at(1500).start == 1024U);
  };

  "1-Wire bytes go LSB first, CRC-8 checks a ROM code"_test = [] {
    wire{}.write_byte(0xCC);
    expect(wire::written == std::vector<bool>{false, false, true, true, false, false, true, true});
    wire::to_read = {true, false, true, false, false, false, false, false};
    expect(wire{}.read_byte() == 0x05);
    // A DS18B20 ROM code from Maxim AN27's example: family 0x28 ... CRC.
    constexpr std::array<std::uint8_t, 8> rom{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2};
    expect(hal::onewire_base::crc8(std::span{rom}.first(7)) == 0xA2);
    expect(hal::onewire_base::crc8(rom) == 0);
  };

  "wake sources combine"_test = [] {
    auto const w = hal::wake_source::pin | hal::wake_source::rtc;
    expect(pwr::stop(w) == hal::wake_source::pin);
    expect((w & hal::wake_source::usb) == hal::wake_source::none);
  };
}
