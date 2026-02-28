/*
 * fifo_string.h
 *
 *  Created on: Nov 19, 2025
 *      Author: ming7
 */

#ifndef SRC_SERVICE_FIFO_STRING_H_
#define SRC_SERVICE_FIFO_STRING_H_

////////////////////////////////////////////////////////////
// Includes
////////////////////////////////////////////////////////////

// lib functions
#include "stdint.h"
#include "string.h"
#include <stddef.h>


////////////////////////////////////////////////////////////
// Defines
////////////////////////////////////////////////////////////
typedef struct
{
    uint8_t *strbuf;
    size_t str_max;
    size_t str_index;
    size_t acquired_pos;
} fstr_inst_t;


////////////////////////////////////////////////////////////
// Function prototypes
////////////////////////////////////////////////////////////
/* api */
int FifoStr_init(fstr_inst_t *inst, uint8_t* buffer, size_t buf_size);
int FifoStr_reset(fstr_inst_t *inst);

int FifoStr_emplace(fstr_inst_t *inst, uint8_t *data, size_t length);
int FifoStr_acquireAll(fstr_inst_t *inst, uint8_t **data, size_t* length);
int FifoStr_removeAcquired(fstr_inst_t *inst);

int FifoStr_isFull(fstr_inst_t* inst, size_t space_needed);
int FifoStr_isEmpty(fstr_inst_t *inst);


#endif /* SRC_SERVICE_FIFO_STRING_H_ */