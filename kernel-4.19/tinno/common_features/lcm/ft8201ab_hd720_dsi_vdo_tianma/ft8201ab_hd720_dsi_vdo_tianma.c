/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#define LOG_TAG "LCM"

#include <linux/list.h>
#include <linux/string.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/platform_device.h>
#include "disp_dts_gpio.h"
#include "lcm_drv.h"
#include "ocp2138.h"
#include "sgm37604a.h"

#define LCM_LOGI(fmt, args...)  pr_debug("[KERNEL/"LOG_TAG"]"fmt, ##args)
#define LCM_LOGD(fmt, args...)  pr_debug("[KERNEL/"LOG_TAG"]"fmt, ##args)
#define MDELAY(n)		(lcm_util.mdelay(n))
#define UDELAY(n)		(lcm_util.udelay(n))

#define dsi_set_cmdq_V22(cmdq, cmd, count, ppara, force_update) \
		lcm_util.dsi_set_cmdq_V22(cmdq, cmd, count, ppara, force_update)
#define dsi_set_cmdq_V2(cmd, count, ppara, force_update) \
		lcm_util.dsi_set_cmdq_V2(cmd, count, ppara, force_update)
#define dsi_set_cmdq(pdata, queue_size, force_update) \
		lcm_util.dsi_set_cmdq(pdata, queue_size, force_update)
#define wrtie_cmd(cmd) lcm_util.dsi_write_cmd(cmd)
#define write_regs(addr, pdata, byte_nums) \
		lcm_util.dsi_write_regs(addr, pdata, byte_nums)
#define read_reg(cmd)	lcm_util.dsi_dcs_read_lcm_reg(cmd)
#define read_reg_v2(cmd, buffer, buffer_size) \
		lcm_util.dsi_dcs_read_lcm_reg_v2(cmd, buffer, buffer_size)

#define FRAME_WIDTH			(800)
#define FRAME_HEIGHT		(1340)
#define LCM_PHYSICAL_WIDTH	(136760)
#define LCM_PHYSICAL_HEIGHT (215430)

#define REGFLAG_DELAY			0xFFFC
#define REGFLAG_UDELAY			0xFFFB
#define REGFLAG_END_OF_TABLE	0xFFFD
#define REGFLAG_RESET_LOW		0xFFFE
#define REGFLAG_RESET_HIGH		0xFFFF

static struct  LCM_UTIL_FUNCS lcm_util;

struct LCM_setting_table {
	unsigned int cmd;
	unsigned char count;
	unsigned char para_list[64];
};

static struct LCM_setting_table bl_level[] = {
	{0x51, 2, {0xFF, 0x0F} },
	{REGFLAG_END_OF_TABLE, 0x00, {} }
};

static struct LCM_setting_table lcm_suspend_setting[] = {
	{0x28, 0, {} },
	{REGFLAG_DELAY, 10, {} },
	{0x10, 0, {} },
	{REGFLAG_DELAY, 120, {} },
	{0x00, 1, {0x00} },
	{0xFF, 3, {0x82, 0x01, 0x01} },
	{0x00, 1, {0x80} },
	{0xFF, 2, {0x82, 0x01} },
	{0x00, 1, {0x00} },
	{0xF7, 4, {0x5A, 0xA5, 0x95, 0x27} }
};

static struct LCM_setting_table init_setting_vdo[] = {
	{0x00, 1, {0x00} },
	{0xFF, 3, {0x82, 0x01, 0x01} },
	{0x00, 1, {0x80} },
	{0xFF, 2, {0x82, 0x01} },
	{0x00, 1, {0xB0} },
	{0xCA, 5, {0x00, 0x00, 0x0F, 0x00, 0x06} },
	{0x00, 1, {0x00} },
	{0xFF, 3, {0x00, 0x00, 0x00} },
	{0x00, 1, {0x80} },
	{0xFF, 2, {0x00, 0x00} },
	{0x53, 1, {0x2C} },
	{0x55, 1, {0x01} },
	{0x5E, 2, {0x00, 0x05} },
	{0x11, 0, {} },
	{REGFLAG_DELAY, 100, {} },
	{0x29, 0, {} },
	{REGFLAG_DELAY, 20, {} }
};

static void push_table(void *cmdq, struct LCM_setting_table *table,
		       unsigned int count, unsigned char force_update)
{
	unsigned int i;
	unsigned int cmd;

	for (i = 0; i < count; i++) {
		cmd = table[i].cmd;
		switch (cmd) {
		case REGFLAG_DELAY:
			if (table[i].count <= 10)
				MDELAY(table[i].count);
			else
				MDELAY(table[i].count);
			break;
		case REGFLAG_UDELAY:
			UDELAY(table[i].count);
			break;
		case REGFLAG_END_OF_TABLE:
			break;
		default:
			dsi_set_cmdq_V22(cmdq, cmd, table[i].count,
					 table[i].para_list, force_update);
			break;
		}
	}
}

static void lcm_set_util_funcs(const struct LCM_UTIL_FUNCS *util)
{
	memcpy(&lcm_util, util, sizeof(struct LCM_UTIL_FUNCS));
}

static void lcm_get_params(struct LCM_PARAMS *params)
{
	memset(params, 0, sizeof(struct LCM_PARAMS));

	params->type = LCM_TYPE_DSI;

	params->width = FRAME_WIDTH;
	params->height = FRAME_HEIGHT;
	params->physical_width = LCM_PHYSICAL_WIDTH/1000;
	params->physical_height = LCM_PHYSICAL_HEIGHT/1000;

	params->dsi.mode = BURST_VDO_MODE;

	lcm_dsi_mode = BURST_VDO_MODE;

	pr_debug("[LCM]%s lcm_dsi_mode %d\n", __func__, lcm_dsi_mode);

	/* DSI */
	/* Command mode setting */
	params->dsi.LANE_NUM = LCM_FOUR_LANE;

	/* Highly depends on LCD driver capability. */
	params->dsi.packet_size = 256;
	/* video mode timing */
	params->dsi.HS_ZERO = 36;
	params->dsi.PS = LCM_PACKED_PS_24BIT_RGB888;

	params->dsi.vertical_sync_active	= 4;
    params->dsi.vertical_backporch		= 28;
    params->dsi.vertical_frontporch		= 246;
	params->dsi.vertical_active_line	= FRAME_HEIGHT;

    params->dsi.horizontal_sync_active	= 6;
    params->dsi.horizontal_backporch	= 30;
    params->dsi.horizontal_frontporch	= 50;
	params->dsi.horizontal_active_pixel	= FRAME_WIDTH;

	params->dsi.ssc_disable = 0;
    params->dsi.ssc_range = 2;
	params->dsi.PLL_CLOCK = 278;

	params->dsi.esd_check_enable = 1;
	params->dsi.customization_esd_check_enable = 1;
	params->dsi.lcm_esd_check_table[0].cmd = 0x0a;
	params->dsi.lcm_esd_check_table[0].count = 1;
	params->dsi.lcm_esd_check_table[0].para_list[0] = 0x9c;
	params->dsi.lcm_esd_check_table[1].cmd = 0x0D;
	params->dsi.lcm_esd_check_table[1].count = 1;
	params->dsi.lcm_esd_check_table[1].para_list[0] = 0x00;
}

static void lcm_init_power(void)
{
	unsigned char buffer = 0;
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(4);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BIAS_ENP1);
	MDELAY(5);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BIAS_ENN1);
	MDELAY(3);
	ocp2138_write_byte(0x00, 0x14);
	MDELAY(1);
	ocp2138_write_byte(0x01, 0x14);
	ocp2138_read_byte(0x04, &buffer);
	printk("[KERNEL/LCM] buffer is %x\n", buffer);
	if (buffer == 0x03) {
		printk("[KERNEL/LCM] bias ic is ocp2138\n");
	} else if (buffer == 0x01) {
		printk("[KERNEL/LCM] bias ic is aw37505\n");
		ocp2138_write_byte(0x03, 0x43);
	} else {
		printk("[KERNEL/LCM] bias ic not detected\n");
	}
}

extern unsigned int fts_gesture_flag;
static void lcm_suspend_power(void)
{
	printk("[KERNEL/LCM] ft8201ab lcm_suspend_power enter\n");
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BL_EN0);
	MDELAY(2);
	if (fts_gesture_flag) {
		printk("[KERNEL/LCM] fts_gesture_mode on!\n");
	} else {
		disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BIAS_ENN0);
		MDELAY(5);
		disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BIAS_ENP0);
	}
}

static void lcm_resume_power(void)
{
	printk("[KERNEL/LCM] ft8201ab lcm_resume_power enter\n");
	lcm_init_power();
}

static void lcm_init(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(5);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(1);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(20);

	push_table(NULL, init_setting_vdo, ARRAY_SIZE(init_setting_vdo), 1);

	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCD_BL_EN1);
	sgm37604a_write_byte(0x11, 0x35);
}

static void lcm_suspend(void)
{
	printk("[KERNEL/LCM] ft8201ab lcm_suspend enter\n");
	push_table(NULL, lcm_suspend_setting,
		   ARRAY_SIZE(lcm_suspend_setting), 1);
}

static void lcm_resume(void)
{
	printk("[KERNEL/LCM] ft8201ab lcm_resume enter\n");
	lcm_init();
}

static void lcm_setbacklight_cmdq(void *handle, unsigned int level)
{
	unsigned int last_level;
	printk("[KERNEL/LCM]%s, set backlight: level = %d\n", __func__, level);

	if (level > 200)
		level = 200;

	last_level = level * 4095 / 255;

	bl_level[0].para_list[0] = last_level >> 4;
	bl_level[0].para_list[1] = last_level & 0x0f;

	push_table(handle, bl_level, ARRAY_SIZE(bl_level), 1);
}

static unsigned int lcm_compare_id(void)
{
	return 1;
}

struct LCM_DRIVER ft8201ab_hd720_dsi_vdo_tianma_lcm_drv = {
	.name = "ft8201ab_hd720_dsi_vdo_tianma",
	.set_util_funcs = lcm_set_util_funcs,
	.get_params = lcm_get_params,
	.init = lcm_init,
	.init_power = lcm_init_power,
	.suspend = lcm_suspend,
	.suspend_power = lcm_suspend_power,
	.resume = lcm_resume,
	.resume_power = lcm_resume_power,
	.set_backlight_cmdq = lcm_setbacklight_cmdq,
	.compare_id = lcm_compare_id,
};
