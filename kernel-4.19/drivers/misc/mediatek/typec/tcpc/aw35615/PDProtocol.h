/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : PDProtocol.h
 * Author        : awinic
 * Date          : 2021-09-10
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/
#ifndef _PDPROTOCOL_H_
#define	_PDPROTOCOL_H_

/////////////////////////////////////////////////////////////////////////////
//                              Required headers
/////////////////////////////////////////////////////////////////////////////
#include "platform.h"
#include "Port.h"

#ifdef AW_DEBUG
#include "Log.h"
#endif /* AW_DEBUG */

/* USB PD Protocol Layer Routines */
void USBPDProtocol(Port_t *port);
void ProtocolSendCableReset(Port_t *port);
void ProtocolIdle(Port_t *port);
void ProtocolResetWait(Port_t *port);
void ProtocolRxWait(void);
void ProtocolGetRxPacket(Port_t *port, AW_BOOL HeaderReceived);
void ProtocolTransmitMessage(Port_t *port);
void ProtocolSendingMessage(Port_t *port);
void ProtocolWaitForPHYResponse(void);
void ProtocolVerifyGoodCRC(Port_t *port);
void ProtocolSendGoodCRC(Port_t *port, SopType sop);
void ProtocolLoadSOP(Port_t *port, SopType sop);
void ProtocolLoadEOP(Port_t *port);
void ProtocolSendHardReset(Port_t *port);
void ProtocolFlushRxFIFO(Port_t *port);
void ProtocolFlushTxFIFO(Port_t *port);
void ResetProtocolLayer(Port_t *port, AW_BOOL ResetPDLogic);

#ifdef AW_DEBUG
/* Logging and debug functions */
AW_BOOL StoreUSBPDToken(Port_t *port, AW_BOOL transmitter,
                         USBPD_BufferTokens_t token);
AW_BOOL StoreUSBPDMessage(Port_t *port, sopMainHeader_t Header,
                           doDataObject_t* DataObject,
                           AW_BOOL transmitter, AW_U8 SOPType);
AW_U8 GetNextUSBPDMessageSize(Port_t *port);
AW_U8 GetUSBPDBufferNumBytes(Port_t *port);
AW_BOOL ClaimBufferSpace(Port_t *port, AW_S32 intReqSize);
AW_U8 ReadUSBPDBuffer(Port_t *port, AW_U8* pData, AW_U8 bytesAvail);

void SendUSBPDHardReset(Port_t *port);

#endif /* AW_DEBUG */

#endif	/* _PDPROTOCOL_H_ */

