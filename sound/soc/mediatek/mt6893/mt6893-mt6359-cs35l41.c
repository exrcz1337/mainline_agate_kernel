// SPDX-License-Identifier: GPL-2.0
//
// mt6893-mt6359-cs35l41.c -- Xiaomi 11T (agate) ASoC machine driver
//
// Audio path: MT6893 AFE <-> MT6359 codec (built-in) + 2x CS35L41 smart amps
// No 3.5mm jack. Speakers only (stereo bottom + top).
//
// Copyright (c) 2026 mainlineagate contributors
// Based on mt8192-mt6359-rt1015-rt5682.c

#include <linux/module.h>
#include <linux/of.h>
#include <linux/pm_runtime.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/soc-dapm.h>

#include "../../codecs/mt6359.h"
#include "../common/mtk-afe-platform-driver.h"
#include "../common/mtk-soc-card.h"
#include "../mt8192/mt8192-afe-common.h"
#include "../mt8192/mt8192-afe-clk.h"

#define DRIVER_NAME		"mt6893_mt6359"
#define CARD_NAME		"mt6893-mt6359-cs35l41"
#define CARD_OF_NAME		"mediatek,mt6893-mt6359-cs35l41"

static int mt6893_cs35l41_hw_params(struct snd_pcm_substream *substream,
				    struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = snd_soc_rtd_to_cpu(rtd, 0);
	unsigned int rate = params_rate(params);

	/* CPU DAI MCLK: 256 * fs */
	return snd_soc_dai_set_sysclk(cpu_dai, 0, rate * 256,
				      SND_SOC_CLOCK_OUT);
}

static const struct snd_soc_ops mt6893_cs35l41_ops = {
	.hw_params = mt6893_cs35l41_hw_params,
};

/* DAPM widgets for the machine card */
static const struct snd_soc_dapm_widget mt6893_dapm_widgets[] = {
	SND_SOC_DAPM_SPK("Top Speaker", NULL),
	SND_SOC_DAPM_SPK("Bottom Speaker", NULL),
	SND_SOC_DAPM_MIC("DMIC", NULL),
};

static const struct snd_soc_dapm_route mt6893_audio_routes[] = {
	{ "Top Speaker",    NULL, "cs35l41-hda.7-0042 SPK" },
	{ "Bottom Speaker", NULL, "cs35l41-hda.7-0040 SPK" },
};

/*
 * DAI links — use COMP_EMPTY()/COMP_DUMMY() pattern matching MT8192 style.
 * Front-end (FE) links use CPU DAI names from MT8192 AFE driver.
 * Back-end (BE) I2S3 links to CS35L41 smart amps.
 */
SND_SOC_DAILINK_DEFS(playback1,
	DAILINK_COMP_ARRAY(COMP_CPU("DL1")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(capture1,
	DAILINK_COMP_ARRAY(COMP_CPU("UL1")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(i2s3_cs35l41,
	DAILINK_COMP_ARRAY(COMP_CPU("I2S3")),
	DAILINK_COMP_ARRAY(COMP_CODEC("cs35l41-hda.7-0040", "cs35l41-pcm"),
			   COMP_CODEC("cs35l41-hda.7-0042", "cs35l41-pcm")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(adda,
	DAILINK_COMP_ARRAY(COMP_CPU("ADDA")),
	DAILINK_COMP_ARRAY(COMP_CODEC("mt6359-sound", "mt6359-snd-codec-aif1")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

static struct snd_soc_dai_link mt6893_dai_links[] = {
	/* --- Front-End (Host PCM) --- */
	{
		.name		 = "Playback_1",
		.stream_name	 = "Playback_1",
		.trigger	 = {SND_SOC_DPCM_TRIGGER_PRE,
				    SND_SOC_DPCM_TRIGGER_PRE},
		.dynamic	 = 1,
		.playback_only	 = 1,
		SND_SOC_DAILINK_REG(playback1),
	},
	{
		.name		 = "Capture_1",
		.stream_name	 = "Capture_1",
		.trigger	 = {SND_SOC_DPCM_TRIGGER_PRE,
				    SND_SOC_DPCM_TRIGGER_PRE},
		.dynamic	 = 1,
		.capture_only	 = 1,
		SND_SOC_DAILINK_REG(capture1),
	},
	/* --- Back-End: Speakers via I2S3 -> CS35L41 --- */
	{
		.name		 = "I2S3_CS35L41",
		.no_pcm		 = 1,
		.playback_only	 = 1,
		.ops		 = &mt6893_cs35l41_ops,
		.ignore_suspend	 = 1,
		SND_SOC_DAILINK_REG(i2s3_cs35l41),
	},
	/* --- Back-End: MT6359 internal codec (ADDA) --- */
	{
		.name		 = "MT6359_ADDA",
		.no_pcm		 = 1,
		.ignore_suspend	 = 1,
		SND_SOC_DAILINK_REG(adda),
	},
};

static struct snd_soc_card mt6893_card = {
	.name		  = CARD_NAME,
	.owner		  = THIS_MODULE,
	.dai_link	  = mt6893_dai_links,
	.num_links	  = ARRAY_SIZE(mt6893_dai_links),
	.dapm_widgets	  = mt6893_dapm_widgets,
	.num_dapm_widgets = ARRAY_SIZE(mt6893_dapm_widgets),
	.dapm_routes	  = mt6893_audio_routes,
	.num_dapm_routes  = ARRAY_SIZE(mt6893_audio_routes),
};

static int mt6893_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &mt6893_card;

	card->dev = &pdev->dev;

	return devm_snd_soc_register_card(&pdev->dev, card);
}

static const struct of_device_id mt6893_sound_of_match[] = {
	{ .compatible = CARD_OF_NAME },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, mt6893_sound_of_match);

static struct platform_driver mt6893_sound_driver = {
	.probe	= mt6893_probe,
	.driver	= {
		.name		= DRIVER_NAME,
		.of_match_table	= mt6893_sound_of_match,
		.pm		= &snd_soc_pm_ops,
	},
};
module_platform_driver(mt6893_sound_driver);

MODULE_DESCRIPTION("Xiaomi 11T (MT6893/MT6359/CS35L41) ASoC machine driver");
MODULE_AUTHOR("mainlineagate contributors");
MODULE_LICENSE("GPL");
