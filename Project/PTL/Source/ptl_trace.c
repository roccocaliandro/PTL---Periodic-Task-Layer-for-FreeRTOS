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

/**
 * @brief Initialize the circular trace buffer and internal index.
 * Resets write index and wrap-around flag to get clean start of trace.
 */
void PTL_TraceInit(void)
{
    ulWriteIndex = 0;
    xBufferWrapped = pdFALSE;
}

/**
 * @brief Logs an event into the circular trace buffer.
 *
 * Stores the task name, event type, and timestamp in the buffer at the current
 * write index. Increments the index effectively in a circular manner.
 * Safe for use in Kernel Hooks and ISRs.
 *
 * @param pcTaskName Pointer to the task name string.
 * @param eType      Function or system event type.
 * @param xTime      Current tick count.
 */
void PTL_LogEvent(const char* pcTaskName, PTL_EventType_t eType, TickType_t xTime)
{
    /* Record event data directly into the pre-allocated buffer */
    xTraceBuffer[ulWriteIndex].pcTaskName = pcTaskName;
    xTraceBuffer[ulWriteIndex].eEvent = eType;
    xTraceBuffer[ulWriteIndex].xTimestamp = xTime;

    ulWriteIndex++;
    if (ulWriteIndex >= PTL_TRACE_BUFFER_SIZE)
    {
        ulWriteIndex = 0;
        xBufferWrapped = pdTRUE;
    }
}

void PTL_PrintTrace(void) { }
