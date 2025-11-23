/*
 * Instance module for CLI USART (usart1)
 */

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "cli_usart_inst.h"

#include "usart.h"
#include "service/fifo_string.h"


////////////////////////////////////////////////////////////
/// \section define
////////////////////////////////////////////////////////////
#define USART1_BUFFER_SIZE 		256


////////////////////////////////////////////////////////////
/// \section member properties
////////////////////////////////////////////////////////////
static cli_usart_t usart1_cli = {0};
static char usart1_buffer[USART1_BUFFER_SIZE];

static fstr_inst_t usart1_fstr;
static char usart1_fstr_buf[USART1_BUFFER_SIZE];

/* --------------------------------------------------------- */
// define user instance for Usart1
/* --------------------------------------------------------- */
static void MyCliUsart1_SendComplete(void)
{
    FifoStr_removeAcquired(usart1_cli.data.txFifo);
}

static void MyCliUsart1_ProceedSymbol(char symbol)
{
    CliUsart_ProceedSymbol(&usart1_cli, symbol);
}

/* --------------------------------------------------------- */
// api for Usart1 instance
/* --------------------------------------------------------- */
void CliUsart1_Init(void)
{
    /* initialize generic CLI instance */
    CliUsart_init(&usart1_cli);

    /* init tx fifo */
    FifoStr_init(&usart1_fstr, usart1_fstr_buf, USART1_BUFFER_SIZE);
    usart1_cli.data.txFifo = &usart1_fstr;

    /* bind buffers */
    usart1_cli.data.rxBuffer = usart1_buffer;
    usart1_cli.data.rxBufferSize = USART1_BUFFER_SIZE;
    usart1_cli.data.txBuffer = usart1_buffer;
    usart1_cli.data.txBufferSize = USART1_BUFFER_SIZE;

    /* register peripheral callbacks and functions */
    usart1_cli.periph.ReceiveStart = Usart1_RxStart;
    usart1_cli.periph.ProceedSymbol = MyCliUsart1_ProceedSymbol;
    usart1_cli.periph.Send = Usart1_Send;
    usart1_cli.periph.SendComplete = MyCliUsart1_SendComplete;

    /* register with HAL/driver */
    SetUsart1ReceiveCallbackFunction(MyCliUsart1_ProceedSymbol);
    SetUsart1TxCompleteCallbackFunction(MyCliUsart1_SendComplete);

	/* register command list */
	usart1_cli.cmds = CliCmdTest_Get();
	usart1_cli.cmd_count = CliCmdTest_GetCount();

    /* start receiving */
    usart1_cli.periph.ReceiveStart();
}

void CliUsart1_Process(void)
{
	CliUsart_process(&usart1_cli);
}

cli_usart_t* CliUsart1_Get(void)
{
    return &usart1_cli;
}


void CliUsart1_printf(const char *__restrict format_str, ...)
{
	if (!format_str)
	{
		return;
	}

	// forward to generic printf
	CliUsart_printf(&usart1_cli, format_str);
}
