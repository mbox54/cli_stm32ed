/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

/* USER CODE BEGIN 0 */
#include "gpio.h"

static volatile char rxSymbol;
static void (*Usart1_ProceedSymbolUser)(char symbol) = NULL;
static void (*Usart1_TxCompleteUser)(void) = NULL;
/* USER CODE END 0 */

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_tx;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin = UART1_CLI_TX_Pin|UART1_CLI_RX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF1_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART1 DMA Init */
    /* USART1_TX Init */
    hdma_usart1_tx.Instance = DMA1_Channel2;
    hdma_usart1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_usart1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart1_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart1_tx.Init.Mode = DMA_NORMAL;
    hdma_usart1_tx.Init.Priority = DMA_PRIORITY_LOW;
    if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmatx,hdma_usart1_tx);

    /* USART1 interrupt Init */
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspInit 1 */

  /* USER CODE END USART1_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(GPIOA, UART1_CLI_TX_Pin|UART1_CLI_RX_Pin);

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmatx);

    /* USART1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
void SetUsart1ReceiveCallbackFunction(void RxProceed(char symbol))
{
	Usart1_ProceedSymbolUser = RxProceed;
}

void SetUsart1TxCompleteCallbackFunction(void TxComplete())
{
	Usart1_TxCompleteUser = TxComplete;
}

void Usart1_RxStart()
{
	if(HAL_UART_Receive_IT(&huart1, (uint8_t* volatile)&rxSymbol, 1) != HAL_OK)
	{
		Error_Handler();
	}
}

void Usart1_Send(char* text, int length)
{
	if (text == NULL || length <= 0)
		return;

	/* Start blocking transmit */
	if (HAL_UART_Transmit(&huart1, (uint8_t*)text, (uint16_t)length, 5000) != HAL_OK)
	{
		/* transmission start failed */
		Error_Handler();
	}
	else
	{
		Usart1_TxCompleteUser();
	}


//	/* Start non-blocking transmit using DMA if available, otherwise IT */
//	if (HAL_UART_Transmit_DMA(&huart1, (uint8_t*)text, (uint16_t)length) != HAL_OK)
//	{
//		/* Fallback to interrupt-based transmit */
//		if (HAL_UART_Transmit_IT(&huart1, (uint8_t*)text, (uint16_t)length) != HAL_OK)
//		{
//			/* transmission start failed */
//			Error_Handler();
//		}
//	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	// console module proceeding receive
	/// \note 1 symbol by receive mode
	if (Usart1_ProceedSymbolUser)
	{
		/* pass received symbol to upper layer for processing */
		Usart1_ProceedSymbolUser(rxSymbol);
	}


	/* user signaling (LED toggle) left as optional hook if needed */
	SetL4orange_Toggle();
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	/* notify upper layer about TX completion */
	if (Usart1_TxCompleteUser)
	{
		Usart1_TxCompleteUser();
	}
}
/* USER CODE END 1 */
