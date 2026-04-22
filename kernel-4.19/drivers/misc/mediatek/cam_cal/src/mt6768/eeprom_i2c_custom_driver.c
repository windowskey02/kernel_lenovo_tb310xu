/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#define PFX "CAM_CAL"
#define pr_fmt(fmt) PFX "[%s] " fmt, __func__


#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/of.h>
#include "cam_cal.h"
#include "cam_cal_define.h"
#include "cam_cal_list.h"
#include <linux/dma-mapping.h>
#ifdef CONFIG_COMPAT
/* 64 bit */
#include <linux/fs.h>
#include <linux/compat.h>
#endif

#define EEPROM_I2C_MSG_SIZE_READ 2

static DEFINE_SPINLOCK(g_spinLock);
static struct i2c_client *g_pstI2CclientG;

extern struct gc08a3_otp_t   gc08a3_otp_info;
extern struct s5k4h7yx_otp_t s5k4h7yx_otp_info;
extern struct sc202cs_otp_t  sc202cs_otp_info;

struct gc08a3_otp_t {
    u8  module_and_awb_flag;
    u8  module_and_awb_param[40];
    u8  moduleAndAwbChksum;
    u8  lsc_flag;
    u8  lsc_param[1868];
    u8  lscChksum;
    u8  af_flag;
    u8  af_param[4];
    u8  afChksum;
};

struct s5k4h7yx_otp_t {
    u8 module_and_awb_flag;
    u8 module_param[12];
    u8 awb_param[18];
    u8 moduleAndAwbChksum;
    u8 af_flag;
    u8 af_param[3];
    u8 afChksum;
    u8 lsc_flag;
    u8 lsc_param[360];
    u8 lscChksum;
};

 struct sc202cs_otp_t {
    u8 dataFlag;
    u8 module_param[4];
    u8 awb_param[3];
    u8 dataChksum;
};

/************************************************************
 * I2C read function (Custom)
 * Customer's driver can put on here
 * Below is an example
 ************************************************************/
 #define PAGE_SIZE_ 256
static int iReadRegI2C(u8 *a_pSendData, u16 a_sizeSendData,
		u8 *a_pRecvData, u16 a_sizeRecvData, u16 i2cId)
{
	int  i4RetValue = 0;
	struct i2c_msg msg[EEPROM_I2C_MSG_SIZE_READ];

	spin_lock(&g_spinLock);
	g_pstI2CclientG->addr = (i2cId >> 1);
	spin_unlock(&g_spinLock);

	msg[0].addr = g_pstI2CclientG->addr;
	msg[0].flags = g_pstI2CclientG->flags & I2C_M_TEN;
	msg[0].len = a_sizeSendData;
	msg[0].buf = a_pSendData;

	msg[1].addr = g_pstI2CclientG->addr;
	msg[1].flags = g_pstI2CclientG->flags & I2C_M_TEN;
	msg[1].flags |= I2C_M_RD;
	msg[1].len = a_sizeRecvData;
	msg[1].buf = a_pRecvData;

	i4RetValue = i2c_transfer(g_pstI2CclientG->adapter,
				msg,
				EEPROM_I2C_MSG_SIZE_READ);

	if (i4RetValue != EEPROM_I2C_MSG_SIZE_READ) {
		pr_debug("I2C read failed!!\n");
		return -1;
	}
	return 0;
}

static int custom_read_region(u32 addr, u8 *data, u16 i2c_id, u32 size)
{
	u8 *buff = data;
	u32 size_to_read = size;

	int ret = 0;

	while (size_to_read > 0) {
		u8 page = addr / PAGE_SIZE_;
		u8 offset = addr % PAGE_SIZE_;
		char *Buff = data;

		if (iReadRegI2C(&offset, 1, (u8 *)Buff, 1,
			i2c_id + (page << 1)) < 0) {
			pr_debug("fail addr=0x%x 0x%x, P=%d, offset=0x%x",
				addr, *Buff, page, offset);
			break;
		}
		addr++;
		buff++;
		size_to_read--;
		ret++;
	}
	pr_debug("addr =%x size %d data read = %d\n", addr, size, ret);
	return ret;
}

/*begin 20220720 add for otp check*/

unsigned int gc08a3_read_region(struct i2c_client *client, unsigned int addr,
    unsigned char *data, unsigned int size)
{
    int i=0;

    pr_err("addr =%x size %d\n", addr, size);

    if (addr == 0x15a0) {
        *(u32 *)data = 0x000000040;
        pr_err("gc08a3_read_region addr =%x data = %x  size = %x\n", addr, *(u32 *)data, size);
    } else if (addr == 0x15a8) {
        // module info
        if (gc08a3_otp_info.module_and_awb_flag == 0x40) {
            pr_err("module flag valid");
            for (i = 0; i < size; i++) {
                data[i] = gc08a3_otp_info.module_and_awb_param[i];
            }
        }
    } else if (addr == 0x1608) {
        // awb
        if (gc08a3_otp_info.module_and_awb_flag == 0x40) {
            pr_err("awb flag valid");
            for (i = 0; i < size; i++) {
                data[i] = gc08a3_otp_info.module_and_awb_param[i + 12];
            }
        }
    } else if (addr == 0x16f8) {
        // af
        if (gc08a3_otp_info.af_flag == 0x40) {
            pr_err("af flag valid");
            for (i = 0; i < size; i++) {
                data[i] = gc08a3_otp_info.af_param[i];
            }
        }
    }
    else if (addr == 0x1720) {
        // lsc
        if (gc08a3_otp_info.lsc_flag == 0x40)
        {
            pr_err("lsc_flag valid\n");
            for (i = 0; i < size; i++) {
                data[i] = gc08a3_otp_info.lsc_param[i];
            }
        }
    } else if (addr == 0x5188) {
        *(u32 *)data = gc08a3_otp_info.lscChksum;
    }
    return size;
}

unsigned int s5k4h7yx_read_region(struct i2c_client *client, unsigned int addr,
    unsigned char *data, unsigned int size)
{
    int i=0;

    pr_err("addr =%x size %d\n", addr, size);

    if (addr == 0x0a04) {
        *(u32 *)data = 0x000000040;
        pr_err("s5k4h7yx_read_region addr =%x data = %x  size = %x\n", addr, *(u32 *)data, size);
    } else if (addr == 0x0a05) {
        // module info
        if (s5k4h7yx_otp_info.module_and_awb_flag == 0x40) {
            pr_err("module flag valid");
            for (i = 0; i < size; i++) {
                data[i] = s5k4h7yx_otp_info.module_param[i];
            }
        }
    } else if (addr == 0x0a11) {
        // awb
        if (s5k4h7yx_otp_info.module_and_awb_flag == 0x40) {
            pr_err("awb flag valid");
            for (i = 0; i < size; i++) {
                data[i] = s5k4h7yx_otp_info.awb_param[i];
            }
        }
    } else if (addr == 0x0a24) {
        // af
        if (s5k4h7yx_otp_info.af_flag == 0x40) {
            pr_err("af flag valid");
            for (i = 0; i < size; i++) {
                data[i] = s5k4h7yx_otp_info.af_param[i];
            }
        }
    }
    return size;
}

unsigned int sc202cs_read_region(struct i2c_client *client, unsigned int addr,
    unsigned char *data, unsigned int size)
{
    int i=0;

    pr_err("addr =%x size %d\n", addr, size);

    if (addr == 0x8008) {
        *(u32 *)data = 0x000000001;
        pr_err("sc202cs_read_region addr =%x data = %x  size = %x\n", addr, *(u32 *)data, size);
    } else if (addr == 0x8009) {
        // module info
        if (sc202cs_otp_info.dataFlag == 0x01) {
            pr_err("module flag valid");
            for (i = 0; i < size; i++) {
                data[i] = sc202cs_otp_info.module_param[i];
            }
        }
    } else if (addr == 0x8012) {
        // awb info
        if (sc202cs_otp_info.dataFlag == 0x01) {
            pr_err("awb flag valid");
            for (i = 0; i < size; i++) {
                data[i] = sc202cs_otp_info.awb_param[i];
            }
        }
    } else if (addr == 0x8015) {
        *(u32 *)data = sc202cs_otp_info.dataChksum;
        pr_err("lscChksum %d", sc202cs_otp_info.dataChksum);
    }

    return size;
}
/*end 20220720 add for otp check*/

unsigned int Custom_read_region(struct i2c_client *client, unsigned int addr,
    unsigned char *data, unsigned int size)
{
    g_pstI2CclientG = client;
    if (custom_read_region(addr, data, g_pstI2CclientG->addr, size) == 0)
        return size;
    else
        return 0;
}

