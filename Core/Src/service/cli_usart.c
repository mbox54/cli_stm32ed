/**
  ******************************************************************************
  * @file           : cli_usart.c
  * @brief          : UART CLI (Command Line Interface) implementation with history
  *                   and ANSI escape sequence support.
  *
  * @description    :
  *   Interactive command-line interface via UART with:
  *   - Circular command history buffer (CLI_HISTORY_LINES entries, default 8)
  *   - ANSI escape sequence parser (Up/Down arrows for history navigation)
  *   - Extended line editing (backspace, delete word, kill line)
  *   - Control characters: Ctrl-C (cancel), Ctrl-U (clear), Ctrl-W (del word)
  *   - ISR-safe state machine for escape sequences
  *   - Simple deferred printf() output via Serv_printf()
  *
  * @functions      :
  *   CliUsart_init()         - Initialize CLI instance and UART callbacks
  *   CliUsart_ProceedSymbol()- Process received byte (ISR-safe)
  *   Serv_printf()           - Formatted output to UART
  *   Console_Process()       - Main loop processing (legacy stub)
  *
  * @notes          :
  *   - CliUsart_ProceedSymbol() is called from UART RX ISR
  *   - Escape state machine prevents blocking in interrupt context
  *   - History is stored in cli_usart_t.data.history[] circular buffer
  *   - Call CliUsart_ProceedSymbol() with each received byte
  *   - Check cliInst->data.cmdFlag to detect command completion ('\n' received)
  *
  * @author         : STM32 CubeMX generated / Enhanced
  * @version        : v.3
  * @date           : 17.11.2025
  *
  ******************************************************************************
  */
  
  
////////////////////////////////////////////////////////////
/* Includes */
////////////////////////////////////////////////////////////
#include "cli_usart.h"
#include "usart.h"
#include "fifo_string.h"

#include <stdarg.h>
#include <ctype.h>

/* escape parser states */
#define ESC_STATE_NORMAL	0
#define ESC_STATE_ESC		1
#define ESC_STATE_BRACK		2

////////////////////////////////////////////////////////////
/// \section properties
////////////////////////////////////////////////////////////
/* console I/O Buffers. Need to be inited with actual memory. */

////////////////////////////////////////////////////////////
/// \section functions
////////////////////////////////////////////////////////////
/* Service functions */
static inline void Serv_echoChar(cli_usart_t* cliInst, char ch);

/* Symbol processing helper functions */
static void CliUsart_HandleEscapeSeq(cli_usart_t* cliInst, char symbol);
static void CliUsart_HandleCommandComplete(cli_usart_t* cliInst);
static void CliUsart_HandleBackspace(cli_usart_t* cliInst);
static void CliUsart_HandleControlChar(cli_usart_t* cliInst, char symbol);
static void CliUsart_HandleTabCompletion(cli_usart_t* cliInst);
static void CliUsart_HandleRegularChar(cli_usart_t* cliInst, char symbol);
/* Processing helpers for main loop (deferred operations) */
static void CliUsart_ProcessCommandFlag(cli_usart_t* cliInst);
static void CliUsart_ProcessDeleteRange(cli_usart_t* cliInst);
static void CliUsart_ProcessKillPending(cli_usart_t* cliInst);
static void CliUsart_ProcessDeletePending(cli_usart_t* cliInst);
static void CliUsart_ProcessInsertPending(cli_usart_t* cliInst);
static void CliUsart_ProcessCompletionPending(cli_usart_t* cliInst);
static void CliUsart_HandleRedrawAndCursor(cli_usart_t* cliInst);
static void CliUsart_ProcessPendingSend(cli_usart_t* cliInst);

/* --------------------------------------------------------- */
// support service functions
/* --------------------------------------------------------- */
void CliUsart_printf(cli_usart_t* cliInst, const char *__restrict format_str, ...)
{
	if (!cliInst || !format_str)
	{
		return;
	}

	/** @note
	 * Cli-txBuffer buffer used for formatted output.
	 * Ensure it is large enough for expected messages.
	 */
	memset(cliInst->data.txBuffer, 0x00, cliInst->data.txBufferSize);
	va_list args;
	va_start(args, format_str);
	vsnprintf(&cliInst->data.txBuffer[strlen(cliInst->data.txBuffer)],
			cliInst->data.txBufferSize - strlen(cliInst->data.txBuffer),
			format_str, args);
	va_end(args);

	/** @note
	 * Output via Serv_send() to enqueue data for transmission.	
	 * Direct call to cliInst->periph.Send() avoided to prevent 
	 * blocking in ISR context.
	 * So we enqueue data for sending instead of direct send.	 
	 */	
	Serv_send(cliInst, cliInst->data.txBuffer, (int)strlen(cliInst->data.txBuffer));
}

void Serv_send(cli_usart_t* cliInst, const char *__restrict data, int length)
{
	if (!cliInst || !data || length <= 0)
	{
		return;
	}

	if (FifoStr_emplace(cliInst->data.txFifo, (uint8_t*)data, length) != 0)
	{
		/* failed to enqueue data */
		return;
	}
}

/* ISR-safe echo: enqueue single character to tx FIFO */
static inline void Serv_echoChar(cli_usart_t* cliInst, char ch)
{
	if (!cliInst)
		return;

	char buf[1] = {ch};
	if (FifoStr_emplace(cliInst->data.txFifo, (uint8_t*)buf, 1) != 0)
	{
		/* FIFO full - drop echo (or handle error) */
	}
}

/* Non-blocking file output: enqueue file contents to TX FIFO in chunks */
void CliUsart_printFile(cli_usart_t* cliInst, const char* text)
{
	if (!cliInst || !text)
		return;

	int helpFileSize = strnlen(text, CLI_MAX_PRINT_SIZE);
	if (helpFileSize == 0)
		return;

	/* Enqueue data to TX FIFO in chunks (non-blocking, no HAL_Delay) */
	int strIndex = 0;
	while (strIndex < helpFileSize)
	{
		int chunk_len = helpFileSize - strIndex;
		if (chunk_len > cliInst->data.txBufferSize)
			chunk_len = cliInst->data.txBufferSize;

		/* Enqueue chunk to FIFO (will be sent by main loop via periph.Send) */
		if (FifoStr_emplace(cliInst->data.txFifo, (uint8_t*)(text + strIndex), chunk_len) != 0)
		{
			/* FIFO full - return and let caller retry or handle backpressure */
			break;
		}

		strIndex += chunk_len;
	}
}

/* --------------------------------------------------------- */
// service template for instance
/* --------------------------------------------------------- */
void CliUsart_sendCompleteService(cli_usart_t* cliInst)
{
	FifoStr_removeAcquired(cliInst->data.txFifo);
}

/* --------------------------------------------------------- */
// Symbol processing helper functions (static)
/* --------------------------------------------------------- */

/**
 * @brief   Handle ANSI escape sequences (CSI - Control Sequence Introducer).
 * @param   cliInst    Pointer to CLI instance
 * @param   symbol     Final byte of CSI sequence ('A', 'B', 'C', 'D')
 * @details
 *   Processes completed ANSI escape sequences:
 *   - 'A': Up arrow    - navigate to previous history entry
 *   - 'B': Down arrow  - navigate to next history entry
 *   - 'C': Right arrow - move cursor right
 *   - 'D': Left arrow  - move cursor left
 *   Defers visual updates via redraw_flag for main loop.
 *   All character echoing is ISR-safe via Serv_echoChar().
 * @note    Called from CliUsart_ProceedSymbol() after ESC-[ sequence
 */
static void CliUsart_HandleEscapeSeq(cli_usart_t* cliInst, char symbol)
{
	switch (symbol) {
	case 'A': /* Up - navigate to previous history entry */
		if (cliInst->history.history_count > 0)
		{
			/* move up (backwards) in circular history */
			if (cliInst->history.history_index == 0)
				cliInst->history.history_index = cliInst->history.history_count - 1;
			else
				cliInst->history.history_index--;
			/* copy history entry to rxBuffer */
			int len = cliInst->history.history_lengths[cliInst->history.history_index];
			int offset = cliInst->history.history_offsets[cliInst->history.history_index];
			if (len > 0 && len < cliInst->data.rxBufferSize)
			{
				memcpy(cliInst->data.rxBuffer, &cliInst->history.history_buffer[offset], len);
				cliInst->data.rxIndex = len;
				cliInst->data.rxBuffer[len] = 0;
				/* place cursor at end of restored line */
				cliInst->edit.rxCursor = cliInst->data.rxIndex;
				/* mark for deferred redraw in main loop */
				cliInst->edit.redraw_flag = 1;
			}
		}
		break;

	case 'B': /* Down - navigate to next history entry */
		if (cliInst->history.history_count > 0)
		{
			/* move down (forwards) in circular history */
			cliInst->history.history_index = (cliInst->history.history_index + 1) % cliInst->history.history_count;
			/* copy history entry to rxBuffer */
			int len = cliInst->history.history_lengths[cliInst->history.history_index];
			int offset = cliInst->history.history_offsets[cliInst->history.history_index];
			if (len > 0 && len < cliInst->data.rxBufferSize)
			{
				memcpy(cliInst->data.rxBuffer, &cliInst->history.history_buffer[offset], len);
				cliInst->data.rxIndex = len;
				cliInst->data.rxBuffer[len] = 0;
				/* place cursor at end of restored line */
				cliInst->edit.rxCursor = cliInst->data.rxIndex;
				cliInst->edit.redraw_flag = 1;
			}
		}
		break;

	case 'C': /* Right */
		/* move cursor right if possible */
		if (cliInst->edit.rxCursor < cliInst->data.rxIndex)
		{
			cliInst->edit.rxCursor++;
			/* send CSI C to move cursor right (ISR-safe, bytewise) */
			Serv_echoChar(cliInst, '\x1B'); Serv_echoChar(cliInst, '['); Serv_echoChar(cliInst, 'C');
		}
		break;
	case 'D': /* Left */
		if (cliInst->edit.rxCursor > 0)
		{
			cliInst->edit.rxCursor--;
			/* send CSI D to move cursor left */
			Serv_echoChar(cliInst, '\x1B'); Serv_echoChar(cliInst, '['); Serv_echoChar(cliInst, 'D');
		}
		break;
	default:
		break;
	}
}

/**
 * @brief   Handle command completion (Enter key received).
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Processes end-of-line ('\n'):
 *   - Sets cmdFlag to signal command ready for processing
 *   - Saves non-empty line to circular history buffer
 *   - Manages history indices and wrap-around on full buffer
 *   - Preserves history for Up/Down arrow navigation
 * @note    Called from CliUsart_ProceedSymbol() on '\n' reception
 */
static void CliUsart_HandleCommandComplete(cli_usart_t* cliInst)
{
	if (!cliInst->data.cmdFlag)
	{
		/* set ready flag */
		cliInst->data.cmdFlag = 1;

		/* prepare line (set end symbol) */
		cliInst->data.rxBuffer[cliInst->data.rxIndex] = 0;

		/* save to history */
		if (cliInst->data.rxIndex > 0)
		{
			int cmd_len = cliInst->data.rxIndex;
			/* circular slot (0..CLI_HISTORY_LINES-1) */
			int slot = cliInst->history.history_count % CLI_HISTORY_LINES;
			int old_len = cliInst->history.history_lengths[slot];

			/* check if new command fits: either empty slot or evict old entry */
			int space_needed = cmd_len;
			int new_offset = cliInst->history.history_buffer_pos;

			/* if buffer would overflow with new entry, evict oldest */
			if (new_offset + space_needed > (int)sizeof(cliInst->history.history_buffer))
			{
				/* wrap to beginning or evict: restart from 0 */
				new_offset = 0;
			}

			/* copy command to history_buffer */
			memcpy(&cliInst->history.history_buffer[new_offset], cliInst->data.rxBuffer, cmd_len);
			/* record offset and length for this slot */
			cliInst->history.history_offsets[slot] = new_offset;
			cliInst->history.history_lengths[slot] = cmd_len;
			/* advance circular write position */
			cliInst->history.history_buffer_pos = new_offset + cmd_len;

			/* update counters */
			if (cliInst->history.history_count < CLI_HISTORY_LINES)
			{
				cliInst->history.history_count++;
				cliInst->history.history_oldest_idx = 0; /* not full yet */
			}
			else
			{
				/* buffer full: next time, oldest will be pushed out */
				cliInst->history.history_oldest_idx = (slot + 1) % CLI_HISTORY_LINES;
			}
			/* reset navigation index */
			cliInst->history.history_index = cliInst->history.history_count % CLI_HISTORY_LINES;
		}
	}
}

/**
 * @brief   Handle backspace/delete key.
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Processes backspace (0x08, 0x7F):
 *   - If cursor at end of buffer: simple pop + echo feedback (ISR-safe)
 *   - If cursor in middle: defer deletion and redraw to main loop
 *   Uses simple ISR-safe echo for end-of-buffer case via Serv_echoChar().
 * @note    Called from CliUsart_ProceedSymbol() on backspace reception
 */
static void CliUsart_HandleBackspace(cli_usart_t* cliInst)
{
	/* check string existing */
	if (cliInst->data.rxIndex > 0 && cliInst->edit.rxCursor > 0)
	{
		/* if cursor at end, simple pop */
		if (cliInst->edit.rxCursor == cliInst->data.rxIndex)
		{
			--cliInst->data.rxIndex;
			cliInst->edit.rxCursor = cliInst->data.rxIndex;
			/* erase last symbol in console (via ISR-safe echo) */
			Serv_echoChar(cliInst, '\b');
			Serv_echoChar(cliInst, ' ');
			Serv_echoChar(cliInst, '\b');
		}
		else
		{
			/* deletion in middle: defer to main loop */
			cliInst->edit.rxCursor--; /* new cursor position after backspace */
			cliInst->edit.delete_pending = 1;
			cliInst->edit.redraw_flag = 1;
		}
	}
}

/**
 * @brief   Handle control characters (Ctrl-C, Ctrl-U, Ctrl-W).
 * @param   cliInst    Pointer to CLI instance
 * @param   symbol     Control character code (0x03, 0x15, 0x17)
 * @details
 *   - Ctrl-C (0x03): Cancel input, clear buffer, reset state, echo "^C\r\n"
 *   - Ctrl-U (0x15): Kill line from start to cursor (defer to main loop)
 *   - Ctrl-W (0x17): Delete previous word at cursor (defer to main loop)
 *   All output via ISR-safe Serv_echoChar() or redraw_flag deferral.
 * @note    Called from CliUsart_ProceedSymbol() on control char reception
 */
static void CliUsart_HandleControlChar(cli_usart_t* cliInst, char symbol)
{
	switch (symbol)
	{
	case 0x03: /* Ctrl-C */
		/* cancel input */
		cliInst->data.rxIndex = 0;
		cliInst->data.rxBuffer[0] = 0;
		cliInst->data.cmdFlag = 0;
		/* reset cursor/edit state */
		cliInst->edit.rxCursor = 0;
		Serv_echoChar(cliInst, '^');
		Serv_echoChar(cliInst, 'C');
		Serv_echoChar(cliInst, '\r');
		Serv_echoChar(cliInst, '\n');
		break;

	case 0x15: /* Ctrl-U: kill line */
		/* Kill from line start to cursor: defer actual memmove to main loop */
		if (cliInst->edit.rxCursor > 0)
		{
			cliInst->edit.kill_count = cliInst->edit.rxCursor;
			cliInst->edit.kill_pending = 1;
			/* move virtual cursor to start */
			cliInst->edit.rxCursor = 0;
			cliInst->edit.redraw_flag = 1;
		}
		break;

	case 0x17: /* Ctrl-W: delete previous word (relative to rxCursor) - defer */
		if (cliInst->edit.rxCursor > 0)
		{
			int i = cliInst->edit.rxCursor;
			/* skip trailing spaces left of cursor */
			while (i > 0 && isspace((unsigned char)cliInst->data.rxBuffer[i-1])) --i;
			/* skip the word left of cursor */
			while (i > 0 && !isspace((unsigned char)cliInst->data.rxBuffer[i-1])) --i;
			int len = cliInst->edit.rxCursor - i;
			if (len > 0)
			{
				cliInst->edit.delete_range_start = i;
				cliInst->edit.delete_range_length = len;
				cliInst->edit.delete_range_pending = 1;
				/* move virtual cursor to new position */
				cliInst->edit.rxCursor = i;
				cliInst->edit.redraw_flag = 1;
			}
		}
		break;

	default:
		break;
	}
}

/**
 * @brief   Handle Tab key for command completion with cycling.
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Implements auto-completion with cycling through matches:
 *   1. First Tab: Extract token, find all matching command names
 *   2. Subsequent Tabs: Cycle through matches with wrap-around
 *   3. Defers actual text substitution to main loop via completion_pending
 *   Supports multi-token lines (tab completes word at cursor position).
 * @note    Called from CliUsart_ProceedSymbol() on Tab reception
 *          Text substitution happens in CliUsart_process() main loop
 */
static void CliUsart_HandleTabCompletion(cli_usart_t* cliInst)
{
	int cursor = cliInst->edit.rxCursor;
	int i = cursor;
	/* find token start (scan left until space or line start) */
	while (i > 0 && !isspace((unsigned char)cliInst->data.rxBuffer[i-1])) --i;
	
	/* check if we're cycling (token matches current cycle token) */
	int token_len = cursor - i;
	int is_cycle = (cliInst->edit.completion_cycle && 
					cliInst->edit.completion_token_start == i && 
					cliInst->edit.completion_token_len == token_len);
	
	if (token_len > 0 || is_cycle)
	{
		if (!is_cycle)
		{
			/* first Tab on this token: reset cycle state */
			cliInst->edit.completion_token_start = i;
			cliInst->edit.completion_token_len = token_len;
			cliInst->edit.completion_original_len = token_len;
			cliInst->edit.completion_match_idx = -1;
			cliInst->edit.completion_match_count = 0;
			cliInst->edit.completion_cycle = 1;
		}
		else
		{
			/* repeated Tab: cycle to next match */
			cliInst->edit.completion_match_idx++;
		}
		
		cliInst->edit.completion_pending = 1;
		cliInst->edit.redraw_flag = 1;
	}
}

/**
 * @brief   Handle regular (printable) character input.
 * @param   cliInst    Pointer to CLI instance
 * @param   symbol     Character to append/insert
 * @details
 *   Processes printable text characters (not control/escape):
 *   - Validates character is printable (0x20-0x7E range)
 *   - If cursor at end: Append to buffer + ISR-safe echo immediately
 *   - If cursor in middle: Defer insertion to main loop for safety
 *   - Silently ignores buffer overflow or non-printable characters
 * @note    Called from CliUsart_ProceedSymbol() default case
 *          Main loop handles actual memmove for mid-buffer insertion
 *          Valid range: space (0x20) to tilde (0x7E)
 */
static void CliUsart_HandleRegularChar(cli_usart_t* cliInst, char symbol)
{
	/* check buffer overflow */
	if (cliInst->data.rxIndex < cliInst->data.rxBufferSize)
	{
		/* if cursor is at end, append fast */
		if (cliInst->edit.rxCursor == cliInst->data.rxIndex)
		{
			cliInst->data.rxBuffer[cliInst->data.rxIndex++] = symbol;
			/* echo symbol (ISR-safe) */
			Serv_echoChar(cliInst, symbol);
			/* keep cursor at end */
			cliInst->edit.rxCursor = cliInst->data.rxIndex;
		}
		else
		{
			/* insertion in middle: defer to main */
			cliInst->edit.insert_pending = 1;
			cliInst->edit.insert_char = symbol;
			/* advance virtual cursor position */
			cliInst->edit.rxCursor++;
			cliInst->edit.redraw_flag = 1;
		}
	}
	/* else: buffer overflow - silently ignore */
}

/**
 * \code: Perform symbol processing (ISR-safe, called from UART RX ISR).
 * \note: Only enqueues characters, no blocking I/O or vsnprintf here.
 * 
 * @brief   Main dispatcher for received byte processing.
 * @param   cliInst    Pointer to CLI instance
 * @param   symbol     Received byte from UART
 * @details
 *   Entry point for ISR processing:
 *   1. Handles escape sequence state machine (ESC, CSI)
 *   2. Routes to appropriate handler (Enter, Backspace, Ctrl-X, Tab, etc.)
 *   3. Defers all complex operations (buffer edits) to main loop
 *   4. All I/O is ISR-safe (via FIFO enqueue or deferred flags)
 */
void CliUsart_ProceedSymbol(cli_usart_t* cliInst, char symbol)
{
	/* handle escape parser state machine first */
	if (cliInst->edit.esc_state != ESC_STATE_NORMAL)
	{
		if (cliInst->edit.esc_state == ESC_STATE_ESC)
		{
			/* ESC received, waiting for '[' */
			if (symbol == '[')
				cliInst->edit.esc_state = ESC_STATE_BRACK;
			else
				cliInst->edit.esc_state = ESC_STATE_NORMAL;

			cliInst->periph.ReceiveStart();
			return;
		}

		if (cliInst->edit.esc_state == ESC_STATE_BRACK)
		{
			/* final byte for CSI sequences - delegate to handler */
			CliUsart_HandleEscapeSeq(cliInst, symbol);

			cliInst->edit.esc_state = ESC_STATE_NORMAL;
			cliInst->periph.ReceiveStart();
			return;
		}
	}

	/* main symbol dispatcher */
	switch (symbol)
	{
	case '\n':
		/* command complete (end of line) */
		CliUsart_HandleCommandComplete(cliInst);
		break;

	case '\b':
	case 0x7F: /* DEL, treat as backspace */
		CliUsart_HandleBackspace(cliInst);
		break;

	case 0x03: /* Ctrl-C */
	case 0x15: /* Ctrl-U */
	case 0x17: /* Ctrl-W */
		CliUsart_HandleControlChar(cliInst, symbol);
		break;

	case '\t':
		/* Tab - completion with cycling support */
		CliUsart_HandleTabCompletion(cliInst);
		break;

	case 0x1B: /* ESC - start escape sequence */
		cliInst->edit.esc_state = ESC_STATE_ESC;
		break;

	case '\r':
		/* CR - ignore (often paired with LF) */
		break;

	default:
		/* append/insert regular character */
		/* validate printable character (ASCII 0x20-0x7E) */
		if (symbol < 0x20 || symbol > 0x7E)
		{
			/* non-printable - ignore */
		}
		else
		{
			/* regular character */
			CliUsart_HandleRegularChar(cliInst, symbol);
		}		
		break;
	}

	cliInst->periph.ReceiveStart();
}


/* --------------------------------------------------------- */
/* api */
/* --------------------------------------------------------- */
int CliUsart_init(cli_usart_t* cliInst)
{
	if (!cliInst) 
	{
		return -1;
	}
	
	/* initialize only generic CLI data - per-instance binding (buffers, FIFOs,
	   and hardware callbacks) must be done by an instance module */
	cliInst->data.rxIndex = 0;
	cliInst->data.cmdFlag = 0;
	cliInst->data.sendCompleteFlag = 1;
	/* edit/navigation state */
	cliInst->edit.redraw_flag = 0;
	cliInst->edit.rxCursor = 0;
	cliInst->edit.insert_pending = 0;
	cliInst->edit.insert_char = 0;
	cliInst->edit.delete_pending = 0;
	cliInst->edit.delete_range_pending = 0;
	cliInst->edit.delete_range_start = 0;
	cliInst->edit.delete_range_length = 0;
	cliInst->edit.kill_pending = 0;
	cliInst->edit.kill_count = 0;
	cliInst->edit.esc_state = ESC_STATE_NORMAL;
	/* completion/cycling state */
	cliInst->edit.completion_pending = 0;
	cliInst->edit.completion_token_start = 0;
	cliInst->edit.completion_token_len = 0;
	cliInst->edit.completion_match_idx = -1;
	cliInst->edit.completion_match_count = 0;
	cliInst->edit.completion_original_len = 0;
	cliInst->edit.completion_cycle = 0;

	/* history state */
	cliInst->history.history_count = 0;
	cliInst->history.history_index = 0;
	cliInst->history.history_buffer_pos = 0; /* circular write position */
	cliInst->history.history_oldest_idx = 0; /* oldest entry index when full */

	cliInst->data.txFifo = NULL;

	/* clear history storage */
	memset(cliInst->history.history_buffer, 0, sizeof(cliInst->history.history_buffer));
	for (int i = 0; i < CLI_HISTORY_LINES; ++i)
	{
		cliInst->history.history_offsets[i] = 0;
		cliInst->history.history_lengths[i] = 0;
	}

	return 0;
}

void CliUsart_parse(cli_usart_t* cliInst)
{
	if (cliInst->data.rxIndex == 0)
	{
		return;
	}

	/* find command in list */
	for (int i = 0; i < cliInst->cmd_count; ++i)
	{				
		if (strstr(cliInst->data.rxBuffer, cliInst->cmds[i].name) == cliInst->data.rxBuffer)
		{		
			// match found - check command ends here
			if ( (cliInst->data.rxBuffer[strlen(cliInst->cmds[i].name)] == ' ' ) ||
					(cliInst->data.rxBuffer[strlen(cliInst->cmds[i].name)] == '\0' ) ) 
			{
				cliInst->cmds[i].funct();
				return;
			}
		}
	}

	CliUsart_printf(cliInst, "error: unknown command...\r\n");
}

void CliUsart_process(cli_usart_t* cliInst)
{
	#ifdef CONSOLE_MODE_POLLED_RX
		Cli_input();
	#endif

	/* process main-loop deferred steps in clear sequence */
	// Обработать готовую команду (Enter)
	CliUsart_ProcessCommandFlag(cliInst);
	// Удаление диапазона символов (Ctrl-W)
	CliUsart_ProcessDeleteRange(cliInst);
	// Удаление до начала строки (Ctrl-U)
	CliUsart_ProcessKillPending(cliInst);
	// Удаление одного символа (deferred)
	CliUsart_ProcessDeletePending(cliInst);
	// Вставка отложенного символа
	CliUsart_ProcessInsertPending(cliInst);
	// Обработка автодополнения (Tab)
	CliUsart_ProcessCompletionPending(cliInst);
	// Перерисовка строки и позиционирование курсора
	CliUsart_HandleRedrawAndCursor(cliInst);
	// Отправка данных из TX-FIFO
	CliUsart_ProcessPendingSend(cliInst);
}

/* --------------------------------------------------------- */
/* Processing helpers implementations (main loop) */
/* --------------------------------------------------------- */
/**
 * @brief   Process completed command flag (deferred from ISR)
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   If a command completion was flagged in ISR (`data.cmdFlag`), this
 *   function performs the main-loop processing: resets indices, prints
 *   line delimiter, calls the command parser and clears the flag.
 * @note    Runs in main context (may call blocking functions)
 */
static void CliUsart_ProcessCommandFlag(cli_usart_t* cliInst)
{
	if (cliInst->data.cmdFlag)
	{
		/* reset symbol counter */
		cliInst->data.rxIndex = 0;
		cliInst->edit.rxCursor = 0;

		/* delimiter command ready */
		CliUsart_printf(cliInst, "\r\n");

		/* proc command */
		CliUsart_parse(cliInst);

		/* reset FLAG */
		cliInst->data.cmdFlag = 0;
	}
}

/**
 * @brief   Process pending range delete (Ctrl-W)
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Applies a deferred deletion of a range of characters starting at
 *   `edit.delete_range_start` with length `edit.delete_range_length`.
 *   Adjusts `data.rxIndex` and moves the virtual cursor accordingly.
 *   Sets `edit.redraw_flag` to request redraw.
 */
static void CliUsart_ProcessDeleteRange(cli_usart_t* cliInst)
{
	if (cliInst->edit.delete_range_pending)
	{
		cliInst->edit.delete_range_pending = 0;
		int pos = cliInst->edit.delete_range_start;
		int len = cliInst->edit.delete_range_length;
		if (pos < 0) pos = 0;
		if (len > 0 && pos < cliInst->data.rxIndex)
		{
			if (pos + len > cliInst->data.rxIndex) len = cliInst->data.rxIndex - pos;
			memmove(&cliInst->data.rxBuffer[pos], &cliInst->data.rxBuffer[pos + len], cliInst->data.rxIndex - (pos + len));
			cliInst->data.rxIndex -= len;
			cliInst->edit.rxCursor = pos;
		}
		cliInst->edit.redraw_flag = 1;
	}
}

/**
 * @brief   Process kill-to-start pending (Ctrl-U)
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Removes characters from line start up to the cursor position.
 *   Updates buffer indices and requests a redraw.
 */
static void CliUsart_ProcessKillPending(cli_usart_t* cliInst)
{
	if (cliInst->edit.kill_pending)
	{
		cliInst->edit.kill_pending = 0;
		int k = cliInst->edit.kill_count;
		if (k > 0)
		{
			if (k > cliInst->data.rxIndex) k = cliInst->data.rxIndex;
			memmove(&cliInst->data.rxBuffer[0], &cliInst->data.rxBuffer[k], cliInst->data.rxIndex - k);
			cliInst->data.rxIndex -= k;
			cliInst->edit.rxCursor = 0;
		}
		cliInst->edit.redraw_flag = 1;
	}
}

/**
 * @brief   Process single-character delete pending
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Handles deferred deletion of a single character at the virtual
 *   cursor position. Adjusts buffer length and requests redraw.
 */
static void CliUsart_ProcessDeletePending(cli_usart_t* cliInst)
{
	if (cliInst->edit.delete_pending)
	{
		cliInst->edit.delete_pending = 0;
		int pos = cliInst->edit.rxCursor; /* delete at cursor position */
		if (pos < 0) pos = 0;
		if (pos < cliInst->data.rxIndex)
		{
			/* shift tail left */
			memmove(&cliInst->data.rxBuffer[pos], &cliInst->data.rxBuffer[pos+1], cliInst->data.rxIndex - pos - 1);
			cliInst->data.rxIndex--;
		}
		cliInst->edit.redraw_flag = 1;
	}
}

/**
 * @brief   Process insertion pending (deferred from ISR)
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Inserts a previously deferred character at the stored virtual
 *   cursor position (`edit.insert_char`). Ensures buffer bounds
 *   and requests redraw after insertion.
 */
static void CliUsart_ProcessInsertPending(cli_usart_t* cliInst)
{
	if (cliInst->edit.insert_pending)
	{
		/* perform insertion in main context */
		cliInst->edit.insert_pending = 0;
		int pos = cliInst->edit.rxCursor - 1; /* insert position (cursor was advanced in ISR) */
		if (pos < 0) pos = 0;
		if (cliInst->data.rxIndex + 1 < cliInst->data.rxBufferSize)
		{
			/* shift tail right and insert char */
			memmove(&cliInst->data.rxBuffer[pos+1], &cliInst->data.rxBuffer[pos], cliInst->data.rxIndex - pos);
			cliInst->data.rxBuffer[pos] = cliInst->edit.insert_char;
			cliInst->data.rxIndex++;
		}
		/* request redraw so terminal shows updated line */
		cliInst->edit.redraw_flag = 1;
	}
}

/**
 * @brief   Process completion (Tab) pending
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   Performs command-name matching for the token at `completion_token_start`.
 *   On match(s) it inserts the chosen completion text into the rx buffer
 *   and updates cursor/index state. Requests a redraw on change.
 */
static void CliUsart_ProcessCompletionPending(cli_usart_t* cliInst)
{
	if (cliInst->edit.completion_pending)
	{
		cliInst->edit.completion_pending = 0;
		int start = cliInst->edit.completion_token_start;
		int orig_tlen = cliInst->edit.completion_original_len;
		if (orig_tlen > 0 && cliInst->cmds && cliInst->cmd_count > 0)
		{
			/* find all matching commands */
			int match_count = 0;
			const char* matches[CLI_RX_BUFFER_SIZE]; /* array of matching command pointers */
			for (int i = 0; i < cliInst->cmd_count; ++i)
			{
				const char* name = cliInst->cmds[i].name;
				if (name && strncmp(&cliInst->data.rxBuffer[start], name, orig_tlen) == 0)
				{
					if (match_count < (int)(sizeof(matches)/sizeof(matches[0])))
						matches[match_count++] = name;
				}
			}
            
			/* if this is a new search (idx == -1), store count; otherwise use stored count */
			if (cliInst->edit.completion_match_idx == -1)
			{
				cliInst->edit.completion_match_count = match_count;
				cliInst->edit.completion_match_idx = 0;
			}
            
			if (cliInst->edit.completion_match_count > 0)
			{
				/* cycle through matches with wrap-around */
				int idx = cliInst->edit.completion_match_idx % cliInst->edit.completion_match_count;
				const char* selected = matches[idx];
                
				if (selected)
				{
					int full_len = (int)strlen(selected);
					int extra = full_len - orig_tlen;
					if (extra >= 0 && cliInst->data.rxIndex + extra < cliInst->data.rxBufferSize)
					{
						int pos = start + orig_tlen;
						/* remove old completion suffix (if any) */
						int old_suffix = cliInst->data.rxIndex - pos;
						/* insert new completion suffix */
						if (extra > 0)
							memmove(&cliInst->data.rxBuffer[pos+extra], &cliInst->data.rxBuffer[pos], old_suffix);
						memcpy(&cliInst->data.rxBuffer[pos], selected + orig_tlen, extra);
						cliInst->data.rxIndex = start + full_len;
						cliInst->edit.rxCursor = cliInst->data.rxIndex;
						cliInst->edit.redraw_flag = 1;
					}
				}
			}
		}
	}
}

/**
 * @brief   Perform redraw of current input line and reposition cursor
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   When `edit.redraw_flag` is set this function prints the current
 *   `data.rxBuffer` preceded by CR and then moves the terminal cursor
 *   leftwards to match `edit.rxCursor` if needed.
 */
static void CliUsart_HandleRedrawAndCursor(cli_usart_t* cliInst)
{
	if (cliInst->edit.redraw_flag)
	{
		cliInst->edit.redraw_flag = 0;
		CliUsart_printf(cliInst, "\r%s", cliInst->data.rxBuffer);

		/* after full redraw, move cursor to rxCursor position (if not at line end) */
		if (cliInst->edit.rxCursor < cliInst->data.rxIndex)
		{
			int move_left = cliInst->data.rxIndex - cliInst->edit.rxCursor;
			char seq[16];
			int n = snprintf(seq, sizeof(seq), "\x1B[%dD", move_left);
			if (n > 0) Serv_send(cliInst, seq, n);
		}
	}
}

/**
 * @brief   Send pending TX FIFO content via peripheral
 * @param   cliInst    Pointer to CLI instance
 * @details
 *   If there is data queued in `data.txFifo` and the peripheral is not
 *   currently transmitting, acquires the buffer and starts a non-blocking
 *   transmit via `periph.Send`. Clears `data.sendCompleteFlag` to indicate
 *   TX is in progress.
 */
static void CliUsart_ProcessPendingSend(cli_usart_t* cliInst)
{
	if (!FifoStr_isEmpty(cliInst->data.txFifo))
	{
		/* check if no active send ongoing */
		if (cliInst->data.sendCompleteFlag)
		{
			/* get acquired string */
			uint8_t* strPtr = NULL;
			int length = 0;
			if (FifoStr_acquireAll(cliInst->data.txFifo, &strPtr, &length) != 0)
			{
				/* failed to acquire string */
				return;
			}
			else if (strPtr && length > 0)
			{
				/* send via peripheral (non-blocking DMA/IT) */
				cliInst->periph.Send((char*)strPtr, length);

				/* clear send-complete flag (TX in progress) */
				cliInst->data.sendCompleteFlag = 0;
			}
		}
	}
}


