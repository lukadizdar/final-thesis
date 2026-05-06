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
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "../../lvgl/lvgl.h"
#include "../../lv_conf.h"
#include "../../hal_stm_lvgl/tft/tft.h"
#include "../../hal_stm_lvgl/touchpad/touchpad.h"
#include "password_keyboard.h"
#include "tim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
//Buffer defines
#define SSID_BUFFER_LEN 32
#define PASSWORD_BUFFER_LEN 32
#define IP_BUFFER_LEN 32
#define RX_BUFFER_SIZE 2048
//Command defines
#define HAL_PHASE_SETUP 0
#define HAL_PHASE_SENSOR 1
#define SENSOR_ADDR 0x70
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
 uint32_t lvgl_last_tick = 0;

 //Flags
 volatile uint8_t working_phase = HAL_PHASE_SETUP;
 volatile uint8_t rx_event = 0;
 volatile uint32_t cnt = 0;
 volatile uint32_t NewReceivedChars;
 volatile uint32_t last_size = 0;
 volatile uint8_t toggle = 0;
 uint8_t ok_flag = 1;
 uint8_t error_flag = 0;
 uint8_t setup_flags = 0;
 uint8_t clear_ok_error_flag = 1;
 uint8_t i2c_error_flag = 0;

 float temp, hum;
 volatile uint8_t tim_flag = 0;
 volatile uint8_t i2c_tx_flag = 0;
 volatile uint8_t i2c_rx_flag = 0;
 uint8_t rx_buf[6];
 uint8_t timer_init = 1;
 uint8_t initialization = 1;

 //Buffers
 char selected_ssid[SSID_BUFFER_LEN] = {0};
 char wifi_password[PASSWORD_BUFFER_LEN] = {0};
 char ip_buffer[IP_BUFFER_LEN] = {0};
 char rx_buffer[RX_BUFFER_SIZE];
 char string_buffer[RX_BUFFER_SIZE];
 char cwjap_buffer[128];
 char esp32_buffer[128];
 char cwlap_buffer[RX_BUFFER_SIZE];



/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void LTDC_Clock_Init(void)
{
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	/*
	 * Configures LTDC clock to 6.25MHz
	 */
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
	PeriphClkInitStruct.PLLSAI.PLLSAIN = 50;
	PeriphClkInitStruct.PLLSAI.PLLSAIR = 2;
	PeriphClkInitStruct.PLLSAIDivR = RCC_PLLSAIDIVR_8;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
	{
	  Error_Handler();
	}
}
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
  LTDC_Clock_Init();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C3_Init();
  MX_UART5_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  HAL_Send_AT_Message("AT+CIPCLOSE\r\n");
  lv_init();
  tft_init();
  touchpad_init();
  lv_disp_set_rotation(lv_disp_get_default(),LV_DISP_ROT_270);
  keyboard_create_ui();
  keyboard_create_ui_ip();
  sensor_widget_create_ui();
  ap_list_create_ui();
  setup_screen_ui();
  HAL_UARTEx_ReceiveToIdle_DMA(&huart5, (uint8_t*)rx_buffer, RX_BUFFER_SIZE);
  __HAL_DMA_DISABLE_IT(huart5.hdmarx, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(huart5.hdmarx, DMA_IT_TC);


  show_setup_screen();


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  	  //REFRESH SCREEN EVERY 5 MS
	  uint32_t current_tick = HAL_GetTick();
  	  if (current_tick - lvgl_last_tick >= 5) {
  	      lvgl_last_tick = current_tick;
  	      lv_timer_handler();
  	  }
  	  //SETUP PHASE
  	  if (working_phase == HAL_PHASE_SETUP) {
  		  //USART SETUP RX ENABLE

  		  	//USART RX EVENTS
  		  	if (rx_event == 1 || initialization == 1) {
  		  		rx_event = 0;
  		  		initialization = 0;
  		  		UART_String_Handling();
				OK_Checking();

				if (setup_flags < 3) {

					if (error_flag) {
						error_flag = 0;
					if (setup_flags > 0) setup_flags--; // avoid underflow
						ESP32_Initialization_Steps(setup_flags);
					}
					else if (ok_flag){
						ok_flag = 0;
						ESP32_Initialization_Steps(setup_flags++);
									  }
								  }
				else if (setup_flags == 3) {
					if (ok_flag) {
						ESP32_Initialization_Steps(setup_flags++);
						show_ap();
					}
					else if (error_flag) {
						ESP32_Initialization_Steps(setup_flags);
					}
				}
  		  	}
  		  	if (setup_flags >= 4 && setup_flags < 6){
					if (clear_ok_error_flag ==1) {
							ok_flag = 0;
							error_flag = 0;
							clear_ok_error_flag = 0;
					}
					if (cwjap_send_ready > 0 && cwjap_send_ready <= 2) {
						if (cwjap_send_ready == 1) { //if 1 -> send it initially
							ok_flag = 0;
							error_flag = 0;
							ESP32_Initialization_Steps(setup_flags);
							cwjap_send_ready++; //increment to 2
						}
						else if (cwjap_send_ready == 2) { //checking out result
							if (ok_flag) {
								ok_flag = 0;
								cwjap_send_ready = 0; //if ok -> put flag down to 0
								show_ip_keyboard();
								setup_flags++;
							}
							else if (error_flag) {
								error_flag = 0;
								cwjap_send_ready = 0;
								show_ap();
							}
							else {
								setup_screen_set_label("Connecting to Wi-Fi...");
								show_setup_screen();
							}

						}

					}
					else if (cipstart_send_ready) {
						cipstart_send_ready = 0;
						ESP32_Initialization_Steps(setup_flags++);
					}
				}
				else if (setup_flags == 6) {
					working_phase = HAL_PHASE_SENSOR;
				}

  	  	  	  }

	  if (working_phase == HAL_PHASE_SENSOR) {
		  if (timer_init) {
			  HAL_TIM_Base_Start_IT(&htim2);
			  show_temp_hum();
			  timer_init = 0;
		  }

		  if (tim_flag) {
			  tim_flag = 0;

			  uint8_t wake_cmd[2] = {0x35, 0x17}; // wakeup cmd
			  HAL_I2C_Master_Transmit(&hi2c3, SENSOR_ADDR << 1, wake_cmd, 2, HAL_MAX_DELAY);
			  HAL_Delay(1);

			  uint8_t cmd[2] = { 0x7C, 0xA2 };  // measure cmd
			  HAL_I2C_Master_Transmit_IT(&hi2c3, SENSOR_ADDR << 1, cmd, 2);
		  }
		  if (i2c_tx_flag) {
			  i2c_tx_flag = 0;
			  HAL_I2C_Master_Receive_IT(&hi2c3, SENSOR_ADDR << 1 | 0x01, rx_buf, 6);

		  }
		  if (i2c_rx_flag) {
			  i2c_rx_flag = 0;
			  uint16_t raw_temp = (rx_buf[0] << 8) | rx_buf[1];
			  uint16_t raw_hum  = (rx_buf[3] << 8) | rx_buf[4];
			  temp = -45.0 + 175.0 * ((float)raw_temp / 65535.0);
			  hum  = 100.0 * ((float)raw_hum / 65535.0);
			  char sensor_data[64] = {0};
			  snprintf(sensor_data, sizeof(sensor_data),"%.2f!%.2f", temp, hum);
			  int msg_len = strlen(sensor_data);
			  char at_command[32] = {0};
			  snprintf(at_command, sizeof(at_command), "AT+CIPSEND=%d\r\n", msg_len);
			  HAL_Send_AT_Message(at_command);
			  HAL_Delay(5);
			  HAL_Send_AT_Message(sensor_data);
			  HAL_Delay(5);
			  update_headings(temp, hum);
			  //Sensor sleep
			  uint8_t cmd[2] = {0xB0, 0x98};
			  HAL_I2C_Master_Transmit(&hi2c3, SENSOR_ADDR << 1, cmd, 2, HAL_MAX_DELAY);
			  if (!tim_flag && !rx_event && !i2c_tx_flag && !i2c_rx_flag) {
			      __WFI();  // cpu sleep mode
			  }
		  }

	  }
  }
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
  {
	  if (GPIO_Pin == GPIO_PIN_0) {
		  if (!toggle) {
			  toggle = 1;
			  working_phase = HAL_PHASE_SENSOR; //FORCEFULLY EXIT SETUP PHASE
		  }
	  }
  }

void HAL_Send_AT_Message(char* buffer) {
	  HAL_UART_Transmit_DMA(&huart5, (uint8_t*)buffer, strlen(buffer));
}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
	if (huart->Instance == UART5) {
		rx_event = 1;
		cnt = Size;
	}
}

void UART_String_Handling() {
	if (cnt != last_size) {
			if (cnt > last_size) {
				NewReceivedChars = cnt - last_size;
				memset(string_buffer,0,RX_BUFFER_SIZE);
					for (uint32_t i=0; i < NewReceivedChars; i++) {
						string_buffer[i] = rx_buffer[i+last_size];
					}

			}
			else {
				NewReceivedChars = RX_BUFFER_SIZE - last_size;
			      for (uint32_t i = 0; i < NewReceivedChars; i++)
			      {
			        string_buffer[i] = rx_buffer[last_size + i];
			      }
			      if (cnt > 0) {
			    	  for (uint32_t i = 0; i < cnt; i++)
			    	  {
			    	    string_buffer[NewReceivedChars + i] = rx_buffer[i];
			    	  }
			    	  NewReceivedChars += cnt;
			      }
			}

		}
		last_size = cnt;
}
void OK_Checking() {
	  if (strstr(string_buffer, "OK") != NULL) {
		  ok_flag = 1;
	  }
	  else if (strstr(string_buffer, "ERROR") != NULL) {
		  error_flag = 1;
	  }
	  else {
	  }
}
void ESP32_Initialization_Steps(uint8_t setup_value) {
	  switch (setup_value) {
		case 0:
			HAL_Send_AT_Message("AT\r\n");
			break;
		case 1:
			HAL_Send_AT_Message("AT+CWMODE=1\r\n");
			break;
		case 2:
			HAL_Send_AT_Message("AT+CWLAP\r\n");
			break;
		case 3:
			format_cwlap_to_list(string_buffer, cwlap_buffer, RX_BUFFER_SIZE);
			fill_list();
			HAL_Send_AT_Message("AT\r\n");
			break; //only at sent
		case 4:
			HAL_Send_AT_Message(cwjap_buffer);
			break;
		case 5:
			HAL_Send_AT_Message(esp32_buffer);
			break;
		default:
			break;
	}
}

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c->Instance == I2C3) {
        i2c_tx_flag = 1;
    }
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c->Instance == I2C3) {
        i2c_rx_flag = 1;
    }
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	if (htim->Instance == TIM2) {
		tim_flag = 1;
	}
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c->Instance == I2C3) {
    	i2c_error_flag = 1;
    }
}

void format_cwlap_to_list(const char *cwlap_response, char *output_buffer, size_t buffer_size) {
    const char *start = cwlap_response;
    output_buffer[0] = '\0'; // clear output

    while ((start = strstr(start, "+CWLAP:(")) != NULL) {
        const char *quote1 = strchr(start, '"');
        if (!quote1) break;

        const char *quote2 = strchr(quote1 + 1, '"');
        if (!quote2) break;

        int len = quote2 - quote1 - 1;
        if (len <= 0 || len >= RX_BUFFER_SIZE) {
            start = quote2 + 1;
            continue;
        }

        char ssid[RX_BUFFER_SIZE] = {0};
        strncpy(ssid, quote1 + 1, len);
        strncat(output_buffer, ssid, buffer_size - strlen(output_buffer) - 1);
        strncat(output_buffer, "\r\n", buffer_size - strlen(output_buffer) - 1);
        start = quote2 + 1;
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
