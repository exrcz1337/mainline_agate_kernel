// SPDX-License-Identifier: GPL-2.0-only
/*
 * Xiaomi 11T (agate) — k11t_42_02_0a panel driver
 * Panel: BOE/CSOT AMOLED 6.67" FHD+ (1080x2400) 120Hz, DSC 1.0
 * MIPI DSI Command mode, DSC single port
 *
 * Ported from vendor BSP panel-k11t-42-02-0a-dsc-cmd.c to mainline DRM framework.
 * Copyright (c) 2026 mainlineagate contributors
 * Reference: Xiaomi BSP agate-s-oss (GPL-2.0)
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_graph.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_connector.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>

#include <video/mipi_display.h>

struct k11t_panel {
	struct device		*dev;
	struct drm_panel	 panel;
	struct mipi_dsi_device	*dsi;
	struct backlight_device	*backlight;

	struct gpio_desc	*reset_gpio;
	struct gpio_desc	*dvdd_gpio;
	struct gpio_desc	*te_gpio;

	bool prepared;
	bool enabled;
};

static inline struct k11t_panel *to_k11t(struct drm_panel *panel)
{
	return container_of(panel, struct k11t_panel, panel);
}

#define dsi_dcs_write_seq(dsi, seq...)				\
	do {							\
		static const u8 d[] = { seq };			\
		int ret;					\
		ret = mipi_dsi_dcs_write_buffer(dsi, d, ARRAY_SIZE(d)); \
		if (ret < 0)					\
			return ret;				\
	} while (0)

static int k11t_panel_init(struct k11t_panel *ctx)
{
	struct mipi_dsi_device *dsi = ctx->dsi;
	int ret;

	/* Vendor page unlock */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00);
	dsi_dcs_write_seq(dsi, 0x6F, 0x1A);
	dsi_dcs_write_seq(dsi, 0xD4, 0x00);
	dsi_dcs_write_seq(dsi, 0x6F, 0x1B);
	dsi_dcs_write_seq(dsi, 0xD4, 0x87, 0xFF);
	dsi_dcs_write_seq(dsi, 0x57, 0x00);

	/* Calibrate round cmds */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07);
	dsi_dcs_write_seq(dsi, 0xC0, 0x01, 0x08);
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00);
	dsi_dcs_write_seq(dsi, 0x6F, 0x19);
	dsi_dcs_write_seq(dsi, 0xD4, 0x00);
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07);
	dsi_dcs_write_seq(dsi, 0xC0, 0x01, 0x02);

	/*
	 * DSC 1.0 settings:
	 * slice_width=540, slice_height=40, bpp=8, bpc=10
	 * RC parameters from vendor init_setting[] 0x91 payload
	 */
	dsi_dcs_write_seq(dsi, 0x90, 0x01);
	dsi_dcs_write_seq(dsi, 0x91,
			  0x89, 0x28, 0x00, 0x28, 0xC2, 0x00,
			  0x03, 0x1C, 0x05, 0x2D, 0x00, 0x0F,
			  0x02, 0x77, 0x01, 0x46, 0x10, 0xF0);
	dsi_dcs_write_seq(dsi, 0x03, 0x01);
	dsi_dcs_write_seq(dsi, 0x2C);

	/* Dimming ON (gradual brightness transition) */
	dsi_dcs_write_seq(dsi, 0x53, 0x28);

	/* Dimming speed */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00);
	dsi_dcs_write_seq(dsi, 0x6F, 0x02);
	dsi_dcs_write_seq(dsi, 0xB2, 0x08, 0x08);

	/* TE signal ON */
	dsi_dcs_write_seq(dsi, MIPI_DCS_SET_TEAR_ON, 0x00);

	/* CASET: columns 0..1079 */
	dsi_dcs_write_seq(dsi, MIPI_DCS_SET_COLUMN_ADDRESS,
			  0x00, 0x00, 0x04, 0x37);
	/* RASET: rows 0..2399 */
	dsi_dcs_write_seq(dsi, MIPI_DCS_SET_PAGE_ADDRESS,
			  0x00, 0x00, 0x09, 0x5F);

	/* Frame Rate: 60Hz default (0x01), 120Hz = 0x02 */
	dsi_dcs_write_seq(dsi, 0x2F, 0x01);

	/* MIPI Speed = 416Mbps */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01);
	dsi_dcs_write_seq(dsi, 0xC3,
			  0x8A, 0x01, 0x8C, 0xD0, 0x20, 0x01, 0x00);

	/* Round corners ON */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07);
	dsi_dcs_write_seq(dsi, 0xC0, 0x01, 0x02);

	/* Error flag: active low */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00);
	dsi_dcs_write_seq(dsi, 0xBE, 0x0E, 0x0B);
	dsi_dcs_write_seq(dsi, 0x6F, 0x05);
	dsi_dcs_write_seq(dsi, 0xBE, 0x88);

	/* DDIC FD enable */
	dsi_dcs_write_seq(dsi, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01);
	dsi_dcs_write_seq(dsi, 0xCE, 0x0C);

	/* Sleep Out */
	ret = mipi_dsi_dcs_exit_sleep_mode(dsi);
	if (ret < 0)
		return ret;
	msleep(120);

	/* Display On */
	ret = mipi_dsi_dcs_set_display_on(dsi);
	if (ret < 0)
		return ret;

	return 0;
}

static int k11t_panel_prepare(struct drm_panel *panel)
{
	struct k11t_panel *ctx = to_k11t(panel);
	int ret;

	if (ctx->prepared)
		return 0;

	/* Power on DVDD (1.8V / 3.0V camera+panel VCI) */
	if (ctx->dvdd_gpio) {
		gpiod_set_value_cansleep(ctx->dvdd_gpio, 1);
		usleep_range(5000, 6000);
	}

	/* Reset pulse: high -> low -> high */
	if (ctx->reset_gpio) {
		gpiod_set_value_cansleep(ctx->reset_gpio, 1);
		usleep_range(5000, 6000);
		gpiod_set_value_cansleep(ctx->reset_gpio, 0);
		usleep_range(5000, 6000);
		gpiod_set_value_cansleep(ctx->reset_gpio, 1);
		usleep_range(5000, 6000);
	}

	ret = k11t_panel_init(ctx);
	if (ret < 0) {
		dev_err(ctx->dev, "failed to init panel: %d\n", ret);
		goto err_gpio;
	}

	ctx->prepared = true;
	return 0;

err_gpio:
	if (ctx->reset_gpio)
		gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	if (ctx->dvdd_gpio)
		gpiod_set_value_cansleep(ctx->dvdd_gpio, 0);
	return ret;
}

static int k11t_panel_unprepare(struct drm_panel *panel)
{
	struct k11t_panel *ctx = to_k11t(panel);

	if (!ctx->prepared)
		return 0;

	mipi_dsi_dcs_set_display_off(ctx->dsi);
	mipi_dsi_dcs_enter_sleep_mode(ctx->dsi);
	msleep(120);

	if (ctx->reset_gpio)
		gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	if (ctx->dvdd_gpio)
		gpiod_set_value_cansleep(ctx->dvdd_gpio, 0);

	ctx->prepared = false;
	return 0;
}

static int k11t_panel_enable(struct drm_panel *panel)
{
	struct k11t_panel *ctx = to_k11t(panel);

	ctx->enabled = true;
	return 0;
}

static int k11t_panel_disable(struct drm_panel *panel)
{
	struct k11t_panel *ctx = to_k11t(panel);

	ctx->enabled = false;
	return 0;
}

/*
 * Video timing for 60Hz mode.
 * Source: vendor lcm ext params (default_mode) + DTS stdout-path 921600n8
 * Pixel clock = htotal * vtotal * fps
 * htotal = 1080 + 28 + 4 + 44 = 1156 (hbp=28, hsa=4, hfp=44)
 * vtotal = 2400 + 8 + 4 + 20 = 2432  (vbp=8, vsa=4, vfp=20)
 * pclk = 1156 * 2432 * 60 / 1000 ≈ 168633 kHz -> use 168633
 */
static const struct drm_display_mode k11t_mode_60hz = {
	.clock		= 168633,
	.hdisplay	= 1080,
	.hsync_start	= 1080 + 44,
	.hsync_end	= 1080 + 44 + 4,
	.htotal		= 1080 + 44 + 4 + 28,
	.vdisplay	= 2400,
	.vsync_start	= 2400 + 20,
	.vsync_end	= 2400 + 20 + 4,
	.vtotal		= 2400 + 20 + 4 + 8,
	.type		= DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

/*
 * 120Hz mode (OSC 127.9525 MHz, MIPI 416 Mbps)
 * pclk = 1156 * 2432 * 120 / 1000 ≈ 337266 kHz
 */
static const struct drm_display_mode k11t_mode_120hz = {
	.clock		= 337266,
	.hdisplay	= 1080,
	.hsync_start	= 1080 + 44,
	.hsync_end	= 1080 + 44 + 4,
	.htotal		= 1080 + 44 + 4 + 28,
	.vdisplay	= 2400,
	.vsync_start	= 2400 + 20,
	.vsync_end	= 2400 + 20 + 4,
	.vtotal		= 2400 + 20 + 4 + 8,
	.type		= DRM_MODE_TYPE_DRIVER,
};

static int k11t_panel_get_modes(struct drm_panel *panel,
				struct drm_connector *connector)
{
	struct drm_display_mode *mode;
	int count = 0;

	/* 60 Hz preferred */
	mode = drm_mode_duplicate(connector->dev, &k11t_mode_60hz);
	if (!mode)
		return -ENOMEM;
	drm_mode_set_name(mode);
	drm_mode_probed_add(connector, mode);
	count++;

	/* 120 Hz */
	mode = drm_mode_duplicate(connector->dev, &k11t_mode_120hz);
	if (!mode)
		return -ENOMEM;
	drm_mode_set_name(mode);
	drm_mode_probed_add(connector, mode);
	count++;

	connector->display_info.width_mm  = 71;  /* 6.67" panel */
	connector->display_info.height_mm = 158;

	/* DSC 1.0 compressed (3:1 for FHD+) */
	connector->display_info.bpc = 10;

	return count;
}

static const struct drm_panel_funcs k11t_panel_funcs = {
	.prepare	= k11t_panel_prepare,
	.unprepare	= k11t_panel_unprepare,
	.enable		= k11t_panel_enable,
	.disable	= k11t_panel_disable,
	.get_modes	= k11t_panel_get_modes,
};

static int k11t_panel_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct k11t_panel *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	ctx->dev = dev;
	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	ctx->reset_gpio = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "failed to get reset GPIO\n");

	ctx->dvdd_gpio = devm_gpiod_get_optional(dev, "dvdd", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->dvdd_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->dvdd_gpio),
				     "failed to get dvdd GPIO\n");

	ctx->te_gpio = devm_gpiod_get_optional(dev, "te", GPIOD_IN);
	if (IS_ERR(ctx->te_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->te_gpio),
				     "failed to get TE GPIO\n");

	drm_panel_init(&ctx->panel, dev, &k11t_panel_funcs,
		       DRM_MODE_CONNECTOR_DSI);

	ret = drm_panel_of_backlight(&ctx->panel);
	if (ret)
		return dev_err_probe(dev, ret, "failed to get backlight\n");

	drm_panel_add(&ctx->panel);

	/*
	 * DSI link settings:
	 *  - 4 lanes (FHD+ DSC @ 60Hz needs ~1.26 Gbps/lane)
	 *  - Command mode (CMD: panel uses TE-triggered frame updates)
	 *  - DSC enabled: virtual ratio 3:1 (8bpp compressed from 10bpc)
	 *  - Data rate: 416 Mbps/lane (from vendor C3 cmd)
	 */
	dsi->lanes	 = 4;
	dsi->format	 = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags  = MIPI_DSI_MODE_LPM | MIPI_DSI_CLOCK_NON_CONTINUOUS;

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		dev_err(dev, "failed to attach DSI: %d\n", ret);
		drm_panel_remove(&ctx->panel);
		return ret;
	}

	dev_info(dev, "k11t AMOLED panel probed (1080x2400 120Hz DSC)\n");
	return 0;
}

static void k11t_panel_remove(struct mipi_dsi_device *dsi)
{
	struct k11t_panel *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id k11t_panel_of_match[] = {
	{ .compatible = "k11t_42_02_0a_dsc_cmd,lcm" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, k11t_panel_of_match);

static struct mipi_dsi_driver k11t_panel_driver = {
	.probe  = k11t_panel_probe,
	.remove = k11t_panel_remove,
	.driver = {
		.name = "panel-k11t-42-02-0a-dsc-cmd",
		.of_match_table = k11t_panel_of_match,
	},
};
module_mipi_dsi_driver(k11t_panel_driver);

MODULE_AUTHOR("mainlineagate contributors");
MODULE_DESCRIPTION("Xiaomi 11T k11t AMOLED panel driver (DSC 1.0 command mode)");
MODULE_LICENSE("GPL");
