/**
 * @file    ptl_trace.h
 * @brief   PTL Trace System Header (Member 3 completes implementation)
 */

#ifndef PTL_TRACE_H
#define PTL_TRACE_H

#include "FreeRTOS.h"
#include "ptl_events.h"
#include "task.h"

/* Trace Record Structure */
typedef struct {
  const char *pcTaskName; /* Pointer to task name (fastest access) */
  PTL_EventType_t eEvent;   /* Event type */
  TickType_t xTimestamp;  /* Timestamp in ticks */
} PTL_TraceRecord_t;

/* Trace Buffer Size */
#define PTL_TRACE_BUFFER_SIZE (1024)

/**
 * Initialize the circular trace buffer and internal index.
 * Must be called before the scheduler starts.
 */
void PTL_TraceInit(void);

/**
 * Log a trace event to the circular buffer.
 * Safe to call from Kernel Hooks / ISRs.
 *
 * @param pcTaskName: Name of the task involved (or NULL for system events/Idle)
 * @param eEvent: The type of event being recorded
 */
void PTL_LogEvent(const char *pcTaskName, PTL_EventType_t eType,
                  TickType_t xTime);

/**
 * Print the recorded trace to stdout.
 */
void PTL_PrintTrace(void);

/**
 * Idle Hook to count idle cycles for CPU load analysis.
 */
void vApplicationIdleHook( void );

#endif /* PTL_TRACE_H */