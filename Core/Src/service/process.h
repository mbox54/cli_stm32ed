/**
  ******************************************************************************
  * @file           : process.h
  * @brief          : Header for process.c file.                   
  * 
  * user support extension
  ******************************************************************************
  * @attention
  * 
  * ver. 1.0
  * ELCUB
  * 09.03.2021
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __PROCESS_H
#define __PROCESS_H


////////////////////////////////////////////////////////////	
// Includes
////////////////////////////////////////////////////////////
// ide libs and specifics
#include "main.h"


////////////////////////////////////////////////////////////	
// Defines
////////////////////////////////////////////////////////////

// typedefs
struct process_time_t
{
	uint32_t dwTimestamp;
	int iPeriod;
};


typedef struct 
{
	// time info
	struct process_time_t Ttime;
	// mode of operation
	char bManualResetMode;
	char bManualFunctCall;
	// member funct
	void (*Reset)(void);
	int (*Check)(void);
	// user funct to call
	void (*Funct)(void);
} process_periodic_t;


//////////////////////////////////////////////////////////// 
// Function prototypes
////////////////////////////////////////////////////////////

// ====================================
// ** support **
// ====================================

// clock source

int Process_CheckTimer_ms(uint32_t dwTimerValue, uint32_t dwTimeoutValue);
void Process_HAL_UpdateTimer_ms(uint32_t *dwTimerVariable);

// process member functions prototypes 

void Process_Reset(void *hTPeriodic);
int Process_Check(void *hTPeriodic);


// ====================================
// ** general **
// ====================================

// main setup
int Process_Setup(void *hTPeriodic, void Reset(void), 
	int Check(void), void Funct(void), 
	int iPeriod, char bManualResetMode, char bManualFunctCall);


#endif	/* #ifndef __PROCESS_H */

// EOF

