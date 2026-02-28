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
#define USART1_BUFFER_SIZE 		(256 * 5)


////////////////////////////////////////////////////////////
/// \section member properties
////////////////////////////////////////////////////////////
/* main CLI USART1 instance */
static cli_usart_t usart1_cli = {0};

/* buffers for CLI USART1 instance */
/* in application, used separated buffers for complex async structure. */
static char usart1_tx_buf[USART1_BUFFER_SIZE];
static char usart1_rx_buf[USART1_BUFFER_SIZE];

/* FIFO instance for USART1 TX */
static fstr_inst_t usart1_fstr;
static char usart1_fstr_buf[USART1_BUFFER_SIZE];

/* --------------------------------------------------------- */
// define user instance for Usart1
/* --------------------------------------------------------- */
static void MyCliUsart1_SendComplete(void)
{
    FifoStr_removeAcquired(usart1_cli.data.txFifo);
    usart1_cli.data.sendCompleteFlag = 1;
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
    FifoStr_init(&usart1_fstr, (uint8_t* )usart1_fstr_buf, (size_t)USART1_BUFFER_SIZE);
    usart1_cli.data.txFifo = &usart1_fstr;

    /* bind buffers */
    usart1_cli.data.rxBuffer = usart1_rx_buf;
    usart1_cli.data.rxBufferSize = USART1_BUFFER_SIZE;
    usart1_cli.data.txBuffer = usart1_tx_buf;
    usart1_cli.data.txBufferSize = USART1_BUFFER_SIZE;

    /* register peripheral callbacks and functions */
    usart1_cli.periph.ReceiveStart = Usart1_RxStart;
    usart1_cli.periph.ProceedSymbol = MyCliUsart1_ProceedSymbol;
    usart1_cli.periph.Send = Usart1_Send;
    usart1_cli.periph.SendComplete = MyCliUsart1_SendComplete;

	/* register command list */
	usart1_cli.cmds = CliCmdTest_Get();
	usart1_cli.cmd_count = CliCmdTest_GetCount();

    /* register with HAL/driver */
    SetUsart1ReceiveCallbackFunction(usart1_cli.periph.ProceedSymbol);
    SetUsart1TxCompleteCallbackFunction(usart1_cli.periph.SendComplete);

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

	// forward to generic printf using va_list to preserve arguments
	va_list args;
	va_start(args, format_str);
	CliUsart_vprintf(&usart1_cli, format_str, args);
	va_end(args);
}