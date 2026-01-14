#include "ptl.h"
#include "ptl_trace.h"
#include "ptl_events.h"
#include "uart.h"
#include <string.h>

/*============================================================================
 * PRIVATE DATA
 *===========================================================================*/
static PTL_TaskObj_t xTaskPool[PTL_MAX_TASKS];
static UBaseType_t uxRegisteredTaskCount = 0;
static BaseType_t xIsInitialized = pdFALSE;

/* Global config (stored at init) */
static PTL_OverrunPolicy_t eGlobalPolicy = PTL_POLICY_SKIP;
static volatile BaseType_t xTracingEnabled = pdFALSE;
static UBaseType_t uxMaxTasksAllowed = 0;

/*============================================================================
 * EXTERNAL 
 *===========================================================================*/
extern BaseType_t PTL_Scheduler_Start(void);

/*============================================================================
 * HELPER: Integer to String
 *===========================================================================*/
static void prvUint32ToString(uint32_t num, char* buf)
{
    char temp[12];
    int i = 0;
    
    if (num == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    
    while (num > 0) {
        temp[i++] = '0' + (num % 10);
        num /= 10;
    }
    
    int j = 0;
    while (i > 0) {
        buf[j++] = temp[--i];
    }
    buf[j] = '\0';
}

/*============================================================================
 * GENERIC TASK WRAPPER
 *===========================================================================*/
void PTL_GenericWrapper(void* pvParameters)
{
    PTL_TaskObj_t* pxTask = (PTL_TaskObj_t*)pvParameters;
    TickType_t xEffectiveDeadline;
    
    configASSERT(pxTask != NULL);
    configASSERT(pxTask->xConfig.pvEntryFunction != NULL);
    
    /* Effective deadline: if D=0, use T */
    xEffectiveDeadline = (pxTask->xConfig.xDeadline > 0) ? 
                          pxTask->xConfig.xDeadline : 
                          pxTask->xConfig.xPeriod;
    
    for (;;)
    {
        /*--------------------------------------------------------------------
         * STEP 1: WAIT for notification from Member 1's scheduler
         *-------------------------------------------------------------------*/
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        
        /*--------------------------------------------------------------------
         * STEP 2: Mark ACTIVE, log start
         *-------------------------------------------------------------------*/
        pxTask->xIsActive = pdTRUE;
        TickType_t xJobStartTime = xTaskGetTickCount();
        
        if (xTracingEnabled)
        {
            PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_START, xJobStartTime);
        }
        
        /*--------------------------------------------------------------------
         * STEP 3: EXECUTE user job body
         *-------------------------------------------------------------------*/
        pxTask->xConfig.pvEntryFunction(pxTask->xConfig.pvParameters);
        
        /*--------------------------------------------------------------------
         * STEP 4: Record finish, log end
         *-------------------------------------------------------------------*/
        TickType_t xJobEndTime = xTaskGetTickCount();
        
        if (xTracingEnabled)
        {
            PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_COMPLETE, xJobEndTime);
        }

        
        /*--------------------------------------------------------------------
         * STEP 5: CHECK DEADLINE (F_k > R_k + D)
         *-------------------------------------------------------------------*/
        TickType_t xAbsoluteDeadline = pxTask->xCurrentReleaseTime + xEffectiveDeadline;
        
        if (xJobEndTime > xAbsoluteDeadline)
        {
            pxTask->xDeadlineMissed = pdTRUE;
            pxTask->ulDeadlineMisses++;
            
            if (xTracingEnabled)
            {
                PTL_LogEvent(pxTask->xConfig.pcName, PTL_EVENT_DEADLINE_MISS, xJobEndTime);
            }
            
            UART_printf("[PTL] DEADLINE MISS: ");
            UART_printf(pxTask->xConfig.pcName);
            UART_printf("\n");
        }
        else
        {
            pxTask->xDeadlineMissed = pdFALSE;
        }
        
        /*--------------------------------------------------------------------
         * STEP 6: Mark COMPLETE
         *-------------------------------------------------------------------*/
        pxTask->xIsActive = pdFALSE;
        pxTask->ulJobsCompleted++;
    }
}

/*============================================================================
 * PTL_Init
 *===========================================================================*/
BaseType_t PTL_Init(const PTL_GlobalConfig_t* pxGlobalConfig,
                    const PTL_TaskConfig_t* pxTaskConfigs, 
                    UBaseType_t uxTaskCount)
{
    char numBuf[12];
    
    /* Input validation */
    if (pxGlobalConfig == NULL || pxTaskConfigs == NULL)
    {
        UART_printf("[PTL] Error: NULL config\n");
        return pdFAIL;
    }
    
    if (uxTaskCount == 0 || uxTaskCount > PTL_MAX_TASKS)
    {
        UART_printf("[PTL] Error: Invalid task count\n");
        return pdFAIL;
    }
    
    if (uxTaskCount > pxGlobalConfig->uxMaxTasks)
    {
        UART_printf("[PTL] Error: Exceeds max_tasks\n");
        return pdFAIL;
    }
    
    if (xIsInitialized == pdTRUE)
    {
        UART_printf("[PTL] Error: Already initialized\n");
        return pdFAIL;
    }
    
    /* Store global config */
    eGlobalPolicy = pxGlobalConfig->eOverrunPolicy;
    xTracingEnabled = pxGlobalConfig->xTracingEnabled;
    uxMaxTasksAllowed = pxGlobalConfig->uxMaxTasks;
    
    /* Initialize trace system if enabled */
    if (xTracingEnabled)
    {
        PTL_TraceInit();
    }
    
    UART_printf("[PTL] Initializing ");
    prvUint32ToString(uxTaskCount, numBuf);
    UART_printf(numBuf);
    UART_printf(" tasks...\n");
    
    /* Create wrapper tasks */
    for (UBaseType_t i = 0; i < uxTaskCount; i++)
    {
        PTL_TaskObj_t* pxTask = &xTaskPool[i];
        const PTL_TaskConfig_t* pxConfig = &pxTaskConfigs[i];
        
        if (pxConfig->pvEntryFunction == NULL)
        {
            UART_printf("[PTL] Error: NULL entry function\n");
            return pdFAIL;
        }
        
        /* Copy configuration */
        memcpy(&pxTask->xConfig, pxConfig, sizeof(PTL_TaskConfig_t));
        
        /* If deadline=0, use period */
        if (pxTask->xConfig.xDeadline == 0)
        {
            pxTask->xConfig.xDeadline = pxTask->xConfig.xPeriod;
        }
        
        /* Initialize runtime state */
        pxTask->xTaskHandle         = NULL;
        pxTask->xNextReleaseTime    = 0;  
        pxTask->xCurrentReleaseTime = 0;
        pxTask->xIsActive           = pdFALSE;
        pxTask->xDeadlineMissed     = pdFALSE;
        pxTask->ulJobsCompleted     = 0;
        pxTask->ulDeadlineMisses    = 0;
        pxTask->ulOverrunKills      = 0;
        pxTask->ulOverrunCatchUps   = 0;
        pxTask->ulOverrunSkips      = 0;
        
        /* Create FreeRTOS task */
        BaseType_t xResult = xTaskCreate(
            PTL_GenericWrapper,
            pxConfig->pcName,
            pxConfig->usStackDepth,
            (void*)pxTask,
            pxConfig->uxPriority,
            &pxTask->xTaskHandle
        );
        
        if (xResult != pdPASS)
        {
            UART_printf("[PTL] Error: Task creation failed\n");
            return pdFAIL;
        }
        
        UART_printf("[PTL] Created: ");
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
    if (xIsInitialized != pdTRUE)
    {
        UART_printf("[PTL] Error: Not initialized\n");
        return pdFAIL;
    }
    
    UART_printf("[PTL] Starting dispatcher...\n");
    return PTL_Scheduler_Start();
}

/*============================================================================
 * UTILITY FUNCTIONS
 *===========================================================================*/
BaseType_t PTL_IsTracingEnabled(void)
{
    return xTracingEnabled;
}

PTL_OverrunPolicy_t PTL_GetPolicy(void)
{
    return eGlobalPolicy;
}

void PTL_GetTaskStats(UBaseType_t uxTaskIndex, uint32_t* pulJobs, 
                      uint32_t* pulMisses, uint32_t* pulOverruns)
{
    if (uxTaskIndex >= uxRegisteredTaskCount)
        return;
    
    PTL_TaskObj_t* pxTask = &xTaskPool[uxTaskIndex];
    
    taskENTER_CRITICAL();
    if (pulJobs)     *pulJobs     = pxTask->ulJobsCompleted;
    if (pulMisses)   *pulMisses   = pxTask->ulDeadlineMisses;
    if (pulOverruns) *pulOverruns = pxTask->ulOverrunSkips + 
                                    pxTask->ulOverrunKills + 
                                    pxTask->ulOverrunCatchUps;
    taskEXIT_CRITICAL();
}

PTL_TaskObj_t* PTL_GetTaskList(UBaseType_t* puxCount)
{
    if (puxCount != NULL)
        *puxCount = uxRegisteredTaskCount;
    return xTaskPool;
}