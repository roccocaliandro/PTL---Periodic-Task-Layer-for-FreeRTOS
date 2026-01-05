/**
 * @file    ptl_trace.h
 * @brief   PTL Trace System Header (Member 3 completes implementation)
 */

#ifndef PTL_TRACE_H
#define PTL_TRACE_H

#include "FreeRTOS.h"

typedef enum {
    PTL_EVENT_RELEASE,
    PTL_EVENT_START,
    PTL_EVENT_END,
    PTL_EVENT_DEADLINE_MISS,
    PTL_EVENT_OVERRUN_SKIP,
    PTL_EVENT_OVERRUN_KILL,
    PTL_EVENT_OVERRUN_CATCHUP,
    PTL_EVENT_CONTEXT_IN,
    PTL_EVENT_CONTEXT_OUT
} PTL_EventType_t;

void PTL_TraceInit(void);
void PTL_LogEvent(const char* pcTaskName, PTL_EventType_t eType, TickType_t xTime);
void PTL_PrintTrace(void);

#endif /* PTL_TRACE_H */