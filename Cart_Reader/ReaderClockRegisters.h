// SPDX-License-Identifier: GPL-3.0-or-later
// Fixed preset subset of Etherkit Si5351Arduino 2.2.0 si5351.h
// Copyright (C) 2015-2019 Jason Milldrum and Dana H. Myers.
// Register definitions derived from clk-si5351.h by Sebastian Hesselbarth
// and Rabeeh Khoury. Checked against the portable library in R40.
#pragma once
#define SI5351_BUS_BASE_ADDR            0x60
#define SI5351_XTAL_FREQ                25000000
#define SI5351_PLL_FIXED                80000000000ULL
#define SI5351_FREQ_MULT                100ULL
#define SI5351_CLKOUT_MIN_FREQ          4000
#define SI5351_DEVICE_STATUS            0
#define SI5351_INTERRUPT_STATUS         1
#define SI5351_STATUS_SYS_INIT          (1<<7)
#define SI5351_OUTPUT_ENABLE_CTRL       3
#define SI5351_CLK0_CTRL                16
#define SI5351_CLK_INTEGER_MODE         (1<<6)
#define SI5351_CLK_PLL_SELECT           (1<<5)
#define SI5351_PLLA_PARAMETERS          26
#define SI5351_PLLB_PARAMETERS          34
#define SI5351_CLK0_PARAMETERS          42
#define SI5351_VXCO_PARAMETERS_LOW      162
#define SI5351_PLL_RESET                177
#define SI5351_PLL_RESET_B              (1<<7)
#define SI5351_PLL_RESET_A              (1<<5)
#define SI5351_CRYSTAL_LOAD             183
#define SI5351_CRYSTAL_LOAD_MASK        (3<<6)
#define SI5351_CRYSTAL_LOAD_8PF         (2<<6)
#define RFRAC_DENOM 1000000ULL
enum si5351_clock {SI5351_CLK0, SI5351_CLK1, SI5351_CLK2};
enum si5351_pll {SI5351_PLLA, SI5351_PLLB};
