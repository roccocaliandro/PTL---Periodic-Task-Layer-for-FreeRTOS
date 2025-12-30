/*
 * PTL Trace Events
 * Definition of trace event types.
 * Separated to allow inclusion in FreeRTOSConfig.h
 */

#ifndef PTL_EVENTS_H
#define PTL_EVENTS_H

/* Trace Event Types */
typedef enum
{
    PTL_EVT_SWITCH_IN = 0,
    PTL_EVT_SWITCH_OUT,
    PTL_EVT_DEADLINE_MISS,
    PTL_EVT_IDLE_START,
    PTL_EVT_IDLE_END
} ePTLEventType;

#endif /* PTL_EVENTS_H */
