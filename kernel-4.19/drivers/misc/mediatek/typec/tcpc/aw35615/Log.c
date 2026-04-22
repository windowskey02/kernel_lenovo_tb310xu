/*******************************************************************************
*
 **** Copyright (C), 2020-2021, Shanghai awinic technology Co.,Ltd.
                                               all rights reserved. ************
 *******************************************************************************
 * File Name     : Log.c
 * Author        : awinic
 * Date          : 2021-09-09
 * Description   : .C file function description
 * Version       : 1.0
 * Function List :
*
*******************************************************************************/
#include "Log.h"

#ifdef AW_DEBUG

void InitializeStateLog(StateLog *log)
{
    log->Count = 0;
    log->End = 0;
    log->Start = 0;
}

AW_BOOL WriteStateLog(StateLog *log, AW_U16 state, AW_U32 time)
{
    if(!IsStateLogFull(log))
    {
        AW_U8 index = log->End;
        log->logQueue[index].state = state;
        log->logQueue[index].time_s = time >> 16;     /* Upper 16: seconds */
        log->logQueue[index].time_ms = time & 0xFFFF; /* Lower 16: 0.1ms */

        log->End += 1;
        if(log->End == LOG_SIZE)
        {
            log->End = 0;
        }

        log->Count += 1;

        return AW_TRUE;
    }
    else
    {
        return AW_FALSE;
    }
}

AW_BOOL ReadStateLog(StateLog *log, AW_U16 * state,
                      AW_U16 * time_ms, AW_U16 * time_s)
{
    if(!IsStateLogEmpty(log))
    {
        AW_U8 index = log->Start;
        *state = log->logQueue[index].state;
        *time_ms = log->logQueue[index].time_ms;
        *time_s = log->logQueue[index].time_s;

        log->Start += 1;
        if(log->Start == LOG_SIZE)
        {
            log->Start = 0;
        }

        log->Count -= 1;
        return AW_TRUE;
    }
    else
    {
        return AW_FALSE;
    }
}

AW_U32 GetStateLog(StateLog *log, AW_U8 *data, AW_U8 bufLen)
{
    AW_S32 i;
    AW_S32 entries = log->Count;
    AW_U16 state_temp;
    AW_U16 time_tms_temp;
    AW_U16 time_s_temp;
    AW_U32 len = 0;

    for (i = 0; i < entries; i++)
    {
        if (bufLen < 5 ) { break; }
        if (ReadStateLog(log, &state_temp, &time_tms_temp, &time_s_temp))
        {
            data[len++] = state_temp;
            data[len++] = (AW_U8) time_tms_temp;
            data[len++] = (time_tms_temp >> 8);
            data[len++] = (AW_U8) time_s_temp;
            data[len++] = (time_s_temp) >> 8;
            bufLen -= 5;
        }
    }

    return len;
}
AW_BOOL IsStateLogFull(StateLog *log)
{
    return (log->Count == LOG_SIZE) ? AW_TRUE : AW_FALSE;
}

AW_BOOL IsStateLogEmpty(StateLog *log)
{
    return (!log->Count) ? AW_TRUE : AW_FALSE;
}

#endif /* AW_DEBUG */

