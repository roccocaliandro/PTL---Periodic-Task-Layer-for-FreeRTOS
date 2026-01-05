/**
 * @file    ptl_trace. c
 * @brief   PTL Trace
 * @author  Member 3 (Group 38)
 */

#include "ptl_trace.h"
#include "uart.h"

/**
 * Trace Buffer Storage
 * Static array in RAM for fast access.
 */
static PTL_TraceRecord_t xTraceBuffer[PTL_TRACE_BUFFER_SIZE];

/**
 * Write Index
 * Points to the NEXT available slot in the buffer.
 */
static volatile uint32_t ulWriteIndex = 0;

/**
 * Buffer Full Flag
 * Used to correctly identify the start of the trace (oldest record)
 * when the buffer has wrapped around.
 */
static BaseType_t xBufferWrapped = pdFALSE;

void PTL_TraceInit(void) { }

void PTL_LogEvent(const char* pcTaskName, PTL_EventType_t eType, TickType_t xTime)
{
    (void)pcTaskName;
    (void)eType;
    (void)xTime;
}

void PTL_PrintTrace(void) { }
