/**
 * PTL Trace System Source
 * Implementation for Time-Triggered Scheduler Trace
 */

#include "ptl_trace.h"
#include "uart.h"
#include <stdio.h>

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
 * PTL_LogEvent
 * Logs an event to the circular buffer.
 */
void PTL_LogEvent(const char *pcTaskName, ePTLEventType eEvent) {

}

/**
 * PTL_PrintTrace
 * Prints the trace buffer to stdout.
 */
void PTL_PrintTrace(void) {

}