/* Header for CLI USART instance (usart1) */
#ifndef __CLI_USART_INST_H
#define __CLI_USART_INST_H

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "service/cli_usart.h"


////////////////////////////////////////////////////////////
/// \section prototypes
////////////////////////////////////////////////////////////
/* Initialize the usart1 CLI instance and hook to hardware callbacks */
void CliUsart1_Init(void);
void CliUsart1_Process(void);

/* Get pointer to the usart1 CLI instance */
cli_usart_t* CliUsart1_Get(void);
void CliUsart1_printf(const char *__restrict format_str, ...);


#endif /* __CLI_USART_INST_H */
