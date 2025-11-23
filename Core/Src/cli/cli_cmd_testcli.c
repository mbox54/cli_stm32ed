/**
 * cli_cmd.c
 *
 * 	  \brief: CLI command list for test application
 * 	  \note: this file is part of CLI USART module
 *    \date: Nov 19, 2025
 *    \author: ming7
 */

////////////////////////////////////////////////////////////
/// \section include
////////////////////////////////////////////////////////////
#include "cli_cmd_testcli.h"
#include "cli_usart_inst.h"

////////////////////////////////////////////////////////////
/// \section define
////////////////////////////////////////////////////////////

/// \note shortcut for printf function
static void (*cli_printf)(const char *__restrict format_str, ...) = CliUsart1_printf;


// ---------------------------------------------------------
// command list functions
// ---------------------------------------------------------
static void cli_funHelp();


////////////////////////////////////////////////////////////
/// \section properties
////////////////////////////////////////////////////////////
// main cli cmd storage vector
static cli_usart_cmd_t const m_cmd_list[] =
{
	{
		.name = "help",
		.funct = cli_funHelp
	},

};


// ---------------------------------------------------------
// command list api
// ---------------------------------------------------------
cli_usart_cmd_t *CliCmdTest_Get()
{
	return m_cmd_list;
}

int CliCmdTest_GetCount()
{
	return (int)(sizeof(m_cmd_list) / sizeof(cli_usart_cmd_t));
}


// ---------------------------------------------------------
// command list implementation
// ---------------------------------------------------------
#define LINE_WIDTH 			60
static void printLine()
{
	for (int i = 0; i < LINE_WIDTH; i++)
		cli_printf("-");

	cli_printf("\n\r");
}

// ---------------------------------------------------------
// command list implementation
// ---------------------------------------------------------
void cli_funHelp()
{
	// print header
	printLine();
	cli_printf("*** List of commands: ***\n\r");
	printLine();

	cli_printf(" # NN\t| %-26s | # Brief\n\r", "# Name");
	cli_printf("\n\r");

	// print every command brief
	for (int index = 0; index < CliCmdTest_GetCount(); index++)
	{
		cli_printf(" %2d\t| %-26s | %s\n\r", index + 1, m_cmd_list[index].name, "no info");
	}

	// print footer
	printLine();
}

/**
 * @return 0: has no params; 1: has param index as string
 */
char* checkParamStr(const char* str_in)
{
	char* str_start = strchr(str_in, ' ');
	if (str_start == 0)
	{
		return 0;
	}

	int str_length = str_start - str_in;
	/// \note check that content at least delimeter + 1 symbol
	if (str_length < 2)
	{
		return 0;
	}

	return str_start + 1;
}

int checkCommand(const char* str_in)
{
	const char* str_param = strchr(str_in, '=');

	if (str_param == 0)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

//
//
//void cli_funNetwork()
//{
//	const char* str_param = checkParamStr(cli_buf_);
//	if (str_param == 0)
//	{
//		SdFiles_networkPrint();
//	}
//	else
//	{
//		// check 1-word command
//		if (checkCommand(str_param))
//		{
//			// proc available commands
//			if (strstr(str_param, "help") == str_param)
//			{
//				printLine();
//				xil_printf("### %s: ###\n\r", cli_buf_);
//				printLine();
//
//				xil_printf("command has internal structure:\n\r");
//				xil_printf("'network [no param]': show all config params.\n\r");
//				xil_printf("'network param=value': setup param with value.\n\r");
//				xil_printf("'network command': execute network specific command:\n\r");
//				xil_printf("---------------\n\r");
//				xil_printf("# command list:\n\r");
//				xil_printf("help: show this help info.\n\r");
//				xil_printf("save: save network config to SD-Card.\n\r");
//				xil_printf("reset: reset factory default network config to SD-Card.\n\r");
//				printLine();
//			}
//			else if (strstr(str_param, "save") == str_param)
//			{
//				xil_printf("Performing save network config to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "save command: ";
//				if (SdFiles_networkWrite() == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else if (strstr(str_param, "reset") == str_param)
//			{
//				xil_printf("Performing reset for network config to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "reset command: ";
//				if (SdFiles_networkReset() == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else
//			{
//				xil_printf("unknown command: '%s'\n\r", str_param);
//			}
//		}
//		else
//		{
//			SdFiles_networkSetupParam(str_param, 1);
//		}
//	}
//}
//
//
///**
// * @brief config category.
// * @detail command has internal structure:
// * config [no param]: call show all params.
// * config param=value: setup value for param
// */
//void cli_funConfig()
//{
//	const char* str_param = checkParamStr(cli_buf_);
//	if (str_param == 0)
//	{
//		for (int i = 0; i < CONFIGURATOR_MAXCOUNT; ++i)
//			SdFiles_configPrint(i);
//	}
//	else
//	{
//		// check 1-word command
//		if (checkCommand(str_param))
//		{
//			// proc available commands
//			if (strstr(str_param, "help") == str_param)
//			{
//				printLine();
//				xil_printf("### %s: ###\n\r", cli_buf_);
//				printLine();
//
//				xil_printf("command has internal structure:\n\r");
//				xil_printf("'config [no param]': show all config params.\n\r");
//				xil_printf("'config idx=number param=value': set config with number:'idx', parameter name:'param', parameter value:'value'.\n\r");
//				xil_printf("'config command': execute config specific command:\n\r");
//				xil_printf("---------------\n\r");
//				xil_printf("# command list:\n\r");
//				xil_printf("help: show this help info.\n\r");
//				xil_printf("save: save config to SD-Card.\n\r");
//				xil_printf("reset: reset factory default config to SD-Card.\n\r");
//				printLine();
//			}
//			else if (strstr(str_param, "save") == str_param)
//			{
//				xil_printf("Performing save config to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "save command: ";
//				if (SdFiles_configWrite(0) == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else if (strstr(str_param, "reset") == str_param)
//			{
//				xil_printf("Performing reset config to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "reset command: ";
//				if (SdFiles_configReset() == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else
//			{
//				xil_printf("unknown command: '%s'\n\r", str_param);
//			}
//		}
//		else
//		{
//			// check 2 parameters (mandatory!)
//			const char* str_param2 = checkParamStr(str_param);
//			if (str_param2 == 0)
//			{
//				xil_printf("input param need 2 values: config idx, parameter=value.\n\r");
//				return;
//			}
//
//			// get idx
//			char str_idx[8] = {0};
//			strncpy(str_idx, str_param, str_param2 - str_param - 1);
//
//			// check valid digit input
//			if (!SdFiles_checkInt(str_idx))
//			{
//				xil_printf("input param index is not integer value: '%s'\n\r", str_idx);
//				xil_printf("\n\r");
//				return;
//			}
//
//			int idx = atoi(str_idx);
//			int paramIndex = SdFiles_configFindParam(str_param2);
//			SdFiles_configSetupParam(idx, paramIndex, str_param);
//		}
//	}
//}
//
//void cli_funCommon()
//{
//	const char* str_param = checkParamStr(cli_buf_);
//	if (str_param == 0)
//	{
//		SdFiles_commonPrint();
//	}
//	else
//	{
//		// check 1-word command
//		if (checkCommand(str_param))
//		{
//			// proc available commands
//			if (strstr(str_param, "help") == str_param)
//			{
//				printLine();
//				xil_printf("### %s: ###\n\r", cli_buf_);
//				printLine();
//
//				xil_printf("command has internal structure:\n\r");
//				xil_printf("'network [no param]': show all config params.\n\r");
//				xil_printf("'network param=value': set network parameter:'param' with value='value'.\n\r");
//				xil_printf("note: ip address format is ddd.ddd.ddd.ddd, where 'd' is decimal.\n\r");
//				xil_printf("'network command': execute common params specific command:\n\r");
//				xil_printf("---------------\n\r");
//				xil_printf("# command list:\n\r");
//				xil_printf("help: show this help info.\n\r");
//				xil_printf("save: save network config to SD-Card.\n\r");
//				xil_printf("reset: reset factory default common params to SD-Card.\n\r");
//				printLine();
//			}
//			else if (strstr(str_param, "save") == str_param)
//			{
//				xil_printf("Performing save common params to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "save command: ";
//				if (SdFiles_commonWrite() == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else if (strstr(str_param, "reset") == str_param)
//			{
//				xil_printf("Performing reset for common params to SD-Card.\r\n");
//				printLine();
//
//				const char* str_ret = "reset command: ";
//				if (SdFiles_commonReset() == XST_SUCCESS)
//					xil_printf("%ssuccess!\r\n", str_ret);
//				else
//					xil_printf("%sfailed!\r\n", str_ret);
//			}
//			else
//			{
//				xil_printf("unknown command: '%s'\n\r", str_param);
//			}
//		}
//		else
//		{
//			SdFiles_commonSetupParam(str_param, 1);
//		}
//	}
//}
//
//void cli_funHistory()
//{
//	xil_printf("executed: cli_functShowHistory()\r\n");
//}
//
//void cli_funRun()
//{
//	const char* str_param = checkParamStr(cli_buf_);
//	if (str_param == 0)
//	{
//		// just reset hold flag
//		uidt_flags_struct_t flags = Experi_getFlags();
//		flags.hold = 0;
//		Experi_setFlags(flags);
//
//		xil_printf("Device HOLD has taken off.\n\r");
//	}
//	// check 1-word command
//	else if (checkCommand(str_param))
//	{
//		if (strstr(str_param, "help") == str_param)
//		{
//			printLine();
//			xil_printf("### %s: ###\n\r", cli_buf_);
//			printLine();
//
//			xil_printf("command has internal structure:\n\r");
//			xil_printf("'run [no param]': run according to config mode.\n\r");
//			xil_printf("'run {number}': repeat enable run {number} times.\n\r");
//		}
//		else
//		{
//			// check valid digit input
//			if (!SdFiles_checkInt(str_param))
//			{
//				xil_printf("unknown command: '%s'\n\r", str_param);
//				xil_printf("input param is not integer value!\n\r");
//				return;
//			}
//
//			int value = atoi(str_param);
//			if (value > 0)
//			{
//				Experi_runLimited(value);
//
//				uidt_flags_struct_t flags = Experi_getFlags();
//				flags.hold = 0;
//				Experi_setFlags(flags);
//			}
//			else
//			{
//				xil_printf("prohibit input value: '%d'\n\r", value);
//			}
//		}
//	}
//}
