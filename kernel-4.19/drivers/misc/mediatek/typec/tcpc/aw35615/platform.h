/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : platform.h
 * Author        : awinic
 * Date          : 2021-11-25
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/
#ifndef _AW_PLATFORM_H_
#define _AW_PLATFORM_H_
#include "aw_types.h"

#define TICK_SCALE_TO_MS			(1)

#ifndef NUM_PORTS
#define NUM_PORTS					(1) /* Number of ports in this system */
#endif /* NUM_PORTS */

/**
 * VBus switch levels
 */
typedef enum
{
    VBUS_LVL_5V,
    VBUS_LVL_HV,
    VBUS_LVL_ALL
} VBUS_LVL;

typedef enum{
	SET_VOUT_0000MV = 0,      // 0V
	SET_VOUT_5000MV = 5000,   // 5V
	SET_VOUT_9000MV = 9000,   // 9V
	SET_VOUT_12000MV = 12000, // 12V
	SET_VOUT_15000MV = 15000, // 15V
	SET_VOUT_20000MV = 20000, // 20V
}SET_VOUT_MV;

/**
 * Current port connection state
 */
typedef enum
{
    SINK = 0,
    SOURCE
} SourceOrSink;

/**
 * Events that platform uses to notify modules listening to the events.
 * The subscriber to event signal can subscribe to individual events or
 * a event in group.
 */
typedef enum
{
    CC1_ORIENT         =       0x00000001,
    CC2_ORIENT         =       0x00000002,
    CC_NO_ORIENT       =       0x00000004,
    CC_ORIENT_ALL      =       CC1_ORIENT | CC2_ORIENT | CC_NO_ORIENT,
    PD_NEW_CONTRACT    =       0x00000008,
    PD_NO_CONTRACT     =       0x00000010,
    PD_CONTRACT_ALL    =       PD_NEW_CONTRACT | PD_NO_CONTRACT,
    PD_STATE_CHANGED   =       0x00000020,
    ACC_UNSUPPORTED    =       0x00000040,
    BIST_DISABLED      =       0x00000100,
    BIST_ENABLED       =       0x00000200,
    BIST_ALL           =       BIST_ENABLED | BIST_DISABLED,
    ALERT_EVENT        =       0x00000400,
    POWER_ROLE         =       0x00004000,
    DATA_ROLE          =       0x00008000,
    AUDIO_ACC          =       0x00010000,
    CUSTOM_SRC         =       0x00020000,
    EVENT_ALL          =       0xFFFFFFFF,
} Events_t;

void platform_set_vbus_enable(AW_BOOL enable);

void platform_vbus_path_enable(AW_BOOL enable);

/**
 * @brief Set or return the current vbus voltage level as implemented by
 *        the platform (i.e. supply control, gpio switches, etc.)
 *
 * @param port ID for multiple port controls
 * @param level enumeration
 * @param enable AW_TRUE = ON
 * @param disableOthers Disable other sources in make-before-break fashion
 * @return None or state of vbus.
 */
void platform_set_vbus_lvl_enable(AW_U8 port, AW_U32 level);

/**
 * @brief Check if the VBUS voltage is enabled
 * @param level VBUS level to check
 * @return AW_TRUE if enabled
 */
AW_BOOL platform_get_vbus_lvl_enable(AW_U8 port, VBUS_LVL level);

/**
 * @brief Set or return programmable supply (PPS) voltage and current limit.
 *
 * @param port ID for multiple port controls
 * @param mv Voltage in millivolts
 * @return None or Value in mv/ma.
 */
void platform_set_pps_voltage(AW_U8 port, AW_U32 mv);

/**
 * @brief The function gets the current VBUS level supplied by PPS supply
 *
 * If VBUS is not enabled by the PPS supply the return type is undefined.
 *
 * @param port ID for multiple port controls
 * @return VBUS level supplied by PPS in milivolt resolution
 */
AW_U16 platform_get_pps_voltage(AW_U8 port);

/**
 * @brief Set the maximum current that can be supplied by PPS source
 * @param port ID for multiple port controls
 * @param ma Current in milliamps
 * @return None
 */
void platform_set_pps_current(AW_U8 port, AW_U32 ma);

/**
 * @brief Get the maximum current that the PPS supply is configured to provide
 *
 * If the PPS supply is not currently supplying current the return value is
 * undefined.
 *
 * @param port ID for multiple port controls
 * @return Current in milliamps
 */
AW_U16 platform_get_pps_current(AW_U8 port);

/**
 * @brief Enable/Disable VBus discharge path
 *
 * @param port ID for multiple port controls
 * @param enable AW_TRUE = discharge path ON.
 * @return None
 */
void platform_set_vbus_discharge(AW_U8 port, AW_BOOL enable);

/**
 * @brief Enable/Disable VConn path
 *
 * Optional for platforms with separate VConn switch
 *
 * @param port ID for multiple port controls
 * @param enable AW_TRUE = VConn path ON.
 * @return None
 */
void platform_set_vconn(AW_U8 port, AW_BOOL enable);

/**
 * @brief The current state of the device interrupt pin
 *
 * @param port ID for multiple port controls
 * @return AW_TRUE if interrupt condition present.  Note: pin is active low.
 */
AW_BOOL platform_get_device_irq_state(AW_U8 port);

/**
 * @brief Write a char buffer to the I2C peripheral.
 *
 * Assumes a single I2C bus.  If multiple buses are used, map based on
 * I2C address in the platform code.
 *
 * @param SlaveAddress - Slave device bus address
 * @param RegAddrLength - Register Address Byte Length
 * @param DataLength - Length of data to transmit
 * @param PacketSize - Maximum size of each transmitted packet
 * @param IncSize - Number of bytes to send before incrementing addr
 * @param RegisterAddress - Internal register address
 * @param Data - Buffer of char data to transmit
 * @return AW_TRUE - success, AW_FALSE otherwise
 */
AW_BOOL platform_i2c_write(AW_U8 SlaveAddress,
                            AW_U8 RegAddrLength,
                            AW_U8 DataLength,
                            AW_U8 PacketSize,
                            AW_U8 IncSize,
                            AW_U32 RegisterAddress,
                            AW_U8* Data);

/**
 * @brief Read char data from the I2C peripheral.
 *
 * Assumes a single I2C bus.  If multiple buses are used, map based on
 * I2C address in the platform code.
 *
 * @param SlaveAddress - Slave device bus address
 * @param RegAddrLength - Register Address Byte Length
 * @param DataLength - Length of data to attempt to read
 * @param PacketSize - Maximum size of each received packet
 * @param IncSize - Number of bytes to recv before incrementing addr
 * @param RegisterAddress - Internal register address
 * @param Data - Buffer for received char data
 * @return AW_TRUE - success, AW_FALSE otherwise
 */
AW_BOOL platform_i2c_read( AW_U8 SlaveAddress,
                            AW_U8 RegAddrLength,
                            AW_U8 DataLength,
                            AW_U8 PacketSize,
                            AW_U8 IncSize,
                            AW_U32 RegisterAddress,
                            AW_U8* Data);

/**
 * @brief Perform a blocking delay.
 *
 * @param delayCount - Number of 10us delays to wait
 * @return None
 */
void platform_delay_10us(AW_U32 delayCount);

void platform_delay_ms(AW_U16 delayms);

/**
 * @brief Perform a blocking delay.
 *
 * @param delayCount - Number of us delays to wait
 * @return None
 */
void platform_delay(AW_U32 uSec);
/**
 * @brief Return a system timestamp for use with core timers.
 *
 * @param None
 * @return System time value in units of (milliseconds / TICK_SCALE_TO_MS)
 */
AW_U32 platform_get_system_time(void);

/**
 * @brief Return a system timestamp for use with logging functions
 *
 * @param None
 * @return Packed timestamp - format: Upper 16: seconds, Lower 16: 0.1ms.
 */
AW_U32 platform_get_log_time(void);


#ifdef AW_HAVE_DP
/******************************************************************************
 * Function:        platform_dp_enable_pins
 * Input:           enable - If false put dp pins to safe state and config is
 *                           don't care. When true configure the pins with valid
 *                           config.
 *                  config - 32-bit port partner config. Same as type in
 *                  DisplayPortConfig_t in display_port_types.h.
 * Return:          AW_TRUE - pin config succeeded, AW_FALSE - pin config failed
 * Description:     enable/disable display port pins. If enable is true, check
 *                  the configuration bits[1:0] and the pin assignment
 *                  bits[15:8] to decide the appropriate configuration.
 ******************************************************************************/
AW_BOOL platform_dp_enable_pins(AW_BOOL enable, AW_U32 config);

/******************************************************************************
 * Function:        platform_dp_status_update
 * Input:           status - 32-bit status value. Same as DisplayPortStatus_t
 *                  in display_port_types.h
 * Return:          None
 * Description:     Called when new status is available from port partner
 ******************************************************************************/
void platform_dp_status_update(AW_U32 status);
#endif

#endif /* _AW_PLATFORM_H_ */

