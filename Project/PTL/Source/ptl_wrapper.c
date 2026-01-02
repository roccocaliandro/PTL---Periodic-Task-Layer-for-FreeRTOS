/**
 * @file    ptl_wrapper.c
 * @brief   PTL Task Wrapper and Initialization
 * @author  Member 2 (Group 38)
 */

#include "ptl.h"
#include "ptl_trace.h"
#include "uart.h"
#include <string.h>

/*============================================================================
 * PRIVATE VARIABLES
 *===========================================================================*/
static PTL_TaskObj_t xTaskPool[PTL_MAX_TASKS];
static UBaseType_t uxRegisteredTaskCount = 0;
static BaseType_t xIsInitialized = pdFALSE;

/*============================================================================
 * EXTERNAL (Member 1:  Scheduler)
 *===========================================================================*/
extern BaseType_t PTL_Scheduler_Start(void);

/*============================================================================
 * HELPER:  Integer to String
 *===========================================================================*/
static void prvUint32ToString(uint32_t num, char* buf)
{
    char temp[12];
    int i = 0;
    
    if(num == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    
    while(num > 0) {
        temp[i++] = '0' + (num % 10);
        num /= 10;
    }
    
    int j = 0;
    while(i > 0) {
        buf[j++] = temp[--i];
    }
    buf[j] = '\0';
}

/*============================================================================
 * TASK 2. 2:  GENERIC TASK WRAPPER
 *===========================================================================*/
static void prvPTL_GenericWrapper(void* pvParameters)
{
    PTL_TaskObj_t* pxTask = (PTL_TaskObj_t*)pvParameters;
    
    configASSERT(pxTask != NULL);
    configASSERT(pxTask->xConfig.pvEntryFunction != NULL);
    
    for(;;)
    {
        /* PHASE 1: Wait for release signal from dispatcher */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        
        /* PHASE 2: Job start */
        pxTask->xIsActive = pdTRUE;
        TickType_t xJobStartTime = xTaskGetTickCount();
        
        PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_START, xJobStartTime);
        
        /* PHASE 3: Execute user code */
        pxTask->xConfig.pvEntryFunction(pxTask->xConfig.pvParameters);
        
        /* PHASE 4: Job end + deadline check */
        TickType_t xJobEndTime = xTaskGetTickCount();
        pxTask->xIsActive = pdFALSE;
        
        PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_END, xJobEndTime);
        
        /* Deadline check:  Did we finish within D of release? */
        TickType_t xAbsoluteDeadline = pxTask->xCurrentReleaseTime + 
                                       pxTask->xConfig.xDeadline;
        
        if(xJobEndTime > xAbsoluteDeadline)
        {
            pxTask->xDeadlineMissed = pdTRUE;
            pxTask->ulDeadlineMisses++;
            
            PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_DEADLINE_MISS, xJobEndTime);
            
            UART_printf("[PTL] DEADLINE MISS: ");
            UART_printf(pxTask->xConfig.pcName);
            UART_printf("\n");
        }
        else
        {
            pxTask->xDeadlineMissed = pdFALSE;
        }
        
        pxTask->ulJobsCompleted++;
    }
}

/*============================================================================
 * TASK 2.3: PTL INITIALIZATION
 *===========================================================================*/
BaseType_t PTL_Init(const PTL_TaskConfig_t* pxTaskConfigs, UBaseType_t uxTaskCount)
{
    char numBuf[12];
    
    /* Input validation */
    if(pxTaskConfigs == NULL || uxTaskCount == 0 || uxTaskCount > PTL_MAX_TASKS)
    {
        UART_printf("[PTL] Error: Invalid parameters\n");
        return pdFAIL;
    }
    
    if(xIsInitialized == pdTRUE)
    {
        UART_printf("[PTL] Error: Already initialized\n");
        return pdFAIL;
    }
    
    /* Initialize trace system */
    PTL_TraceInit();
    
    TickType_t xInitTime = xTaskGetTickCount();
    
    UART_printf("[PTL] Initializing ");
    prvUint32ToString(uxTaskCount, numBuf);
    UART_printf(numBuf);
    UART_printf(" tasks.. .\n");
    
    /* Create wrapper tasks */
    for(UBaseType_t i = 0; i < uxTaskCount; i++)
    {
        PTL_TaskObj_t* pxTask = &xTaskPool[i];
        const PTL_TaskConfig_t* pxConfig = &pxTaskConfigs[i];
        
        if(pxConfig->pvEntryFunction == NULL)
        {
            UART_printf("[PTL] Error: NULL entry function\n");
            return pdFAIL;
        }
        
        /* Copy configuration */
        memcpy(&pxTask->xConfig, pxConfig, sizeof(PTL_TaskConfig_t));
        
        /* Initialize runtime state */
        pxTask->xNextReleaseTime    = xInitTime + pxConfig->xPeriod;
        pxTask->xCurrentReleaseTime = 0;
        pxTask->xIsActive           = pdFALSE;
        pxTask->xDeadlineMissed     = pdFALSE;
        pxTask->ulJobsCompleted     = 0;
        pxTask->ulDeadlineMisses    = 0;
        pxTask->ulOverrunSkips      = 0;
        pxTask->xTaskHandle         = NULL;
        
        /* Create FreeRTOS task */
        BaseType_t xResult = xTaskCreate(
            prvPTL_GenericWrapper,
            pxConfig->pcName,
            pxConfig->usStackDepth,
            (void*)pxTask,
            pxConfig->uxPriority,
            &pxTask->xTaskHandle
        );
        
        if(xResult != pdPASS)
        {
            UART_printf("[PTL] Error: Task creation failed\n");
            return pdFAIL;
        }
        
        UART_printf("[PTL] Created:  ");
        UART_printf(pxConfig->pcName);
        UART_printf("\n");
    }
    
    uxRegisteredTaskCount = uxTaskCount;
    xIsInitialized = pdTRUE;
    
    UART_printf("[PTL] Init complete\n");
    return pdPASS;
}

/*============================================================================
 * PTL_Start
 *===========================================================================*/
BaseType_t PTL_Start(void)
{
    if(xIsInitialized != pdTRUE)
    {
        UART_printf("[PTL] Error: Not initialized\n");
        return pdFAIL;
    }
    
    UART_printf("[PTL] Starting dispatcher.. .\n");
    return PTL_Scheduler_Start();
}

/*============================================================================
 * PTL_GetTaskStats
 *===========================================================================*/
void PTL_GetTaskStats(UBaseType_t uxTaskIndex, uint32_t* pulJobs, 
                      uint32_t* pulMisses, uint32_t* pulSkips)
{
    if(uxTaskIndex >= uxRegisteredTaskCount) return;
    
    PTL_TaskObj_t* pxTask = &xTaskPool[uxTaskIndex];
    
    taskENTER_CRITICAL();
    if(pulJobs)   *pulJobs   = pxTask->ulJobsCompleted;
    if(pulMisses) *pulMisses = pxTask->ulDeadlineMisses;
    if(pulSkips)  *pulSkips  = pxTask->ulOverrunSkips;
    taskEXIT_CRITICAL();
}

/*============================================================================
 * PTL_GetTaskList
 *===========================================================================*/
PTL_TaskObj_t* PTL_GetTaskList(UBaseType_t* puxCount)
{
    if(puxCount != NULL) *puxCount = uxRegisteredTaskCount;
    return xTaskPool;
}