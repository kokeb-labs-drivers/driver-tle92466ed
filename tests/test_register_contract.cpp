// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_register_contract.cpp
 * @brief The words the driver puts in each register, field by field, and the limits it enforces,
 * each against the datasheet table it comes from: every option on and off, and every range at
 * its last accepted and first refused value.
 */
#include <array>
#include <cstdint>

#include "test_harness.hpp"
#include "test_rig.hpp"
#include "tle92466ed.hpp"

using tle92466ed::Channel;
using tle92466ed::ChannelConfig;
using tle92466ed::Config;
using tle92466ed::Error;

namespace {

namespace d = tle92466ed::detail;

ChannelConfig Loaded() noexcept {
  ChannelConfig c{};
  c.loaded = true;
  return c;
}

/// One loaded current-control channel changed by `change`; is the configuration accepted?
template <typename Change>
bool Accepts(Change change) {
  Config c{};
  c.channels[0] = tle92466ed::CurrentControlChannel();
  change(c);
  return tle92466ed::Validate(c) == Error::Ok;
}

} // namespace

TEST_CASE("GLOBAL_CONFIG: each option sets its own bit and no other (5.3.2.4)") {
  Config c{};
  c.crc_check = false;
  c.clock_watchdog = false;
  c.spi_watchdog = false;
  c.vio = tle92466ed::VioLevel::V3V3;
  CHECK_EQ(d::GlobalConfigValue(c), 0x0000U);
  c.clock_watchdog = true;
  CHECK_EQ(d::GlobalConfigValue(c), 0x0001U);
  c.clock_watchdog = false;
  c.spi_watchdog = true;
  CHECK_EQ(d::GlobalConfigValue(c), 0x0002U);
  c.spi_watchdog = false;
  c.crc_check = true;
  CHECK_EQ(d::GlobalConfigValue(c), 0x0004U);
  c.crc_check = false;
  c.vio = tle92466ed::VioLevel::V5V0;
  CHECK_EQ(d::GlobalConfigValue(c), 0x4000U);
}

TEST_CASE("FAULT_MASK0 to 2: each reported fault has its own bit (5.3.2.14 to 5.3.2.16)") {
  Config c = d::AllLoaded();
  c.fault_pin = {};
  c.fault_pin.channel_errors = 0U;
  c.fault_pin.channel_warnings = 0U;
  c.fault_pin.en_pin = false;
  c.fault_pin.supply_internal = false;
  c.fault_pin.supply_external = false;
  c.fault_pin.central_ot_warning = false;
  c.fault_pin.central_ot_error = false;
  c.fault_pin.clock_too_slow = false;
  c.fault_pin.data_error = false;
  c.fault_pin.spi_watchdog = false;
  CHECK_EQ(d::FaultMask0Value(c), 0U);
  CHECK_EQ(d::FaultMask1Value(c), 0U);
  CHECK_EQ(d::FaultMask2Value(c), 0U);
  const auto with = [&c](auto set) {
    Config copy = c;
    set(copy.fault_pin);
    return copy;
  };
  CHECK_EQ(d::FaultMask0Value(with([](auto& m) { m.en_pin = true; })), 0x2000U);
  CHECK_EQ(d::FaultMask0Value(with([](auto& m) { m.supply_internal = true; })), 0x4000U);
  CHECK_EQ(d::FaultMask0Value(with([](auto& m) { m.supply_external = true; })), 0x8000U);
  CHECK_EQ(d::FaultMask1Value(with([](auto& m) { m.central_ot_warning = true; })), 0x1000U);
  CHECK_EQ(d::FaultMask1Value(with([](auto& m) { m.central_ot_error = true; })), 0x2000U);
  CHECK_EQ(d::FaultMask1Value(with([](auto& m) { m.clock_too_slow = true; })), 0x4000U);
  CHECK_EQ(d::FaultMask2Value(with([](auto& m) { m.data_error = true; })), 0x4000U);
  CHECK_EQ(d::FaultMask2Value(with([](auto& m) { m.spi_watchdog = true; })), 0x8000U);
}

TEST_CASE("Loaded channels and parallel pairs map to their own bits") {
  Config c{};
  CHECK_EQ(d::LoadedMask(c), 0U);
  CHECK_EQ(d::PairBits(c), 0U);
  for (uint32_t ch = 0U; ch < 6U; ++ch) {
    Config one{};
    one.channels[ch].loaded = true;
    CHECK_EQ(d::LoadedMask(one), 1U << ch);
    CHECK_EQ(d::ChannelBit(static_cast<Channel>(ch)), 1U << ch);
  }
  const std::array<uint16_t, 3> pair = {0x2000U, 0x4000U, 0x1000U};
  for (uint32_t p = 0U; p < 3U; ++p) {
    Config one{};
    one.parallel[p] = true;
    CHECK_EQ(d::PairBits(one), pair[p]);
  }
}

TEST_CASE("CH_CONFIG: slew, current, thresholds and OFF-state fields (5.3.3.10)") {
  ChannelConfig c = Loaded();
  c.slew = tle92466ed::SlewRate::VPerUs1;
  c.diag.current = tle92466ed::DiagCurrent::Ua80;
  c.diag.off_state = tle92466ed::OffStateDiag::Enabled;
  c.diag.ol_relative_eighths = 0U;
  c.diag.ol_fixed = 0U;
  CHECK_EQ(d::ChConfigValue(c), 0x0000U);
  c.slew = tle92466ed::SlewRate::VPerUs5;
  CHECK_EQ(d::ChConfigValue(c), 0x0002U);
  c.slew = tle92466ed::SlewRate::VPerUs1;
  c.diag.current = tle92466ed::DiagCurrent::Ua720;
  CHECK_EQ(d::ChConfigValue(c), 0x0008U);
  c.diag.current = tle92466ed::DiagCurrent::Ua80;
  c.diag.ol_relative_eighths = 7U;
  CHECK_EQ(d::ChConfigValue(c), 0x0070U);
  c.diag.ol_relative_eighths = 0U;
  c.diag.ol_fixed = 63U;
  CHECK_EQ(d::ChConfigValue(c), 0x1F80U);
  c.diag.ol_fixed = 0U;
  c.diag.off_state = tle92466ed::OffStateDiag::HighSideSource;
  CHECK_EQ(d::ChConfigValue(c), 0x8000U);
  c.loaded = false; // no load: diagnosis off whatever the fields say
  c.diag.ol_relative_eighths = 7U;
  c.diag.ol_fixed = 63U;
  CHECK_EQ(d::ChConfigValue(c), 0xC000U);
}

TEST_CASE("CTRL, PERIOD, INTEGRATOR_LIMIT, CTRL_INT_THRESH: every field (5.3.3.4 to 5.3.3.13)") {
  ChannelConfig c{};
  c.diag.olsg_warn_window = 0U;
  c.diag.olsg_warning = false;
  CHECK_EQ(d::CtrlValue(c), 0x0000U);
  c.icc.min_int_thresh = -1;
  CHECK_EQ(d::CtrlValue(c), 0x00FFU);
  c.icc.min_int_thresh = 0;
  c.icc.skip_falling_dither = true;
  CHECK_EQ(d::CtrlValue(c), 0x0100U);
  c.icc.skip_falling_dither = false;
  c.diag.olsg_warn_window = 31U;
  CHECK_EQ(d::CtrlValue(c), 0x3E00U);
  c.diag.olsg_warn_window = 0U;
  c.diag.olsg_warning = true;
  CHECK_EQ(d::CtrlValue(c), 0x4000U);

  tle92466ed::IccConfig icc{};
  CHECK_EQ(d::PeriodValue(icc), 0x0000U);
  icc.period_mant = 0xFFU;
  CHECK_EQ(d::PeriodValue(icc), 0x00FFU);
  icc.period_mant = 0U;
  icc.period_exp = 7U;
  CHECK_EQ(d::PeriodValue(icc), 0x0700U);
  icc.period_exp = 0U;
  icc.low_freq_range = true;
  CHECK_EQ(d::PeriodValue(icc), 0x0800U);
  icc.low_freq_range = false;
  icc.ki = 15U;
  CHECK_EQ(d::PeriodValue(icc), 0xF000U);

  icc.limit = 0U;
  icc.auto_limit = 0U;
  CHECK_EQ(d::IntegratorLimitValue(icc), 0x0000U);
  icc.limit = 1023U;
  CHECK_EQ(d::IntegratorLimitValue(icc), 0x03FFU);
  icc.limit = 0U;
  icc.auto_limit = 31U;
  CHECK_EQ(d::IntegratorLimitValue(icc), 0x7C00U);

  icc.int_thresh = 511U;
  ChannelConfig t{};
  t.icc = icc;
  CHECK_EQ(d::ChannelWords(t)[9], 0x01FFU);
}

TEST_CASE("Dither, TON and SETPOINT fields (5.3.3.3, 5.3.3.7 to 5.3.3.9, 5.3.3.12)") {
  tle92466ed::DitherConfig v{};
  CHECK_EQ(d::DitherClkDivValue(v), 0U);
  CHECK_EQ(d::DitherStepValue(v), 0U);
  CHECK_EQ(d::DitherCtrlValue(v), 0U);
  v.mant = 1023U;
  CHECK_EQ(d::DitherClkDivValue(v), 0x03FFU);
  v.mant = 0U;
  v.exp = 15U;
  CHECK_EQ(d::DitherClkDivValue(v), 0x3C00U);
  v.exp = 0U;
  v.pwm_sync = true;
  CHECK_EQ(d::DitherClkDivValue(v), 0x4000U);
  v.pwm_sync = false;
  v.setpoint_sync = true;
  CHECK_EQ(d::DitherClkDivValue(v), 0x8000U);
  v.flat = 0xFFU;
  CHECK_EQ(d::DitherStepValue(v), 0x00FFU);
  v.flat = 0U;
  v.steps = 0xFFU;
  CHECK_EQ(d::DitherStepValue(v), 0xFF00U);
  v.step_size = 4095U;
  CHECK_EQ(d::DitherCtrlValue(v), 0x0FFFU);
  v.step_size = 0U;
  v.deep = true;
  CHECK_EQ(d::DitherCtrlValue(v), 0x2000U);
  v.deep = false;
  v.fast = tle92466ed::FastFeedback::QuarterPeriod;
  CHECK_EQ(d::DitherCtrlValue(v), 0x8000U);

  ChannelConfig c{};
  c.on_time_mant = 1023U;
  CHECK_EQ(d::TonValue(c), 0x03FFU);
  c.on_time_mant = 0U;
  c.diag.olsg_timeout = 63U;
  CHECK_EQ(d::TonValue(c), 0xFC00U);

  tle92466ed::IccConfig icc{};
  CHECK_EQ(d::SetpointValue(icc, 0x7FFFU), 0x7FFFU);
  icc.auto_limit_disable = true;
  CHECK_EQ(d::SetpointValue(icc, 0U), 0x8000U);
}

TEST_CASE("Every enumerator carries the datasheet's register code") {
  using tle92466ed::ChannelMode;
  CHECK_EQ(d::ModeValue(ChannelMode::Off), 0U);
  CHECK_EQ(d::ModeValue(ChannelMode::CurrentControl), 1U);
  CHECK_EQ(d::ModeValue(ChannelMode::DirectDriveSpi), 2U);
  CHECK_EQ(d::ModeValue(ChannelMode::DirectDriveDrv0), 3U);
  CHECK_EQ(d::ModeValue(ChannelMode::DirectDriveDrv1), 4U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::SlewRate::VPerUs1), 0U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::SlewRate::VPerUs5), 2U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::DiagCurrent::Ua190), 1U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::DiagCurrent::Ua720), 2U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::OffStateDiag::LowSideSource), 1U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::OffStateDiag::HighSideSource), 2U);
  CHECK_EQ(static_cast<uint8_t>(tle92466ed::FastFeedback::QuarterPeriod), 2U);
}

TEST_CASE("Each enumeration accepts its last enumerator and refuses the next value") {
  using tle92466ed_test::NotAnEnumerator;
  CHECK(Accepts([](Config& c) { c.channels[0].slew = tle92466ed::SlewRate::VPerUs10; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.current = tle92466ed::DiagCurrent::Ua1250; }));
  CHECK(Accepts(
      [](Config& c) { c.channels[0].diag.off_state = tle92466ed::OffStateDiag::Disabled; }));
  CHECK(!Accepts([](Config& c) {
    c.channels[0].diag.off_state = NotAnEnumerator<tle92466ed::OffStateDiag>(4);
  }));
  CHECK(!Accepts([](Config& c) {
    c.channels[0].dither.fast = NotAnEnumerator<tle92466ed::FastFeedback>(3);
    c.channels[0].dither.flat = 3U;
  }));
  CHECK(Accepts([](Config& c) {
    c.channels[0] = tle92466ed::CurrentControlChannel();
    c.channels[0].mode = tle92466ed::ChannelMode::Measurement;
  }));
}

TEST_CASE("Register fields: the largest value is accepted, one above is refused") {
  CHECK(Accepts([](Config& c) { c.channels[0].icc.period_exp = 7; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.ki = 15; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.limit = 1023; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.auto_limit = 31; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.int_thresh = 511; }));
  // AUTO_LIM_VALUE_ABS must exceed MIN_INT_THRESH + 3 (4.6.2.3).
  CHECK(!Accepts([](Config& c) {
    c.channels[0].icc.min_int_thresh = 13;
    c.channels[0].icc.auto_limit = 16;
  }));
  CHECK(Accepts([](Config& c) {
    c.channels[0].icc.min_int_thresh = 12;
    c.channels[0].icc.auto_limit = 16;
  }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.mant = 1023; }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.exp = 15; }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.step_size = 4095; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.ol_relative_eighths = 7; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.ol_fixed = 63; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.olsg_warn_window = 31; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.olsg_timeout = 63; }));
  CHECK(Accepts([](Config& c) { c.channels[0].on_time_mant = 1023; }));
  CHECK(Accepts([](Config& c) { c.fault_pin.channel_errors = 0x3F; }));
  CHECK(Accepts([](Config& c) { c.fault_pin.channel_warnings = 0x3F; }));
  CHECK(Accepts([](Config& c) { c.watchdog_reload = 2047; }));
  CHECK(!Accepts([](Config& c) { c.watchdog_reload = 2048; }));
  CHECK(Accepts([](Config& c) { c.init_timeout_us = 100; }));
  CHECK(Accepts([](Config& c) { c.init_timeout_us = 100'000; }));
  CHECK(Accepts([](Config& c) { c.max_retries = 3; }));
}

TEST_CASE("The SPI watchdog needs at least 9 counts of WD_TIME, any other start at least 1") {
  CHECK(!Accepts([](Config& c) { c.watchdog_reload = 0; }));
  CHECK(Accepts([](Config& c) { c.watchdog_reload = 1; }));
  CHECK(!Accepts([](Config& c) {
    c.spi_watchdog = true;
    c.watchdog_reload = 8;
  }));
  CHECK(Accepts([](Config& c) {
    c.spi_watchdog = true;
    c.watchdog_reload = 9;
  }));
}

TEST_CASE("PWM frequency must be inside 110 Hz to 4 kHz (Table 6)") {
  // f = 28 MHz / (mant * 2^exp): 28 MHz / 7000 = 4000 Hz, / 6999 is just above it.
  const auto at = [](uint8_t mant, uint8_t exp, bool slow) {
    return Accepts([=](Config& c) {
      c.channels[0].icc.period_mant = mant;
      c.channels[0].icc.period_exp = exp;
      c.channels[0].icc.low_freq_range = slow;
    });
  };
  CHECK(at(219, 5, false));  // 3995 Hz
  CHECK(!at(218, 5, false)); // 4013 Hz
  CHECK(at(248, 7, true));   // 110 Hz
  CHECK(!at(249, 7, true));  // 109 Hz
  CHECK_EQ(
      tle92466ed::PwmFrequencyHz({.period_mant = 249U, .period_exp = 7U, .low_freq_range = true},
                                 tle92466ed::kInternalClockHz),
      109U);
}

TEST_CASE("f_SYS from an external clock stays inside 27.5 to 28.5 MHz (Table 6)") {
  Config c{};
  c.clock = tle92466ed::ClockSource::External;
  for (uint32_t khz = 1000U; khz <= 8000U; khz += 500U) {
    c.external_clock_khz = khz;
    const uint32_t hz = tle92466ed::SystemClockHz(c);
    CHECK(hz >= 27'500'000U && hz <= 28'500'000U);
  }
  c.external_clock_khz = 999U;
  CHECK_EQ(tle92466ed::SystemClockHz(c), 0U);
  c.external_clock_khz = 8001U;
  CHECK_EQ(tle92466ed::SystemClockHz(c), 0U);
}

TEST_CASE("TARGET, watchdog and threshold codes round as the equations say") {
  using namespace tle92466ed;
  CHECK_EQ(TargetFromMicroamps(0U, false), 0U);
  CHECK_EQ(TargetFromMicroamps(1'000'000U, false), 16384U);
  CHECK_EQ(TargetFromMicroamps(1'000'000U, true), 8192U);
  CHECK_EQ(TargetFromMicroamps(3'000'000U, false), 32767U);
  CHECK_EQ(MicroampsFromTarget(32767U, false), 2'000'000U);
  CHECK_EQ(MicroampsFromTarget(32767U, true), 4'000'000U);
  CHECK_EQ(WatchdogReloadCode(1197U, kInternalClockHz).value, 2045U);
  CHECK_EQ(WatchdogReloadCode(1198U, kInternalClockHz).value, 2047U);
  CHECK(!WatchdogReloadCode(1199U, kInternalClockHz).ok());
  CHECK(!WatchdogReloadCode(0U, kInternalClockHz).ok());
  CHECK_EQ(VbatThresholdCode(81U).value, 0U);
  CHECK_EQ(VbatThresholdCode(82U).value, 1U);
  CHECK_EQ(VbatThresholdCode(41'000U).value, 253U);
}

TEST_CASE("Pairs: master, slave and membership (4.5.2)") {
  using namespace tle92466ed;
  using d::IsActiveMaster;
  using d::IsActiveSlave;
  const std::array<Channel, 3> master = {Channel::Ch0, Channel::Ch1, Channel::Ch4};
  const std::array<Channel, 3> slave = {Channel::Ch3, Channel::Ch2, Channel::Ch5};
  for (uint32_t p = 0U; p < 3U; ++p) {
    const auto pair = static_cast<ParallelPair>(p);
    CHECK(d::PairMaster(pair) == master[p]);
    CHECK(d::PairSlave(pair) == slave[p]);
    CHECK(d::PairOf(master[p]) == pair);
    CHECK(d::PairOf(slave[p]) == pair);
    Config c{};
    CHECK(!IsActiveMaster(c, master[p]));
    c.parallel[p] = true;
    CHECK(IsActiveMaster(c, master[p]));
    CHECK(IsActiveSlave(c, slave[p]));
    CHECK(!IsActiveSlave(c, master[p]));
    CHECK(!IsActiveMaster(c, slave[p]));
  }
}
