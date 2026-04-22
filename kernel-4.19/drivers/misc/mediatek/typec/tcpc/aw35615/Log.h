/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : Log.h
 * Author        : awinic
 * Date          : 2021-09-09
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/

#ifndef AW_LOG_H
#define	AW_LOG_H

#include "platform.h"

#ifdef AW_DEBUG

#define LOG_SIZE 64

typedef struct{
    AW_U16 state;
    AW_U16 time_ms;
    AW_U16 time_s;
} StateLogEntry;

typedef struct{
    StateLogEntry logQueue[ LOG_SIZE ];
    AW_U8 Start;
    AW_U8 End;
    AW_U8 Count;
} StateLog;

/**
 * @brief Initializes the log values.
 *
 * @param log Pointer to the log structure
 * @return None
 */
void InitializeStateLog(StateLog *log);

/**
 * @brief Write a single state entry to the log and advance the log pointer
 *
 * @param log Pointer to the log structure
 * @param state Current state enum value
 * @param time Packed value - upper 16: seconds, lower 16: 0.1ms
 * @return AW_TRUE if successful (i.e. the log isn't full)
 */
AW_BOOL WriteStateLog(StateLog *log, AW_U16 state, AW_U32 time);

/**
 * @brief Read a single entry from the log and advance the log pointer
 *
 * @param log Pointer to the log structure
 * @param state Current state enum value
 * @param time_tenthms Timestamp (fraction value - 0.1ms resolution)
 * @param time_s Timestamp (seconds value)
 * @return AW_TRUE if successful (i.e. the log isn't empty)
 */
AW_BOOL ReadStateLog(StateLog *log, AW_U16 *state,
                      AW_U16 *time_tenthms, AW_U16 *time_s);

/**
 * @brief Fill a byte buffer with log data
 *
 * @param log Pointer to the log structure
 * @param data Byte array to copy log data into
 * @param bufLen Available space in data buffer
 * @return Number of bytes written into buffer
 */
AW_U32 GetStateLog(StateLog *log, AW_U8 *data, AW_U8 bufLen);

/**
 * @brief Check state of log, whether Full or Empty.
 *
 * @param log Pointer to the log structure
 * @return AW_TRUE or AW_FALSE, whether Full or Empty
 */
AW_BOOL IsStateLogFull(StateLog *log);
AW_BOOL IsStateLogEmpty(StateLog *log);

#endif // AW_DEBUG

#endif	/* AW_LOG_H */

