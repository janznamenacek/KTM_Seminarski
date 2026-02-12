/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "math.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#define GETCHAR_PROTOTYPE int __io_getchar(void)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#define GETCHAR_PROTOTYPE int fgetc(FILE *f)
#endif
PUTCHAR_PROTOTYPE
{
 HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
 return ch;
}
GETCHAR_PROTOTYPE
{
 uint8_t ch = 0;
 __HAL_UART_CLEAR_OREFLAG(&huart2);
 HAL_UART_Receive(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
 HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
 return ch;
}

#define adresa 0x38

float duty_cycle;
float state=-1;

float temperatura, vlaga,temp_c;
uint8_t kalibracija;
uint8_t pocetak_k[3] = {0xBE, 0x08, 0x00};
uint8_t pocetak_m[3] = {0xAC, 0x33, 0x00};
uint8_t mjerenje[6];
uint32_t vlaga_raw;
uint32_t temperatura_raw;




/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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
	setvbuf(stdin, NULL, _IONBF, 0);

	uint16_t pot;
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, 1);//led stop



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
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM6_Init();
  MX_ADC2_Init();
  MX_USART2_UART_Init();
  MX_TIM7_Init();
  MX_I2C3_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */


  while (1)
  {
	  HAL_I2C_Mem_Read(&hi2c3, adresa<<1, 0x71, 1, &kalibracija, 1, 100);
	  if(!(kalibracija&(1<<3)))
	  {
		  HAL_I2C_Master_Transmit(&hi2c3, adresa<<1, pocetak_k, 3, 100);
		  HAL_Delay(10);
	  }

	  HAL_I2C_Master_Transmit(&hi2c3, adresa<<1, pocetak_m, 3, 100);
	  HAL_Delay(80);

	  HAL_I2C_Master_Receive(&hi2c3, adresa<<1, mjerenje, 6, 100);
	  vlaga_raw = (mjerenje[1])<<12 | (mjerenje[2])<<4 | (mjerenje[3]>>4);
	  temperatura_raw = (mjerenje[3]&0x0F)<<16 | (mjerenje[4])<<8 | mjerenje[5];
	  temperatura = (temperatura_raw / pow(2,20))*200.0 - 50.0;
	  vlaga = (vlaga_raw / pow(2,20))*100;
	  printf("Temp = %.2f\n\n",temperatura);
	  printf("Humid = %.2f\n\n",vlaga);
	  HAL_ADC_Start(&hadc1);
	  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	  pot = HAL_ADC_GetValue(&hadc1);
	  duty_cycle = ((float)pot) / 4095 * 10000;


	  if(state==0){
		  for(float i=duty_cycle; i>500;i-=150){
		  __HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3, i);
		  printf("I: %f\r\n", i);
		  HAL_Delay(1);
		  }
		  HAL_Delay(50);
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, 0);// lijevi smjer
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, 0);// desni smjer
		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, 1);//led stop
		  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, 0);//led lijevo
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, 0);//led desno
		  state=-1;

	  }
	  else if(state==1){
		  if(temperatura<32){
			  if(duty_cycle<500){
				  __HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3, 0);
			  }
			  else{
				  __HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3, duty_cycle);
			  }
		  }
		  else{
			  __HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3, 10000);

			  for(uint16_t i=0; i<10;i++){
				  HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_6);
				  HAL_Delay(700);
			  }
		  }

	  //__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3, duty_cycle);
	  HAL_Delay(200);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */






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
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
