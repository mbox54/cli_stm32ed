/*
 * fifo_string.c
 *
 *  Created on: Nov 19, 2025
 *      Author: ming7
 */

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "fifo_string.h"


////////////////////////////////////////////////////////////
// \section Function
////////////////////////////////////////////////////////////
/* api */
int FifoStr_init(fstr_inst_t *inst, uint8_t* buffer, int buf_size)
{
	if ( (inst == 0) || (buffer == 0) )
	{
		return -1;
	}

	inst->strbuf = buffer;
	inst->str_max = buf_size;
	inst->str_index = 0;
	inst->acquired_pos = 0;

	return 0;
}

int FifoStr_reset(fstr_inst_t *inst)
{
	if ( (inst == 0) || (inst->strbuf == 0) )
	{
		return -1;
	}

	inst->str_index = 0;
	inst->acquired_pos = 0;

	return 0;
}

int FifoStr_emplace(fstr_inst_t *inst, uint8_t *data, int length)
{
	if ( (inst == 0) || (inst->strbuf == 0) )
	{
		return -1;
	}

    /* check max quantity exceeding */
    if (inst->str_index + length > inst->str_max)
    {
        // [max quantity]
        return -2;
    }

    /* emplace */
    memcpy(&inst->strbuf[inst->str_index], data, length);

	return 0;
}

int FifoStr_acquireAll(fstr_inst_t *inst, uint8_t **data, int* length)
{
	if ( (inst == 0) || (inst->strbuf == 0) || (*data == 0) || (length == 0))
	{
		return -1;
	}

	// check no new data present
	if (inst->str_index - inst->acquired_pos == 0)
	{
		return -2;
	}

	// calculate acquire
    *data = &inst->strbuf[inst->acquired_pos];
    *length = inst->str_index - inst->acquired_pos;

    // update acqured position
    inst->acquired_pos = inst->str_index;

	return 0;
}

int FifoStr_removeAcquired(fstr_inst_t *inst)
{
	if ( (inst == 0) || (inst->strbuf == 0) )
	{
		return -1;
	}

	// check already done
	if (inst->acquired_pos == 0)
	{
		return 0;
	}

	// check no new data present
	if (inst->str_index - inst->acquired_pos == 0)
	{
		// acquired all data
		inst->str_index = 0;
		inst->acquired_pos = 0;
	}
	else
	{
		// need to move
		for (int i = 0; i < inst->str_index - inst->acquired_pos; ++i)
		{
			inst->strbuf[i] = inst->strbuf[inst->acquired_pos + i];
		}
	}

	return 0;
}

int FifoStr_isFull(fstr_inst_t* inst, int space_needed)
{
	if ( (inst == 0) || (inst->strbuf == 0) )
	{
		return -1;
	}

    if (inst->str_index + space_needed > inst->str_max)
    {
        return 0;
    }
    else
    {
    	return 1;
    }
}

int FifoStr_isEmpty(fstr_inst_t *inst)
{
	if ( (inst == 0) || (inst->strbuf == 0) )
	{
		return -1;
	}

	if (inst->str_index - inst->acquired_pos == 0)
	{
		return 0;
	}
    else
    {
    	return 1;
    }
}
