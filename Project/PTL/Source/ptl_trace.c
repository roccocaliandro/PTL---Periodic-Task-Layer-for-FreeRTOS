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

/* CPU Load Counters */
static volatile uint32_t ulIdleCycleCount = 0;

/* Lookup table: enum convertion to a string */
static const char* pcEventNames[] = {
    "SWITCH_IN",
    "JOB_START",
    "JOB_END",
    "SWITCH_OUT",
    "DEADLINE_MISS",
    "IDLE_START",
    "IDLE_END"
};

/**
 * @brief Initialize the circular trace buffer and internal index.
 * Resets write index and wrap-around flag to get clean start of trace.
 */
void PTL_TraceInit(void)
{
    ulWriteIndex = 0;
    xBufferWrapped = pdFALSE;
    ulIdleCycleCount = 0;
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
    /* --- CRITICAL SECTION ---
     * Prevents tasks from interrupting the following operations.
     */
    /* Record event data directly into the pre-allocated buffer */
    taskENTER_CRITICAL();
    {
        /* Record event data */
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
    taskEXIT_CRITICAL();
}

/**
 * @brief Prints the recorded trace history to the console.
 *
 * Scans the circular buffer and prints events in chronological order.
 * Handles the wrap-around case to ensure the oldest event is printed first.
 * Uses standard printf for output.
 */
/**
 * @brief Prints trace.
 * NOTE: Printing pauses the Real-Time system (because of UART).
 * Only call this at the END of the experiment.
 */
void PTL_PrintTrace(void)
{
    uint32_t i;
    uint32_t ulCount;
    uint32_t ulStartIndex;
    char pcBuffer[128]; 

    taskENTER_CRITICAL();

    if( xBufferWrapped == pdTRUE )
    {
        ulCount = PTL_TRACE_BUFFER_SIZE;
        ulStartIndex = ulWriteIndex;
    }
    else
    {
        ulCount = ulWriteIndex;
        ulStartIndex = 0;
    }

    taskEXIT_CRITICAL();

    UART_printf("\n==========================================\n");
    snprintf(pcBuffer, sizeof(pcBuffer), "         PTL TRACE DUMP (Size: %d)       \n", PTL_TRACE_BUFFER_SIZE);
    UART_printf(pcBuffer);
    UART_printf("==========================================\n");
    UART_printf("Time(ms)\tEventID\t\tTask Name\n");
    UART_printf("------------------------------------------\n");

    for( i = 0; i < ulCount; i++ )
    {
        uint32_t ulActualIndex = ( ulStartIndex + i ) % PTL_TRACE_BUFFER_SIZE;
        PTL_TraceRecord_t *pxRec = &xTraceBuffer[ ulActualIndex ];

        /* Safety check for NULL names */
        const char* safeName = (pxRec->pcTaskName) ? pxRec->pcTaskName : "SYSTEM";
        
        /* Safety check for Event ID (to prevent crash if the enum is out of range) */
        const char* eventString = "UNKNOWN";
        if( pxRec->eEvent >= 0 && pxRec->eEvent < PTL_EVENT_COUNT ) {
            eventString = pcEventNames[ pxRec->eEvent ];
        }
        snprintf( pcBuffer, sizeof(pcBuffer), "%u\t\t%s\t\t%s\n", 
                (unsigned int)pxRec->xTimestamp, 
                eventString,
                safeName );
        
        UART_printf(pcBuffer);
    }
    
    snprintf(pcBuffer, sizeof(pcBuffer), "\nTotal Records: %u\n", (unsigned int)ulCount);
    UART_printf(pcBuffer);
    
    /* Idle Count(optional) */
    snprintf(pcBuffer, sizeof(pcBuffer), "Idle Hooks Calls: %u\n", (unsigned int)ulIdleCycleCount);
    UART_printf(pcBuffer);

    UART_printf("==========================================\n");
}

/* * HOOK per contare i cicli di Idle (Carico CPU).
 * Da abilitare in FreeRTOSConfig.h
 */
void vApplicationIdleHook( void )
{
    ulIdleCycleCount++;
}