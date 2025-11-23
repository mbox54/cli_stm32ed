/*
 * serv_timer.h
 *
 * @brief  time processes
 *
 *  Created on: 9 ���. 2024 �.
 *      Author: standalone
 */

#ifndef SRC_SUPPORT_SERV_TIMER_H_
#define SRC_SUPPORT_SERV_TIMER_H_

////////////////////////////////////////////////////////////
/// \section includes
////////////////////////////////////////////////////////////
/// \code: add time/clock source
//#include "xtime_l.h"
#include "stdint.h"
#include "stm32f0xx_hal.h"

/// \code: typedefs
typedef uint32_t ServTime_t;
typedef uint32_t ServTimeMillis_t;
#define SERV_TIMER_MAX 		UINT32_MAX


/// \parameter: clock source used microseconds
/// \note: enable if needed
//#define SERV_TIMER_MICROS


////////////////////////////////////////////////////////////
/// \section Function Interface
////////////////////////////////////////////////////////////
ServTime_t Time_getNow(void);
void Time_update(ServTime_t* time_now);

#ifdef SERV_TIMER_MICROS
u64 Time_elapsedMicro(ServTime_t from_time);
int Time_expiredMicro(ServTime_t from_time, u64 period_us);
#endif

ServTimeMillis_t Time_elapsedMilli(ServTime_t from_time);

int Time_expiredMilli(ServTime_t from_time, ServTimeMillis_t period_ms);
void Time_setExpiredMilli(ServTime_t* from_time, ServTimeMillis_t period_ms);


#endif /* SRC_SUPPORT_SERV_TIMER_H_ */
