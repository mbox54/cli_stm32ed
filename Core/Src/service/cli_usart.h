/**
  ******************************************************************************
  * @file           : cli_usart.h
  * @brief          : UART CLI (Command Line Interface) module with command history
  *                   and ANSI escape sequence support.
  *                   
  * @description    :
  *   This module implements an interactive CLI interface over UART with:
  *   - Command history (up/down arrow keys for navigation)
  *   - Line editing: backspace, DEL, Ctrl-U (kill line), Ctrl-W (delete word)
  *   - Control sequences: Ctrl-C (cancel input), Tab
  *   - ANSI escape sequence parsing (cursor Up/Down for history)
  *   - Circular history buffer (CLI_HISTORY_LINES entries)
  *   - ISR-safe symbol processing with escape state machine
  *
  * @usage          :
  *   1) Initialize: CliUsart_init(&cli_instance)
  *   2) In UART RX IRQ: call CliUsart_ProceedSymbol(&cli_instance, received_char)
  *   3) In main loop: check cli_instance.data.cmdFlag for new command
  *   4) Process command from cli_instance.data.rxBuffer[]
  *   5) Reset: cli_instance.data.cmdFlag = 0
  *
  * @keyboard_shortcuts :
  *   - Enter            : complete command (set cmdFlag)
  *   - Backspace / DEL  : delete last character
  *   - Ctrl-C (0x03)    : cancel current input
  *   - Ctrl-U (0x15)    : kill entire line
  *   - Ctrl-W (0x17)    : delete previous word
  *   - Tab (0x09)       : insert tab character
  *   - Arrow Up (ESC[A) : navigate history backward
  *   - Arrow Down (ESC[B): navigate history forward
  *
  * @version        :
  *   v.3 / 17.11.2025
  *   + Command history with circular buffer
  *   + ANSI escape sequence parsing (cursor navigation)
  *   + Extended control characters (Ctrl-C, Ctrl-U, Ctrl-W, DEL)
  *   + Fixed Serv_printf (va_list handling)
  *
  ******************************************************************************
  */


/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CONSOLE_H
#define __CONSOLE_H

/* disable if not in debug mode */
/*#ifdef MODE_CONSOLE_ENABLED*/

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include "fifo_string.h"
#include <stdarg.h>

/* Defines -------------------------------------------------------------------*/
#define CLI_HISTORY_LINES    8       /* number of stored history entries */
#define CLI_HISTORY_SIZE     256     /* total size of history buffer */
#define CLI_RX_BUFFER_SIZE   128     /* size of RX input buffer */
#define CLI_TX_BUFFER_SIZE   256     /* size of TX output buffer */

#define CLI_MAX_PRINT_SIZE 	 (256 * 16)  /* max formatted print size */

/* Peripheral callbacks / binding to HW */
typedef struct {
  void (*ReceiveStart)(void);
  void (*ProceedSymbol)(char symbol);
  void (*Send)(char* text, int length);
  void (*SendComplete)(void);
  void (*Error)(int errorId);
} cli_usart_periph_t;

/* Minimal RX/TX runtime data (kept in main data structure) */
typedef struct {
  char *rxBuffer;
  char *txBuffer;
  fstr_inst_t *txFifo;
  int rxBufferSize;
  int txBufferSize;
  int sendCompleteFlag;
  int rxIndex;
  int cmdFlag;
  int endOfLineFlag;
  /* last displayed line length (bytes) — used to clear trailing chars when
     rendering shorter history entries on terminals without ANSI ESC[K support */
  int last_display_len;
  /* if non-zero, terminal supports ANSI CSI sequences like ESC[K; if zero,
     the code will clear tail by sending spaces */
  int terminal_ansi_support;
} cli_usart_data_t;

/* History-related data */
typedef struct {
  char history_buffer[CLI_HISTORY_SIZE];    /* continuous buffer for all history entries */
  int history_offsets[CLI_HISTORY_LINES];   /* offset of each command start in history_buffer */
  int history_lengths[CLI_HISTORY_LINES];   /* length of each command (in bytes) */
  int history_count;                        /* number of entries stored (<= CLI_HISTORY_LINES) */
  int history_index;                        /* current position for navigation (0..history_count) */
  int history_buffer_pos;                   /* circular write position in history_buffer (0..CLI_HISTORY_SIZE) */
  int history_oldest_idx;                   /* index of oldest entry when buffer full (0..CLI_HISTORY_LINES-1) */
} cli_usart_history_t;

/* Edit/navigation-related data (cursor, insert/delete, ESC state) */
typedef struct {
  int rxCursor;             /* current cursor position (0..rxIndex) */
  volatile uint8_t insert_pending; /* ISR -> main: insert a char at cursor */
  char insert_char;         /* char to insert (when insert_pending set) */
  volatile uint8_t delete_pending; /* ISR -> main: delete at cursor */
  /* Range deletion (for Ctrl-W): ISR marks a range to delete in main */
  volatile uint8_t delete_range_pending; /* ISR -> main: delete range pending */
  int delete_range_start;   /* start index of range to delete */
  int delete_range_length;  /* length of range to delete */
  /* Kill-to-start (Ctrl-U) pending flag */
  volatile uint8_t kill_pending; /* ISR -> main: kill from line start to cursor */
  int kill_count;           /* number of chars to remove from start to cursor */
  int redraw_flag;
  /* escape sequence parser state */
  int esc_state;            /* 0 - normal, 1 - saw ESC, 2 - saw ESC [ */
  /* Tab-completion (deferred to main loop) */
  volatile uint8_t completion_pending; /* ISR -> main: perform completion */
  int completion_token_start; /* token start index to complete */
  int completion_token_len;   /* current token length */
  /* Cyclic completion: track matches and current selection */
  int completion_match_idx;   /* current match index (-1 = no selection, 0..n-1 = match index) */
  int completion_match_count; /* total number of matches found */
  int completion_original_len; /* original token length before completion */
  volatile uint8_t completion_cycle; /* cyclic selection active (Tab pressed multiple times) */
} cli_usart_edit_t;

typedef struct
{
  const char* name;
  void (*funct)(void);
} cli_usart_cmd_t;

/* Top-level CLI instance */
typedef struct {
  cli_usart_periph_t periph;
  cli_usart_data_t data;
  cli_usart_history_t history;
  cli_usart_edit_t edit;
  cli_usart_cmd_t* cmds;
  int cmd_count;
} cli_usart_t;

////////////////////////////////////////////////////////////
/* Function prototypes */
////////////////////////////////////////////////////////////
/* api */
int CliUsart_init(cli_usart_t* cliInst);
void CliUsart_sendComplete(cli_usart_t* cliInst);
void CliUsart_proceedSymbol(cli_usart_t* cliInst, char symbol);
void CliUsart_printf(cli_usart_t* cliInst, const char *__restrict format_str, ...);
/* vprintf variant accepts a va_list and is provided so callers that
   receive variadic args (like instance wrappers) can forward them
   correctly without losing the parameters. */
void CliUsart_vprintf(cli_usart_t* cliInst, const char *__restrict format_str, va_list args);
void CliUsart_printFile(cli_usart_t* cliInst, const char* text);


#ifdef __cplusplus
}
#endif

/*#endif // MODE_CONSOLE_ENABLED*/

#endif /* __CONSOLE_CMD_CTRL_H */