// SPDX-License-Identifier: GPL-2.0-only
#include <bootsource.h>
#include <common.h>
#include <deep-probe.h>
#include <envfs.h>
#include <init.h>
#include <mach/rockchip/bbu.h>
#include <gpio.h>

struct reform2_model {
	const char *name;
	const char *shortname;
	bool has_disp_reset_env;
	int usb_hub_reset_gpio;
};

/* GPIO4_B3 = 4*32 + 8 + 3 = 139: RCORE's own board-to-board connector wires
 * this SoC pin straight to a pin named USB_HUB_RESET. */
#define USB_HUB_RESET_RCORE 139

/* GPIO1_B2 = 1*32 + 8 + 2 = 42: on the CM4-standard connector Radxa CM5
 * mates with, connector pin 44 ("GPIO10") drives RCM4's onboard hub reset,
 * and CM5 wires that pin to GPIO1_B2, not GPIO4_B3 like RCORE. */
#define USB_HUB_RESET_RADXA_CM5 42

static int reform2_rk3588_probe(struct device *dev)
{
	enum bootsource bootsource = bootsource_get();
	int instance = bootsource_get_instance();
	const struct reform2_model *model;
	int bbu_flags_emmc = 0;
	int bbu_flags_sd = 0;

	model = device_get_match_data(dev);

	if (bootsource == BOOTSOURCE_MMC && instance == 1) {
		of_device_enable_path("/chosen/environment-sd");
		bbu_flags_sd |= BBU_HANDLER_FLAG_DEFAULT;
	} else {
		of_device_enable_path("/chosen/environment-emmc");
		bbu_flags_emmc |= BBU_HANDLER_FLAG_DEFAULT;
	}

	rockchip_bbu_mmc_register("emmc", bbu_flags_emmc, "/dev/mmc0");
	rockchip_bbu_mmc_register("sd", bbu_flags_sd, "/dev/mmc1");

	printf("[mnt-reform-series-rk3588] setup_usb()\n");
	gpio_request(model->usb_hub_reset_gpio, "usb_hub_rst");
	gpio_direction_output(model->usb_hub_reset_gpio, 0);
	mdelay(10);
	gpio_set_value(model->usb_hub_reset_gpio, 1);

	defaultenv_append_directory(defaultenv_mnt_reform2_rk3588);
	if (model->has_disp_reset_env)
		defaultenv_append_directory(defaultenv_mnt_pocket_reform_radxa_cm5);

	return 0;
}

static const struct reform2_model reform2_rk3588 = {
	.name = "MNT Reform 2 with RCORE-RK3588 Module",
	.shortname = "reform2_rk3588",
	.usb_hub_reset_gpio = USB_HUB_RESET_RCORE,
};

static const struct reform2_model reform2_dsi_rk3588 = {
	.name = "MNT Reform 2 with RCORE-DSI RK3588 Module",
	.shortname = "reform2_dsi_rk3588",
	.usb_hub_reset_gpio = USB_HUB_RESET_RCORE,
};

static const struct reform2_model pocket_reform_rk3588 = {
	.name = "MNT Pocket Reform with RCORE RK3588 Module",
	.shortname = "pocket_reform_rk3588",
	.usb_hub_reset_gpio = USB_HUB_RESET_RCORE,
};

static const struct reform2_model reform_next_rk3588 = {
	.name = "MNT Reform Next with RCORE RK3588 Module",
	.shortname = "reform_next_rk3588",
	.usb_hub_reset_gpio = USB_HUB_RESET_RCORE,
};

static const struct reform2_model pocket_reform_radxa_cm5_rk3588s = {
	.name = "MNT Pocket Reform with Radxa CM5 RK3588S2 Module",
	.shortname = "pocket_reform_radxa_cm5_rk3588s",
	.has_disp_reset_env = true,
	.usb_hub_reset_gpio = USB_HUB_RESET_RADXA_CM5,
};

static const struct of_device_id reform2_rk3588_of_match[] = {
	{
		.compatible = "mntre,reform2-rcore",
		.data = &reform2_rk3588,
	},
	{
		.compatible = "mntre,reform2-rcore-dsi",
		.data = &reform2_dsi_rk3588,
	},
	{
		.compatible = "mntre,pocket-reform-rcore",
		.data = &pocket_reform_rk3588,
	},
	{
		.compatible = "mntre,reform-next-rcore",
		.data = &reform_next_rk3588,
	},
	{
		.compatible = "mntre,pocket-reform-radxa-cm5",
		.data = &pocket_reform_radxa_cm5_rk3588s,
	},
	{ /* sentinel */ },
};

static struct driver reform2_rk3588_board_driver = {
	.name = "board-reform2-rk3588",
	.probe = reform2_rk3588_probe,
	.of_compatible = reform2_rk3588_of_match,
};
coredevice_platform_driver(reform2_rk3588_board_driver);

BAREBOX_DEEP_PROBE_ENABLE(reform2_rk3588_of_match);
