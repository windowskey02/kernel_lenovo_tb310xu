/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : HostComm.h
 * Author        : awinic
 * Date          : 2021-09-10
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/

#ifndef _HOSTCOMM_H
#define _HOSTCOMM_H

#include "../platform.h"
#include "hcmd.h"
#include "../Port.h"

#ifdef AW_DEBUG
/**
 * @brief Intialize the host com
 * @param[in] port starting address of the port structures
 * @param[in] num number of ports defined
 */
void HCom_Init(Port_t *port, AW_U8 num);

/**
 * @brief Function to process the hostCom messages. Called when the input buffer
 * has a valid message.
 */
void HCom_Process(void);

/**
 * @brief Returns pointer to input buffer of length HCOM_MSG_LENGTH
 */
AW_U8* HCom_InBuf(void);

/**
 * @brief Returns pointer to output buffer of length HCOM_MSG_LENGTH
 */
AW_U8* HCom_OutBuf(void);
extern AW_BOOL aw_hcom_process_task(AW_U8 event_id, AW_U8 *p_inmsg, AW_U8 *p_outmsg);
#endif /* AW_DEBUG */

#endif	/* HOSTCOMM_H */
