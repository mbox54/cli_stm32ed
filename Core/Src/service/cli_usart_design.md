# Документ: Описание алгоритмов модуля `cli_usart.c`

Дата: 20.11.2025

Назначение
- Краткое описание: модуль обеспечивает UART-CLI с историей команд, редактированием строки, поддержкой ANSI-escape последовательностей и автодополнением. Логика ввода разбита на ISR-совместимую часть (обработка байта) и отложенную логику в main-loop (сложные изменения буфера, пересылка больших фрагментов).

Ключевые сущности
- `cli_usart_t *cliInst` — экземпляр интерфейса (буферы, состояние редактирования, история, FIFO TX).
- Поля (важные для потоков):
  - `data.rxBuffer`, `data.rxIndex`, `data.rxBufferSize`
  - `data.txFifo`, `data.sendCompleteFlag`
  - `data.cmdFlag`
  - `edit.rxCursor`, `edit.esc_state`, `edit.redraw_flag`
  - `edit.insert_pending`, `edit.delete_pending`, `edit.delete_range_pending`, `edit.kill_pending`
  - `edit.completion_*` — поля автодополнения
  - `history.*` — кольцевая история команд

Общее правило разделения обязанностей
- В ISR (функция `CliUsart_ProceedSymbol`) выполняются только быстрые операции: обновление состояний, установка флагов, кратковременное эхо через `Serv_echoChar` (enqueue в TX-FIFO), вызов `periph.ReceiveStart()` для продолжения приёма. Любые memmove/вставки/удаления, которые могут быть дорогими, помечаются флагами и выполняются в main-loop вызовом `CliUsart_process()`.

Структура API (основные функции модуля)
- ISR-путь:
  - `void CliUsart_ProceedSymbol(cli_usart_t* cliInst, char symbol)` — основная точка входа для каждого байта (вызывается из UART RX ISR)
  - Вспомогатели (static), вызываемые из ISR:
    - `CliUsart_HandleEscapeSeq` — обработка завершённых CSI-последовательностей
    - `CliUsart_HandleCommandComplete` — Enter: установка `data.cmdFlag`, сохранение в историю
    - `CliUsart_HandleBackspace` — обработка Backspace/DEL
    - `CliUsart_HandleControlChar` — Ctrl-C/U/W
    - `CliUsart_HandleTabCompletion` — пометка автодополнения
    - `CliUsart_HandleRegularChar` — обработка печатных символов (0x20-0x7E)
- Main-loop (deferred):
  - `void CliUsart_process(cli_usart_t* cliInst)` — вызывается в основной задаче/цикле, чтобы выполнить отложенные действия
  - Вспомогатели (static), вызываемые из `CliUsart_process` по очереди:
    - `CliUsart_ProcessCommandFlag` — выполнение команды, вызов парсера
    - `CliUsart_ProcessDeleteRange` — удаление диапазона (Ctrl-W)
    - `CliUsart_ProcessKillPending` — kill-to-start (Ctrl-U)
    - `CliUsart_ProcessDeletePending` — удаление одного символа (deferred)
    - `CliUsart_ProcessInsertPending` — вставка отложенного символа
    - `CliUsart_ProcessCompletionPending` — подстановка автодополнения (Tab)
    - `CliUsart_HandleRedrawAndCursor` — перерисовка строки и позиционирование курсора
    - `CliUsart_ProcessPendingSend` — отправка данных из `data.txFifo` через `periph.Send`

Использования (варианты сценариев)

**1) Ввод печатного символа в конец строки**
- Пример ввода: пользователь вводит символ `A` при пустой или конечной позиции курсора.
- Поведение и цепочка вызовов:
  1. UART RX ISR вызывает `CliUsart_ProceedSymbol(cliInst, 'A')`
  2. В `CliUsart_ProceedSymbol` проверяется `esc_state` ? нормальный путь ? распознаётся печатный символ
  3. Вызов `CliUsart_HandleRegularChar(cliInst, 'A')`
     - если `edit.rxCursor == data.rxIndex` и места хватает: `data.rxBuffer[data.rxIndex++] = 'A'`, `Serv_echoChar(cliInst, 'A')`, `edit.rxCursor` обновляется
     - нет установки `insert_pending` (операция быстая)
  4. `periph.ReceiveStart()` вызывается в конце ISR
  5. В main-loop: `CliUsart_process` вызывает `CliUsart_HandleRedrawAndCursor` только при флагах (обычно не требуется)
  6. `CliUsart_ProcessPendingSend` захватывает данные из `data.txFifo` и вызывает `periph.Send()` (некоторый DMA/IT отправит и сбросит `data.sendCompleteFlag`)

**2) Вставка символа в середину строки**
- Пример ввода: текущая строка "hello_world", курсор на позиции после 'o', пользователь набирает `X`.
- Поведение и цепочка вызовов:
  1. ISR ? `CliUsart_ProceedSymbol(cliInst,'X')`
  2. `CliUsart_HandleRegularChar` обнаруживает `edit.rxCursor != data.rxIndex` ? ставит `edit.insert_pending=1`, `edit.insert_char='X'`, инкрементирует `edit.rxCursor`, `edit.redraw_flag=1`
  3. В main-loop: `CliUsart_ProcessInsertPending` выполнит memmove + вставку символа и обновит `data.rxIndex`
  4. `CliUsart_HandleRedrawAndCursor` отправит `
