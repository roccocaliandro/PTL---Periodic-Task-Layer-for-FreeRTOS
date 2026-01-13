/*
 * PTL Trace Events
 * Definition of trace event types.
 */

#ifndef PTL_EVENTS_H
#define PTL_EVENTS_H

/* Trace Event Types */
typedef enum
{
    PTL_EVENT_SWITCH_IN = 0,
    PTL_EVENT_START,
    PTL_EVENT_END,
    PTL_EVENT_SWITCH_OUT,
    PTL_EVENT_DEADLINE_MISS,
    PTL_EVENT_IDLE_START,
    PTL_EVENT_IDLE_END,
    
    PTL_EVENT_COUNT  /* Total number of event types, it has to be the last one */
} PTL_EventType_t;

#endif /* PTL_EVENTS_H */