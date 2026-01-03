/*
 * PTL Trace System Header
 */

#ifndef PTL_TRACE_H
#define PTL_TRACE_H

#include "FreeRTOS.h"
#include "ptl_events.h"
#include "task.h"

/* Trace Record Structure */
typedef struct {
  const char *pcTaskName; /* Pointer to task name (fastest access) */
  ePTLEventType eEvent;   /* Event type */
  TickType_t xTimestamp;  /* Timestamp in ticks */
} PTL_TraceRecord_t;

/* Trace Buffer Size (Adjust as needed for memory constraints) */
#define PTL_TRACE_BUFFER_SIZE (128)

/*
 * API Function Declarations
 */

/*
 * Log a trace event to the circular buffer.
 * Safe to call from Kernel Hooks / ISRs.
 *
 * @param pcTaskName: Name of the task involved (or NULL for system events/Idle)
 * @param eEvent: The type of event being recorded
 */
void PTL_LogEvent(const char *pcTaskName, ePTLEventType eEvent);

/*
 * Print the recorded trace to stdout.
 * NOT safe to call from ISR or critical sections (uses printf).
 * Intended for offline analysis or when scheduler is stopped.
 */
void PTL_PrintTrace(void);

#endif /* PTL_TRACE_H */