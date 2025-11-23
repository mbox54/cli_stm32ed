/*
 * serv_timer.c
 *
 *  Created on: 9 ���. 2024 �.
 *      Author: standalone
 */

////////////////////////////////////////////////////////////
/// \section includes
////////////////////////////////////////////////////////////
#include "serv_timer.h"


////////////////////////////////////////////////////////////
/// \section Function Implementation
////////////////////////////////////////////////////////////

ServTime_t Time_getNow(void)
{
	// get time clock
	ServTime_t global_time = 0;
	/// \note xilinx time
//	XTime_GetTime(&global_time);

	/// \note Stm32_HAL time
	global_time = HAL_GetTick();

	return global_time;
}

void Time_update(ServTime_t* time_now)
{
	*time_now = Time_getNow();
}

#ifdef SERV_TIMER_MICROS
u64 Time_elapsedMicro(ServTime_t from_time)
{
	XTime time_now = Time_getNow();

	ServTime_t time_period = 0;
	if (time_now > from_time)
	{
		time_period = time_now - from_time;
	}
	else
	{
		time_period = UINT64_MAX - from_time + time_now;
	}

	// to format microsecond
	time_period = time_period / (COUNTS_PER_SECOND / 1000000);

	return time_period;
}

u64 Time_elapsedMilli(ServTime_t from_time)
{
	return Time_elapsedMicro(from_time) / 1000;
}

int Time_expiredMicro(ServTime_t from_time, u64 period_us)
{
	if (Time_elapsedMicro(from_time) >= period_us)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}
#else
ServTimeMillis_t Time_elapsedMilli(ServTime_t from_time)
{
	// get time now
	/// \note Xilinx tick source
	//XTime time_now = Time_getNow();
	ServTime_t time_now = HAL_GetTick();

	ServTime_t time_period = 0;
	if (time_now > from_time)
	{
		time_period = time_now - from_time;
	}
	else
	{
		time_period = SERV_TIMER_MAX - from_time + time_now;
	}

	// to format microsecond
	/// \note Xilinx tick
	//time_period = time_period / (COUNTS_PER_SECOND / 1000000);

	return time_period;
}
#endif


int Time_expiredMilli(ServTime_t from_time, ServTimeMillis_t period)
{
	if (Time_elapsedMilli(from_time) >= period)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

void Time_setExpiredMilli(ServTime_t* from_time, ServTimeMillis_t period)
{
	// period to format time
	/// \note Xilinx tics
	//u64 period_tick = period_ms * (COUNTS_PER_SECOND / 1000);
	ServTimeMillis_t period_tick = period;

	if (*from_time > period_tick)
	{
		*from_time -= period_tick;
	}
	else
	{
		*from_time = SERV_TIMER_MAX - period_tick + *from_time;
	}
}
