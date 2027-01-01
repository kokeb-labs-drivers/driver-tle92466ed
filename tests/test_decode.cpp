// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_decode.cpp
 * @brief What the driver reads back: where each register field sits, how the status, pin, supply
 * and feedback words are converted, and that a report with nothing in it claims nothing.
 */
#include <array>
#include <cstdint>

#include "test_harness.hpp"
#include "test_rig.hpp"
#include "tle92466ed.hpp"

using tle92466ed::Error;
namespace d = tle92466ed::detail;
namespace reg = tle92466ed::reg;

TEST_CASE("each register field sits at the position of its table (section 5.3)") {
  CHECK_EQ(reg::VbatUvTh::kMask, 0xFFU);
  CHECK_EQ(reg::VbatOvTh::kMask, 0xFF00U);
  CHECK_EQ(reg::WdTime::kMask, 0x7FFU);
  CHECK_EQ(reg::PllFbDiv::kMask, 0x1FFU);
  CHECK_EQ(reg::PllRefDiv::kMask, 0x7E00U);
  CHECK_EQ(reg::IcVersion::kMask, 0xFFU);
  CHECK_EQ(reg::IcManufacturer::kMask, 0xFF00U);
  CHECK_EQ(reg::Target::kMask, 0x7FFFU);
  CHECK_EQ(reg::MinIntThresh::kMask, 0xFFU);
  CHECK_EQ(reg::OlsgWarnWindow::kMask, 0x3E00U);
  CHECK_EQ(reg::PeriodMant::kMask, 0xFFU);
  CHECK_EQ(reg::PeriodExp::kMask, 0x700U);
  CHECK_EQ(reg::PwmCtrlParam::kMask, 0xF000U);
  CHECK_EQ(reg::LimValueAbs::kMask, 0x3FFU);
  CHECK_EQ(reg::AutoLimValueAbs::kMask, 0x7C00U);
  CHECK_EQ(reg::DitherMant::kMask, 0x3FFU);
  CHECK_EQ(reg::DitherExp::kMask, 0x3C00U);
  CHECK_EQ(reg::DitherFlat::kMask, 0xFFU);
  CHECK_EQ(reg::DitherSteps::kMask, 0xFF00U);
  CHECK_EQ(reg::DitherStepSize::kMask, 0xFFFU);
  CHECK_EQ(reg::FastMeas::kMask, 0xC000U);
  CHECK_EQ(reg::SlewRate::kMask, 0x3U);
  CHECK_EQ(reg::IDiag::kMask, 0xCU);
  CHECK_EQ(reg::OlTh::kMask, 0x70U);
  CHECK_EQ(reg::OlThFixed::kMask, 0x1F80U);
  CHECK_EQ(reg::OffDiagCh::kMask, 0xC000U);
  CHECK_EQ(reg::ChMode::kMask, 0xFU);
  CHECK_EQ(reg::TonMant::kMask, 0x3FFU);
  CHECK_EQ(reg::OlsgTimeout::kMask, 0xFC00U);
  CHECK_EQ(reg::IntThresh::kMask, 0x1FFU);
  CHECK_EQ(reg::TpMant::kMask, 0x7FFU);
  CHECK_EQ(reg::ToMant::kMask, 0x3FF800U);
  CHECK_EQ(reg::VbatAvgMant::kMask, 0x7FFU);
  CHECK_EQ(reg::FbExp::kMask, 0xF000U);
  CHECK_EQ(reg::DitherQuadCnt::kMask, 0x30000U);
  CHECK_EQ(reg::DitherPeriodCnt::kMask, 0xC0000U);
  CHECK_EQ(reg::IAvgMant::kMask, 0xFFFU);
  CHECK_EQ(reg::IMin::kMask, 0x3FFU);
  CHECK_EQ(reg::IMax::kMask, 0xFFC00U);
  CHECK_EQ(reg::PMin::kMask, 0x3FFU);
  CHECK_EQ(reg::PMax::kMask, 0xFFC00U);
  CHECK_EQ(reg::VioRaw::kMask, 0x7FFU);
  CHECK_EQ(reg::VddRaw::kMask, 0x3FF800U);
  CHECK_EQ(reg::TempRaw::kMask, 0x7FFU);
  CHECK_EQ(reg::VbatRaw::kMask, 0x3FF800U);
}

TEST_CASE("exactly the addresses of Tables 19, 24 and 25 are registers") {
  // Table 19: 0x00 to 0x19 without 0x01, 0x0D to 0x0F and 0x13 to 0x15; SFF_BIST; 0x200 to 0x207.
  std::array<bool, 0x400> listed{};
  for (uint32_t a = 0U; a <= 0x19U; ++a) {
    const bool gap = (a == 0x01U) || (a >= 0x0DU && a <= 0x0FU) || (a >= 0x13U && a <= 0x15U);
    listed[a] = !gap;
  }
  listed[reg::kSffBist] = true;
  for (uint32_t a = reg::kIcvid; a <= 0x207U; ++a) {
    listed[a] = true;
  }
  // Tables 24 and 25: six channel bases; control at 0x0 to 0x7 and 0xC to 0xE, feedback 0x200 up.
  for (const uint32_t base : {0x20U, 0x30U, 0x40U, 0x50U, 0x60U, 0x70U}) {
    for (uint32_t offset = 0U; offset <= 0xEU; ++offset) {
      listed[base + offset] = (offset <= 0x7U) || (offset >= 0xCU);
    }
    for (uint32_t offset = 0U; offset <= 0x6U; ++offset) {
      listed[0x200U + base + offset] = true;
    }
  }
  uint32_t wrong = 0U;
  for (uint32_t a = 0U; a < listed.size(); ++a) {
    wrong += (reg::IsRegister(static_cast<uint16_t>(a)) != listed[a]) ? 1U : 0U;
  }
  CHECK_EQ(wrong, 0U);
}

TEST_CASE("a report with nothing in it claims nothing") {
  const tle92466ed::ChannelFaults c{};
  CHECK(!c.olsg && !c.open_load && !c.overcurrent && !c.short_to_ground && !c.overtemperature);
  CHECK(!c.pwm_regulation && !c.current_regulation && !c.overtemperature_warning);
  CHECK(!c.olsg_warning && !c.olsg_check_skipped);
  const tle92466ed::Faults f{};
  for (uint32_t g = 0U; g < 3U; ++g) {
    CHECK(f.global[g] == 0U && f.errors[g] == 0U && f.warnings[g] == 0U);
  }
  const tle92466ed::DeviceStatus s{};
  CHECK(!s.init_done && !s.spi_watchdog_error && !s.clock_fault && !s.central_ot_error);
  CHECK(!s.central_ot_warning && !s.reset_event && !s.power_on_event && !s.data_error);
  CHECK(!s.supply_external && !s.supply_internal);
  CHECK(s.error_groups == 0U && s.warning_groups == 0U && s.check_skipped_groups == 0U);
  CHECK_EQ(s.raw, 0U);
  const tle92466ed::SupplyReadings v{};
  CHECK(v.vio_mv == 0U && v.vdd_mv == 0U && v.vbat_mv == 0U && v.temperature_mc == 0);
  const tle92466ed::PinStatus p{};
  CHECK(!p.drv0 && !p.drv1 && !p.enable && !p.fault && !p.faultn_high);
  const tle92466ed::BistResult b{};
  CHECK(!b.passed && !b.uncorrectable_tested && !b.correctable_tested);
  const tle92466ed::ChipId id{};
  CHECK(id.words[0] == 0U && id.words[1] == 0U && id.words[2] == 0U);
  const tle92466ed::ChannelFeedback fb{};
  CHECK(fb.average_current_ua == 0 && fb.duty_permyriad == 0U && fb.vbat_mv == 0U);
  CHECK(fb.period_us == 0U && fb.min_current_ua == 0 && fb.max_current_ua == 0);
  CHECK(fb.min_pwm_period_ns == 0U && fb.max_pwm_period_ns == 0U);
  CHECK(fb.period_count == 0U && fb.quad_count == 0U);
  const tle92466ed::BusDiagnostics n{};
  CHECK(n.frames == 0U && n.retries == 0U && n.rejected_replies == 0U && n.resyncs == 0U);
}

TEST_CASE("FB_STAT summarises the channel groups in three three-bit fields") {
  const auto s = d::DecodeStatus((0x5U << 14U) | (0x6U << 3U) | 0x3U);
  CHECK_EQ(s.error_groups, 5U);
  CHECK_EQ(s.check_skipped_groups, 6U);
  CHECK_EQ(s.warning_groups, 3U);
}

TEST_CASE("the supply words convert with the factors of sections 5.3.2.22 and 5.3.2.23") {
  const auto s = d::DecodeSupply((1000U << 11U) | 2000U, 2047U << 11U);
  CHECK_EQ(s.vio_mv, 6906U);
  CHECK_EQ(s.vdd_mv, 3453U);
  CHECK_EQ(s.vbat_mv, 41470U);
  CHECK_EQ(s.temperature_mc, 511'875);
}

TEST_CASE("the feedback words convert with Equations 18 to 22, 30 and 31") {
  constexpr uint32_t kHz = 8'000'000U;
  const uint32_t period = 1000U;
  const auto r =
      d::DecodeFeedback({(250U << 11U) | period, (2U << 18U) | (1U << 16U) | (3U << 12U) | 500U,
                         0x0800U, (0x1FFU << 10U) | 0x200U, (100U << 10U) | 50U},
                        kHz);
  REQUIRE(r.ok());
  CHECK_EQ(r.value.duty_permyriad, 2500U);
  CHECK_EQ(r.value.average_current_ua, -8'192'000);
  CHECK_EQ(r.value.vbat_mv, 20'735U);
  CHECK_EQ(r.value.period_us, 1000U);
  CHECK_EQ(r.value.max_current_ua, 4'000'000);
  CHECK_EQ(r.value.min_current_ua, -4'007'827);
  CHECK_EQ(r.value.min_pwm_period_ns, 1'600'000U);
  CHECK_EQ(r.value.max_pwm_period_ns, 3'200'000U);
  CHECK_EQ(r.value.period_count, 2U);
  CHECK_EQ(r.value.quad_count, 1U);
  const auto full = d::DecodeFeedback({(1001U << 11U) | period, 0U, 0U, 0U, 0U}, kHz);
  CHECK_EQ(full.value.duty_permyriad, 10'000U);
  CHECK(d::DecodeFeedback({0U, 0U, 0U, 0U, 0U}, kHz).error == Error::NotReady);
  CHECK(d::DecodeFeedback({period, 0U, 0U, 0U, 0U}, 0U).error == Error::NotReady);
}

TEST_CASE("a rejected reply carries no data") {
  constexpr uint32_t kMosi = 0x1234'5678U;
  for (const uint32_t miso : {uint32_t{0U}, uint32_t{0xFFFFFFFFU}, uint32_t{kMosi}}) {
    const auto r = d::DecodeReply(miso, kMosi, d::Width::Bits16, false);
    CHECK(r.error == Error::NoDevice);
    CHECK_EQ(r.data, 0U);
  }
  const uint32_t good = d::Reply16(0xABCDU, false, 0U);
  const auto bad_crc = d::DecodeReply(good ^ 0x0100'0000U, kMosi, d::Width::Bits16, false);
  CHECK(bad_crc.error == Error::Crc);
  CHECK_EQ(bad_crc.data, 0U);
  for (const auto& r :
       {d::DecodeReply(good, kMosi, d::Width::Bits22, false),
        d::DecodeReply(good, kMosi, d::Width::Bits16, true),
        d::DecodeReply(d::Reply16(1U, false, 1U), kMosi, d::Width::Bits16, false)}) {
    CHECK(r.error != Error::Ok);
    CHECK_EQ(r.data, 0U);
  }
}

TEST_CASE("the timing and clock limits are the datasheet's") {
  CHECK_EQ(tle92466ed::kPairCount, 3U);
  CHECK_EQ(tle92466ed::kMaxPwmHz, 4000U);
  CHECK_EQ(tle92466ed::kResetPulseUs, 1000U);
  CHECK_EQ(tle92466ed::kPollIntervalUs, 100U);
  CHECK_EQ(tle92466ed::PllFbDiv(0U), 0U);
  CHECK_EQ(tle92466ed::PllFbDiv(8000U), 56U);
  CHECK_EQ(tle92466ed::PllFbDiv(1500U), 37U);
  CHECK_EQ(d::kChannelCompare.size(), 11U);
  constexpr std::array<uint16_t, 11> kRead = {0x000FU, 0x1FFFU, 0x7FFFU, 0xFFFFU, 0x7FFFU, 0xFFFFU,
                                              0xFFFFU, 0xEFFFU, 0xFFFFU, 0x01FFU, 0xFFFFU};
  CHECK(d::kChannelCompare == kRead);
}
