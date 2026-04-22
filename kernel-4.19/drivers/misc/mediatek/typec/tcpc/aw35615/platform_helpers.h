#ifndef __AW_PLATFORM_HELPERS_H_
#define __AW_PLATFORM_HELPERS_H_

#include "Port.h"

#define RETRIES_I2C             (3) /* Number of retries for I2C reads/writes */

#define REG_RD_ACCESS           (1 << 0)
#define REG_WR_ACCESS           (1 << 1)
#define AW35615_REG_MAX         (0x44)

/*****************************************************************************/
/*****************************************************************************/
/************************        GPIO Interface         **********************/
/*****************************************************************************/
/*****************************************************************************/
/*******************************************************************************
  * Function:        aw_InitializeGPIO
  * Input:           none
  * Return:          0 on success, error code otherwise
  * Description:     Initializes the platform's GPIO
  *****************************************************************************/
AW_S32 aw_InitializeGPIO(void);

/*******************************************************************************
  * Function:        aw_GPIO_Set_VBus5v/Other
  * Input:           set: true to set pin, false to clear
  * Return:          none
  * Description:     Sets or clears the VBus5V/Other gpio pin
  *****************************************************************************/

/*******************************************************************************
  * Function:        aw_GPIO_Get_VBus5v/Other/IntN
  * Input:           none
  * Return:          true if set, false if clear
  * Description:     Returns the value of the GPIO pin
  *****************************************************************************/

AW_BOOL aw_GPIO_Get_IntN(void);


/*******************************************************************************
  * Function:        aw_GPIO_Cleanup
  * Input:           none
  * Return:          none
  * Description:     Frees any GPIO resources we may have claimed (eg. INT_N, VBus5V)
  *****************************************************************************/
void aw_GPIO_Cleanup(void);

int DeviceWrite(Port_t *port, AW_U8 reg_addr,
				AW_U8 length, AW_U8* data);

int DeviceRead(Port_t *port, AW_U8 reg_addr,
				AW_U8 length, AW_U8* data);

/*****************************************************************************/
/*****************************************************************************/
/************************         I2C Interface         **********************/
/*****************************************************************************/
/*****************************************************************************/
/*******************************************************************************
  * Function:        aw_I2C_WriteData
  * Input:           address - Destination register for write data
  *                  length - Number of data bytes to write
  *                  data - Data to write to the register at address
  * Return:          true on success, false otherwise
  * Description:     Write an unsigned byte to the I2C peripheral.
  *                  Blocking, with retries
  *****************************************************************************/
AW_BOOL aw_I2C_WriteData(AW_U8 address, AW_U8 length, AW_U8* data);

/*******************************************************************************
  * Function:        aw_I2C_ReadData
  * Input:           address - Source register for read data
  *                  data - Output storage
  * Return:          true on success, false otherwise
  * Description:     Read an unsigned byte from the I2C peripheral.
  *                  Blocking, with retries
  *****************************************************************************/
AW_BOOL aw_I2C_ReadData(AW_U8 address, AW_U8* data);

/*******************************************************************************
  * Function:        aw_I2C_ReadBlockData
  * Input:           address - Source register for read data
  *                  length - Number of sequential bytes to read
  *                  data - Output buffer
  * Return:          true on success, false otherwise
  * Description:     Read a block of unsigned bytes from the I2C peripheral.
  *****************************************************************************/
AW_BOOL aw_I2C_ReadBlockData(AW_U8 address, AW_U8 length, AW_U8* data);


/*****************************************************************************/
/*****************************************************************************/
/************************        Timer Interface        **********************/
/*****************************************************************************/
/*****************************************************************************/

/*******************************************************************************
  * Function:        aw_Delay10us
  * Input:           delay10us: Time to delay, in 10us increments
  * Return:          none
  * Description:     Delays the given amount of time
  *****************************************************************************/
void aw_Delay10us(AW_U32 delay10us);

AW_U64 get_system_time_ms(void);

/*****************************************************************************/
/*****************************************************************************/
/************************        SysFS Interface        **********************/
/*****************************************************************************/
/*****************************************************************************/
/*******************************************************************************
  * Function:        aw_Sysfs_Init
  * Input:           none
  * Return:          none
  * Description:     Initializes the sysfs objects (used for user-space access)
  *****************************************************************************/
void aw_Sysfs_Init(void);

/*****************************************************************************/
/*****************************************************************************/
/************************        Driver Helpers         **********************/
/*****************************************************************************/
/*****************************************************************************/
/*******************************************************************************
  * Function:        aw_InitializeCore
  * Input:           none
  * Return:          none
  * Description:     Calls core initialization functions
  *****************************************************************************/
void aw_InitializeCore(void);

/*******************************************************************************
  * Function:        aw_IsDeviceValid
  * Input:           none
  * Return:          true if device is valid, false otherwise
  * Description:     Verifies device contents via I2C read
  *****************************************************************************/
AW_BOOL aw_IsDeviceValid(void);

/*******************************************************************************
  * Function:        aw_reset
  * Input:           none
  * Return:          none
  * Description:     reset aw35615 by assert SW_RES
  *****************************************************************************/
AW_BOOL aw_reset(void);

/*******************************************************************************
  * Function:        aw_InitChipData
  * Input:           none
  * Return:          none
  * Description:     Initializes our driver chip struct data
  *****************************************************************************/
void aw_InitChipData(void);

/*****************************************************************************/
/*****************************************************************************/
/************************       Threading Helpers       **********************/
/*****************************************************************************/
/*****************************************************************************/

/*******************************************************************************
  * Function:        aw_EnableInterrupts
  * Input:           none
  * Return:          0 on success, error code on failure
  * Description:     Initializaes and enables the INT_N interrupt.
  *                  NOTE: The interrupt may be triggered at any point once this is called.
  *                  NOTE: The Int_N GPIO must be intialized prior to using this function.
  *****************************************************************************/
AW_S32 aw_EnableInterrupts(void);
void aw35615_init_event_handler(void);

AW_BOOL aw_set_pdo(AW_U16 obj_num, AW_U16 obj_cur);
AW_BOOL aw_set_apdo(AW_U16 apdo_vol, AW_U16 apdo_cur);

#endif  // __AW_PLATFORM_HELPERS_H_

