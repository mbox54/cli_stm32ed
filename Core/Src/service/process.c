/**
  ******************************************************************************
  * @file           : transcievers.c
  * @brief          : This file contains library with coop-task proc functions.
  *                   
  ******************************************************************************
  * @attention
  *
  * ver. 1.0
  * ELCUB
  * 09.03.2021
  *
  ******************************************************************************
  */
 

////////////////////////////////////////////////////////////	
// Includes
////////////////////////////////////////////////////////////
// ide libs and specifics
#include "process.h"


//////////////////////////////////////////////////////////// 
// Function
////////////////////////////////////////////////////////////

/* static prototypes */
static uint32_t Process_HAL_GetTick(void);


// ====================================
// ** hardware abstraction **
// ====================================

static uint32_t Process_HAL_GetTick(void)
{
	return HAL_GetTick();
}


// ====================================
// ** support **
// ====================================

// clock source

/** NOTES:
 * 1 tick = 1 ms
 * MAX period can be keep = 
 * 2^32 ms = 4.294.967.296 ms = 1193 hours (49.7 days)
 */ 
int Process_CheckTimer_ms(uint32_t dwTimerValue, uint32_t dwTimeoutValue)
{
	// get current time
	uint32_t dwTick = Process_HAL_GetTick();

	// check for timer next round event
	// NOTE: it can't define a count of rounds
	uint32_t dwTimerNormalized;
	if (dwTick < dwTimerValue)
	{
		// [NEXT ROUND OCCURRED]

		// correct timeout to regular
		dwTimerNormalized = 0xFFFFFFFF - dwTimerValue;
		dwTimerNormalized += dwTick;
		dwTimerNormalized++;
	}
	else
	{
		dwTimerNormalized = dwTick - dwTimerValue;
	}

	// check timeout event
	if (dwTimerNormalized > dwTimeoutValue)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}


void Process_HAL_UpdateTimer_ms(uint32_t *dwTimerVariable)
{
	*dwTimerVariable = Process_HAL_GetTick();
}


// process member functions prototypes 

void Process_Reset(void *hTPeriodic)
{
	// get process variable
	process_periodic_t *p_hPeriodic;
	p_hPeriodic = (process_periodic_t *)hTPeriodic;

	// check null pointer
	if (p_hPeriodic == NULL)
	{
		// [NULL]

		return;
	}

	// update Timestamp with current value
	p_hPeriodic->Ttime.dwTimestamp = Process_HAL_GetTick();
}

/** NOTES:
 * returned "true" if period ends, false if period hasn't ended. 
 */ 
int Process_Check(void *hTPeriodic)
{
	// get process variable
	process_periodic_t *p_hPeriodic;
	p_hPeriodic = (process_periodic_t *)hTPeriodic;

	// check null pointer
	if (p_hPeriodic == NULL)
	{
		// [NULL]

		return -1;
	}

	// call check proc
	int iResult = Process_CheckTimer_ms(p_hPeriodic->Ttime.dwTimestamp, p_hPeriodic->Ttime.iPeriod);

	// check complete
	if (iResult)
	{
		// [COMPLETE]

		// check auto/manual function call
		if (!p_hPeriodic->bManualFunctCall)
		{
			// [AUTO]

			p_hPeriodic->Funct();
		}

		// check auto/manual reset
		if (!p_hPeriodic->bManualResetMode)
		{
			// [AUTO]

			p_hPeriodic->Ttime.dwTimestamp = Process_HAL_GetTick();	
		}
	}

	return iResult;	
}


// ====================================
// ** general **
// ====================================

int Process_Setup(void *hTPeriodic, void Reset(void), 
	int Check(void), void Funct(void), 
	int iPeriod, char bManualResetMode, char bManualFunctCall)
{	
	// get process variable
	process_periodic_t *p_hPeriodic;
	p_hPeriodic = (process_periodic_t *)hTPeriodic;

	// check null pointer
	if (p_hPeriodic == NULL)
	{
		// [NULL]

		return -1;
	}

	// set operation mode
	p_hPeriodic->bManualResetMode = bManualResetMode;
	p_hPeriodic->bManualFunctCall = bManualFunctCall;

	// set pointers to functions
	p_hPeriodic->Reset = Reset;
	p_hPeriodic->Check = Check;

	if (p_hPeriodic->bManualFunctCall)
	{
		// [MANUAL CALL]

		p_hPeriodic->Funct = NULL;
	}
	else
	{
		// [AUTO CALL]

		p_hPeriodic->Funct = Funct;
	}
	
	// set Timestamp, set Period
	p_hPeriodic->Ttime.dwTimestamp = Process_HAL_GetTick();
	p_hPeriodic->Ttime.iPeriod = iPeriod;

	return 0;
}

// EOF