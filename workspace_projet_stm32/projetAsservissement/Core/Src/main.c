/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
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
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define COMM_TIMEOUT_MS 5U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
typedef enum {
	ATTENTE = 0, TRANSMISSION_BITS, ATTENTE_FIN
} CommState_t;

static volatile CommState_t comm_state = ATTENTE;
static volatile uint32_t angle_private = 0;
static volatile uint8_t bit_index = 0;
static volatile uint32_t last_comm_tick = 0;

volatile int32_t nbTicks = 0;
volatile int32_t angle = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_SET);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {
		if (comm_state != ATTENTE) {
			__disable_irq();
			if (comm_state != ATTENTE && (HAL_GetTick() - last_comm_tick) > COMM_TIMEOUT_MS) {
				comm_state = ATTENTE;
				bit_index = 0;
				HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_SET);
			}
			__enable_irq();
		}

		//communication : version synchrone

		/*HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_SET);
		if (HAL_GPIO_ReadPin(RX_PIN_GPIO_Port, RX_PIN_Pin) == GPIO_PIN_RESET) { //attente front descendant raspi
			angle_private = angle;
			HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_RESET); //ack de la demande raspi
			for (int i = 0; i < 32; i++) {
				while (!HAL_GPIO_ReadPin(RX_PIN_GPIO_Port, RX_PIN_Pin)) {
				} //attente du front montant -> début transmission
				GPIO_PinState bit =
						((angle_private >> i) & 0x01) ?
								GPIO_PIN_SET : GPIO_PIN_RESET;
				HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, bit);
				while (HAL_GPIO_ReadPin(RX_PIN_GPIO_Port, RX_PIN_Pin)) {
				} //attente du front descendant -> fin de transmission
			}
			while (!HAL_GPIO_ReadPin(RX_PIN_GPIO_Port, RX_PIN_Pin)) {
			}
		}*/
	}
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART2;
  PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 38400;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, TX_PIN_Pin|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : RX_PIN_Pin */
  GPIO_InitStruct.Pin = RX_PIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(RX_PIN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TX_PIN_Pin LD2_Pin */
  GPIO_InitStruct.Pin = TX_PIN_Pin|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : HALL_A_Pin HALL_B_Pin */
  GPIO_InitStruct.Pin = HALL_A_Pin|HALL_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);

  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
	if (GPIO_Pin == HALL_A_Pin) {
		uint8_t A = HAL_GPIO_ReadPin(HALL_A_GPIO_Port, HALL_A_Pin);
		uint8_t B = HAL_GPIO_ReadPin(HALL_B_GPIO_Port, HALL_B_Pin);

		if ((A == 1 && B == 0) || (A == 0 && B == 1)) {
			//horaire
			nbTicks++;
		} else if ((A == 1 && B == 1) || (A == 0 && B == 0)) {
			//anti-horaire
			nbTicks--;
		}
		angle = nbTicks;
	} else if (GPIO_Pin == HALL_B_Pin) {
		uint8_t A = HAL_GPIO_ReadPin(HALL_A_GPIO_Port, HALL_A_Pin);
		uint8_t B = HAL_GPIO_ReadPin(HALL_B_GPIO_Port, HALL_B_Pin);

		if ((A == 1 && B == 1) || (A == 0 && B == 0)) {
			//horaire
			nbTicks++;
		} else if ((A == 0 && B == 1) || (A == 1 && B == 0)) {
			//anti-horaire
			nbTicks--;
		}
		angle = nbTicks;
	} else if (GPIO_Pin == RX_PIN_Pin) {
		GPIO_PinState rx_state = HAL_GPIO_ReadPin(RX_PIN_GPIO_Port, RX_PIN_Pin);
		switch (comm_state) {
		case ATTENTE:
			if (rx_state == GPIO_PIN_RESET) { // Front descendant : demande Raspi
				angle_private = (uint32_t) angle;
				bit_index = 0;
				last_comm_tick = HAL_GetTick();
				HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_RESET); // ACK
				comm_state = TRANSMISSION_BITS;
			}
			break;

		case TRANSMISSION_BITS:
			last_comm_tick = HAL_GetTick();
			if (rx_state == GPIO_PIN_SET) { // Front montant : envoi du bit i
				GPIO_PinState bit =
						((angle_private >> bit_index) & 0x01U) ?
								GPIO_PIN_SET : GPIO_PIN_RESET;
				HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, bit);
				bit_index++;
			} else { // Front descendant : fin du bit
				if (bit_index >= 32) {
					comm_state = ATTENTE_FIN;
				}
			}
			break;

		case ATTENTE_FIN:
			if (rx_state == GPIO_PIN_SET) { // Dernier front montant : fin de trame
				HAL_GPIO_WritePin(TX_PIN_GPIO_Port, TX_PIN_Pin, GPIO_PIN_SET);
				comm_state = ATTENTE;
			}
			break;
		}
	}
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
