/*
 * cli_cmd.h
 *
 *  Created on: Nov 19, 2025
 *      Author: ming7
 */

#ifndef SRC_CLI_CLI_CMD_H_
#define SRC_CLI_CLI_CMD_H_

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "service/cli_usart.h"


////////////////////////////////////////////////////////////
/// \section functions
////////////////////////////////////////////////////////////
void CliCmdTest_Init(cli_usart_t* cliInst);

/* Get pointer to the usart1 CLI instance */
cli_usart_cmd_t* CliCmdTest_Get();
int CliCmdTest_GetCount();


#endif /* SRC_CLI_CLI_CMD_H_ */
