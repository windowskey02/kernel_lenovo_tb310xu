/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : platform.c
 * Author        : awinic
 * Date          : 2021-11-26
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include "platform.h"
#include "platform_helpers.h"

void platform_delay_10us(AW_U32 delayCount)
{
	aw_Delay10us(delayCount);
}

void platform_delay_ms(AW_U16 delayms)
{
	msleep(delayms);
}

AW_BOOL platform_get_device_irq_state(AW_U8 port)
{
	return aw_GPIO_Get_IntN() ? AW_TRUE : AW_FALSE;
}

AW_BOOL platform_i2c_write(AW_U8 SlaveAddress,
		AW_U8 RegAddrLength, AW_U8 DataLength, AW_U8 PacketSize,
		AW_U8 IncSize, AW_U32 RegisterAddress, AW_U8* Data)
{
	return AW_FALSE;
}

AW_BOOL platform_i2c_read( AW_U8 SlaveAddress,
		AW_U8 RegAddrLength, AW_U8 DataLength, AW_U8 PacketSize,
		AW_U8 IncSize, AW_U32 RegisterAddress, AW_U8* Data)
{
	return AW_FALSE;
}

void platform_set_vbus_enable(AW_BOOL enable)
{
	return;
}

void platform_vbus_path_enable(AW_BOOL enable)
{
	return;
}

void platform_set_vbus_discharge(AW_U8 port, AW_BOOL enable)
{
	return;
}

void platform_set_vbus_lvl_enable(AW_U8 port, SET_VOUT_MV level)
{
	if(level == SET_VOUT_0000MV) {
		platform_vbus_path_enable(AW_FALSE);
	} else {
		platform_vbus_path_enable(AW_TRUE);
	}
}

AW_BOOL platform_get_vbus_lvl_enable(AW_U8 port, VBUS_LVL level)
{
	return 0;
}

void platform_set_pps_voltage(AW_U8 port, AW_U32 mv)
{
	return;
}

AW_U16 platform_get_pps_voltage(AW_U8 port)
{
	return 0;
}

void platform_set_pps_current(AW_U8 port, AW_U32 ma)
{
	return;
}

AW_U16 platform_get_pps_current(AW_U8 port)
{
	return 0;
}

AW_U32 platform_get_log_time(void)
{
	return (AW_U32)get_system_time_ms();
}

AW_BOOL platform_dp_enable_pins(AW_BOOL enable, AW_U32 config)
{
	return 0;
}

void platform_dp_status_update(AW_U32 status)
{
	return;
}
