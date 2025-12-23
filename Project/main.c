#include "FreeRTOS.h"
#include "task.h"

#include "uart.h"

#define N_ITERATIONS    100
#define mainTASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )

void vTaskFunction(void *pvParameters);
void vTaskFunction2(void *pvParameters);
void vTaskFibonacci(void *pvParameters);

int main(int argc, char **argv){

	(void) argc;
	(void) argv;

    UART_init();

	xTaskCreate(
		// Function which implements the task
		vTaskFunction,
		// Name of the task (debug purposes, not used by the kernel)
		"Task1",
		// Stack to allocate to the task
		configMINIMAL_STACK_SIZE,
		// Parameter passed to the task. Not needed for Hello World example
		NULL,
		// Priority assigned to the task
		mainTASK_PRIORITY,
		// Task handle. Not required
		NULL
	);

	xTaskCreate(
		// Function which implements the task
		vTaskFunction2,
		// Name of the task (debug purposes, not used by the kernel)
		"Task2",
		// Stack to allocate to the task
		configMINIMAL_STACK_SIZE,
		// Parameter passed to the task. Not needed for Hello World example
		NULL,
		// Priority assigned to the task
		mainTASK_PRIORITY,
		// Task handle. Not required
		NULL
	);




	vTaskStartScheduler();

	// If everything ok should never reach here
    for( ; ; );
}

/* Task Function */
void vTaskFunction(void *pvParameters) {

	const char *pcTaskName = "Task 1 is running\n";
	volatile unsigned long ul;
	(void) pvParameters;

	for( ;; )
	{
		// Print out the name of this task
		UART_printf(pcTaskName);

		// Delay for a period. This time is specified in ticks, the constant
		// portTICK_PERIOD_MS can be used to convert to real time.
		for( ul = 0; ul < N_ITERATIONS; ul++ )
		{
			// Just wasting time
		}

		//vTaskDelay( 100 / portTICK_PERIOD_MS );
	}


 
}


void vTaskFunction2(void *pvParameters) {

	const char *pcTaskName = "Task 2 is running\n";
	volatile unsigned long ul;
	(void) pvParameters;

	for( ;; )
	{
		// Print out the name of this task
		UART_printf(pcTaskName);

		// Delay for a period. This time is specified in ticks, the constant
		// portTICK_PERIOD_MS can be used to convert to real time.
		for( ul = 0; ul < N_ITERATIONS; ul++ )
		{
			// Just wasting time
		}

		//vTaskDelay( 100 / portTICK_PERIOD_MS );
	}


}
