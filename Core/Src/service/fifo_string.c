/*
 * fifo_string.c
 *
 *  Created on: Nov 19, 2025
 *      Author: ming7
 *      Description: FIFO string buffer implementation
 *               (c) MING 2025
 *
 */

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "fifo_string.h"
#include <limits.h>


////////////////////////////////////////////////////////////
// \section Function
////////////////////////////////////////////////////////////
/* api */
int FifoStr_init(fstr_inst_t *inst, uint8_t* buffer, size_t buf_size)
{
    if ( (inst == 0) || (buffer == 0) )
    {
        return -1;
    }

    if (buf_size == 0)
    {
        /* invalid buffer size */
        return -1;
    }

    inst->strbuf = buffer;
    inst->str_max = (size_t)buf_size;
    inst->str_index = 0u;
    inst->acquired_pos = 0u;

    return 0;
}

/** \brief Reset FIFO string buffer
 *  \param inst Pointer to FIFO string instance
 *  \return  0 on success, -1 on error
 */
int FifoStr_reset(fstr_inst_t *inst)
{
    if ( (inst == 0) || (inst->strbuf == 0) )
    {
        return -1;
    }

    inst->str_index = 0u;
    inst->acquired_pos = 0u;

    return 0;
}

/** \brief Emplace data into FIFO string buffer
 *  \param inst Pointer to FIFO string instance
 *  \param data Pointer to data to emplace
 *  \param length Length of data to emplace
 *  \return  0 on success, -1 on error, -2 if max quantity exceeded
 */
int FifoStr_emplace(fstr_inst_t *inst, uint8_t *data, size_t length)
{
    if ( (inst == 0) || (inst->strbuf == 0) )
    {
        return -1;
    }

    if (data == 0)
    {
        return -1;
    }

    /* validate length */
    /* length is size_t now (non-negative by type) */

    /* check inst indices sanity */
    if (inst->str_index > inst->str_max)
    {
        return -1;
    }

    /* convert length safely to size_t */
    size_t ulen = length;

    /* check max quantity exceeding safely (avoid integer overflow) */
    if (ulen > inst->str_max - inst->str_index)
    {
        // [max quantity]
        return -2;
    }

    /* emplace */
    /* use memmove to handle potential overlapping source/destination safely */
    memmove(&inst->strbuf[inst->str_index], data, ulen);
    inst->str_index += ulen;

    return 0;
}

/** \brief Acquire all new data from FIFO string buffer
 *  \param inst Pointer to FIFO string instance
 *  \param data Pointer to pointer to acquired data
 *  \param length Pointer to length of acquired data
 *  \return  0 on success, -1 on error, -2 if no new data present
 */
int FifoStr_acquireAll(fstr_inst_t *inst, uint8_t **data, size_t* length)
{
    if ( (inst == 0) || (inst->strbuf == 0) || (length == 0) || (data == 0))
    {
        return -1;
    }

    /* sanity checks */
    if (inst->str_index > inst->str_max)
    {
        return -1;
    }
    if (inst->acquired_pos > inst->str_index)
    {
        return -1;
    }

    // check no new data present
    if (inst->str_index - inst->acquired_pos == 0u)
    {
        return -2;
    }
 
    // calculate acquire
    *data = &inst->strbuf[inst->acquired_pos];
    size_t avail = inst->str_index - inst->acquired_pos;
    *length = avail;

    /* update acquired position (leave caller to call removeAcquired) */
    inst->acquired_pos = inst->str_index;

    return 0;
}

/** \brief Remove acquired data from FIFO string buffer
 *  \param inst Pointer to FIFO string instance
 *  \return  0 on success, -1 on error
 */
int FifoStr_removeAcquired(fstr_inst_t *inst)
{
    if ( (inst == 0) || (inst->strbuf == 0) )
    {
        return -1;
    }

    /* sanity checks */
    if (inst->str_index > inst->str_max)
    {
        return -1;
    }
    if (inst->acquired_pos > inst->str_index)
    {
        /* nothing to remove or invalid state */
        return -1;
    }

    // check already done
    if (inst->acquired_pos == 0u)
    {
        return 0;
    }

    // check no new data present
    if (inst->str_index - inst->acquired_pos == 0u)
    {
        // acquired all data
        inst->str_index = 0u;
        inst->acquired_pos = 0u;
    }
    else
    {
        // need to move remaining data to start
        size_t remaining = inst->str_index - inst->acquired_pos;
        if (remaining > 0u)
        {
            /* use memmove to safely handle overlapping regions */
            memmove(inst->strbuf, &inst->strbuf[inst->acquired_pos], remaining);
            inst->str_index = remaining;
            inst->acquired_pos = 0u;
        }
        else
        {
            /* nothing to do */
            inst->str_index = 0u;
            inst->acquired_pos = 0u;
        }
    }

    return 0;
}

/** \brief Check if FIFO string buffer is full
 *  \param inst Pointer to FIFO string instance
 *  \param space_needed Number of bytes needed to check for availability
 *  \return  1 if full, 0 if not full, -1 on error
 */
int FifoStr_isFull(fstr_inst_t* inst, size_t space_needed)
{
    if ( (inst == 0) || (inst->strbuf == 0) )
    {
        return -1;
    }

    if (space_needed < 0)
    {
        return -1;
    }

    /* sanity checks */
    if (inst->str_index > inst->str_max)
    {
        return -1;
    }

    if (space_needed > inst->str_max - inst->str_index)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/** \brief Check if FIFO string buffer is empty
 *  \param inst Pointer to FIFO string instance
 *  \return  1 if empty, 0 if not empty, -1 on error
 */
int FifoStr_isEmpty(fstr_inst_t *inst)
{
    if ( (inst == 0) || (inst->strbuf == 0) )
    {
        return -1;
    }

    /* sanity checks */
    if (inst->str_index > inst->str_max)
    {
        return -1;
    }
    if (inst->acquired_pos > inst->str_index)
    {
        return -1;
    }

    if (inst->str_index - inst->acquired_pos == 0u)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}