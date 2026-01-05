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

/**
 * @brief Prints the recorded trace history to the console.
 *
 * Scans the circular buffer and prints events in chronological order.
 * Handles the wrap-around case to ensure the oldest event is printed first.
 * Uses standard printf for output.
 */
void PTL_PrintTrace(void)
{
    uint32_t i;
    uint32_t ulCount;
    uint32_t ulStartIndex;
    
    /* Buffer temporaneo per la formattazione (stack allocation) */
    char pcBuffer[80]; // 80 char sono sufficienti per una riga di log
    /* Calculate how many records to print and where to start */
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
    UART_printf("\n>>> PTL TRACE DUMP <<<\n");
    UART_printf("Time\tEvent\t\tTask Name\n");
    UART_printf("------------------------------------------\n");
    for( i = 0; i < ulCount; i++ )
    {
        uint32_t ulActualIndex = ( ulStartIndex + i ) % PTL_TRACE_BUFFER_SIZE;
        PTL_TraceRecord_t *pxRec = &xTraceBuffer[ ulActualIndex ];
        /* Formattazione in buffer locale */
        snprintf( pcBuffer, sizeof(pcBuffer), "%u\t%d\t\t%s\n", 
                (unsigned int)pxRec->xTimestamp, 
                (int)pxRec->eEvent, 
                (pxRec->pcTaskName ? pxRec->pcTaskName : "NULL") );
        
        /* Stampa diretta su UART */
        UART_printf(pcBuffer);
    }
    
    snprintf(pcBuffer, sizeof(pcBuffer), "Total Records: %u\n\n", (unsigned int)ulCount);
    UART_printf(pcBuffer);
    UART_printf("------------------------------------------\n");
}
