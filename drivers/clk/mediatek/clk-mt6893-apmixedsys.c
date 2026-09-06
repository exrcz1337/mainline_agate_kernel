// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2026 mainlineagate contributors
 * Generated MT6893 APMIXED Clock Driver
 */

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include "clk-mtk.h"
#include "clk-pll.h"
#include <dt-bindings/clock/mt6893-clk.h>

#define MT6893_PLL_FMAX		(3800UL * 1000000UL)
#define MT6893_PLL_FMIN		(1500UL * 1000000UL)
#define MT6893_INTEGER_BITS	8

#define PLL(_id, _name, _reg, _pwr_reg, _en_mask, _flags,		\
			_rst_bar_mask, _pcwbits, _pd_reg, _pd_shift,	\
			_tuner_reg, _tuner_en_reg, _tuner_en_bit,	\
			_pcw_reg, _pcw_shift, _pcw_chg_reg,		\
			_en_reg, _pll_en_bit) {				\
		.id = _id,						\
		.name = _name,						\
		.reg = _reg,						\
		.pwr_reg = _pwr_reg,					\
		.en_mask = _en_mask,					\
		.flags = _flags,					\
		.rst_bar_mask = _rst_bar_mask,				\
		.fmax = MT6893_PLL_FMAX,				\
		.fmin = MT6893_PLL_FMIN,				\
		.pcwbits = _pcwbits,					\
		.pcwibits = MT6893_INTEGER_BITS,			\
		.pd_reg = _pd_reg,					\
		.pd_shift = _pd_shift,					\
		.tuner_reg = _tuner_reg,				\
		.tuner_en_reg = _tuner_en_reg,				\
		.tuner_en_bit = _tuner_en_bit,				\
		.pcw_reg = _pcw_reg,					\
		.pcw_shift = _pcw_shift,				\
		.pcw_chg_reg = _pcw_chg_reg,				\
		.en_reg = _en_reg,					\
		.pll_en_bit = _pll_en_bit,				\
	}

#define PLL_B(_id, _name, _reg, _pwr_reg, _en_mask, _flags,		\
			_rst_bar_mask, _pcwbits, _pd_reg, _pd_shift,	\
			_tuner_reg, _tuner_en_reg, _tuner_en_bit,	\
			_pcw_reg, _pcw_shift)				\
		PLL(_id, _name, _reg, _pwr_reg, _en_mask, _flags,	\
			_rst_bar_mask, _pcwbits, _pd_reg, _pd_shift,	\
			_tuner_reg, _tuner_en_reg, _tuner_en_bit,	\
			_pcw_reg, _pcw_shift, 0, 0, 0)

static const struct mtk_pll_data plls[] = {
	PLL_B(CLK_APMIXED_ARMPLL_LL, "armpll_ll", 0x208, 0x214, 0,
	      0, BIT(0), 22, 0x020c, 24,
	      0, 0, 0, 0x20c, 0),
	PLL_B(CLK_APMIXED_ARMPLL_BL0, "armpll_bl0", 0x218, 0x224, 0,
	      0, BIT(0), 22, 0x021c, 24,
	      0, 0, 0, 0x21c, 0),
	PLL_B(CLK_APMIXED_ARMPLL_BL1, "armpll_bl1", 0x228, 0x234, 0,
	      0, BIT(0), 22, 0x022c, 24,
	      0, 0, 0, 0x22c, 0),
	PLL_B(CLK_APMIXED_ARMPLL_BL2, "armpll_bl2", 0x238, 0x244, 0,
	      0, BIT(0), 22, 0x023c, 24,
	      0, 0, 0, 0x23c, 0),
	PLL_B(CLK_APMIXED_ARMPLL_BL3, "armpll_bl3", 0x248, 0x254, 0,
	      0, BIT(0), 22, 0x024c, 24,
	      0, 0, 0, 0x24c, 0),
	PLL_B(CLK_APMIXED_CCIPLL, "ccipll", 0x258, 0x264, 0,
	      0, BIT(0), 22, 0x025c, 24,
	      0, 0, 0, 0x25c, 0),
	PLL_B(CLK_APMIXED_MAINPLL, "mainpll", 0x340, 0x34c, 0xff000000,
	      HAVE_RST_BAR | PLL_AO, BIT(23), 22, 0x0344, 24,
	      0, 0, 0, 0x344, 0),
	PLL_B(CLK_APMIXED_UNIVPLL, "univpll", 0x308, 0x314, 0xff000000,
	      HAVE_RST_BAR, BIT(23), 22, 0x030c, 24,
	      0, 0, 0, 0x30c, 0),
	PLL_B(CLK_APMIXED_MSDCPLL, "msdcpll", 0x350, 0x35c, 0,
	      0, BIT(0), 22, 0x0354, 24,
	      0, 0, 0, 0x354, 0),
	PLL_B(CLK_APMIXED_MMPLL, "mmpll", 0x360, 0x36c, 0xff000000,
	      HAVE_RST_BAR, BIT(23), 22, 0x0364, 24,
	      0, 0, 0, 0x364, 0),
	PLL_B(CLK_APMIXED_ADSPPLL, "adsppll", 0x370, 0x37c, 0,
	      0, BIT(0), 22, 0x0374, 24,
	      0, 0, 0, 0x374, 0),
	PLL_B(CLK_APMIXED_MFGPLL, "mfgpll", 0x268, 0x274, 0,
	      0, BIT(0), 22, 0x026c, 24,
	      0, 0, 0, 0x26c, 0),
	PLL_B(CLK_APMIXED_TVDPLL, "tvdpll", 0x380, 0x38c, 0,
	      0, BIT(0), 22, 0x0384, 24,
	      0, 0, 0, 0x384, 0),
	PLL_B(CLK_APMIXED_APLL1, "apll1", 0x318, 0x328, 0,
	      0, BIT(0), 32, 0x031c, 24,
	      0x040, 0x00c, 0, 0x320, 0),
	PLL_B(CLK_APMIXED_APLL2, "apll2", 0x32c, 0x33c, 0,
	      0, BIT(0), 32, 0x0330, 24,
	      0x044, 0x00c, 5, 0x334, 0),
	PLL_B(CLK_APMIXED_MPLL, "mpll", 0x390, 0x39c, 0,
	      0, BIT(0), 22, 0x0394, 24,
	      0, 0, 0, 0x394, 0),
	PLL_B(CLK_APMIXED_APUPLL, "apupll", 0x3a0, 0x3ac, 0,
	      0, BIT(0), 22, 0x03a4, 24,
	      0, 0, 0, 0x3a4, 0),
};

static int clk_mt6893_apmixed_probe(struct platform_device *pdev)
{
	struct clk_hw_onecell_data *clk_data;
	struct device_node *node = pdev->dev.of_node;
	int r;

	clk_data = mtk_alloc_clk_data(CLK_APMIXED_NR_CLK);
	if (!clk_data)
		return -ENOMEM;

	r = mtk_clk_register_plls(&pdev->dev, plls, ARRAY_SIZE(plls), clk_data);
	if (r) {
		mtk_free_clk_data(clk_data);
		return r;
	}

	return of_clk_add_hw_provider(node, of_clk_hw_onecell_get, clk_data);
}

static const struct of_device_id of_match_clk_mt6893_apmixed[] = {
	{ .compatible = "mediatek,mt6893-apmixedsys", },
	{}
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6893_apmixed);

static struct platform_driver clk_mt6893_apmixed_drv = {
	.probe = clk_mt6893_apmixed_probe,
	.driver = {
		.name = "clk-mt6893-apmixed",
		.of_match_table = of_match_clk_mt6893_apmixed,
	},
};
builtin_platform_driver(clk_mt6893_apmixed_drv);

MODULE_DESCRIPTION("MediaTek MT6893 apmixed clocks driver");
MODULE_LICENSE("GPL");
