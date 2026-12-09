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
#include "dma.h"
#include "i2c.h"
#include "iwdg.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "keypad.h"
#include "flashM.h"
#include "lcd.h"
#include "camera.h"
#include "network.h"
#include "network_data.h"
#include <math.h>

// Note: These headers will be required once you drop in the third-party SDKs
// #include "ArducamMega.h"
// #include "ai_platform.h"
// #include "network.h"
// #include "network_data.h"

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
SystemState currentState = STATE_SLEEP;
uint8_t wakeup_flag = 0;

// Token tracking
uint16_t current_token = 1;

// Timing and Debounce tracking
uint32_t lastActivityTime = 0;
uint32_t lastTouchTime = 0;

// Keypad input buffer
char keypadBuffer[MAX_ID_LENGTH + 1] = {0};
uint8_t keypadIndex = 0;

// Static Image Buffer: 112x112 pixels * 2 bytes (RGB565) = ~25KB
static uint8_t cameraFrameBuffer[112 * 112 * 2];

ai_handle network = AI_HANDLE_NULL;
ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE];
ai_buffer *ai_input;
ai_buffer *ai_output;

#define AI_OUT_SCALE 0.002177726f
#define AI_OUT_ZP -5
#define FACE_VECTOR_SIZE 128

// --- Pre-loaded Baseline Database ---
CustomerRecord baselineDB[30];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
int Run_Face_Inference(void);
void Extract_Face_Vector(float* out_vector);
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
  HAL_DBGMCU_EnableDBGSleepMode();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_I2C3_Init();
  MX_SPI3_Init();
  MX_UART4_Init();
  MX_IWDG_Init();
  /* USER CODE BEGIN 2 */
  // 1. Initialize Console Output
    printf("\r\n========================================\r\n");
    printf("  Offline Bank Token Kiosk\r\n");
    printf("  System Architecture: AMK\r\n");
    printf("========================================\r\n");

    // 2. Initialize Custom Hardware
    // 2. Initialize Custom Hardware
    Keypad_Init(&hi2c3);
    FlashM_Init(&hspi3);
    LCD_Init(&hspi1);
    Camera_Init(&hspi1);

    // 3. Dynamic Database Initialization
	if (CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) {
		// LAPTOP CONNECTED: Start completely blank for testing
		printf("[DB] Laptop Debugger Detected. Erasing flash to start blank...\r\n");
		FlashM_EraseSector(0);
		memset(baselineDB, 0, sizeof(baselineDB)); // Clear RAM
		HAL_Delay(100);
	} else {
		// STANDALONE BOOT: Read existing users from Flash into RAM to survive power cuts
		printf("[DB] Standalone Boot. Loading database from W25Q32 Flash...\r\n");

		// Pull all 30 slots from the flash chip directly into our RAM array
		FlashM_ReadBytes(0, (uint8_t*)baselineDB, sizeof(baselineDB));

		// Count how many users were successfully recovered
		int loaded_users = 0;
		for(int i = 0; i < 30; i++) {
			if(baselineDB[i].bankID[0] != 0xFF && baselineDB[i].bankID[0] != '\0') {
				loaded_users++;
			}
		}
		printf("[DB] Memory retained. %d users recovered from Flash.\r\n", loaded_users);
	}

	printf("System Ready. Entering standby mode.\r\n");
	LCD_Clear(COLOR_BLACK);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	// --- SYSTEM WATCHDOGS & TIMERS ---
	HAL_IWDG_Refresh(&hiwdg);

	// 30-Second Inactivity Timeout
	if (currentState != STATE_SLEEP && (HAL_GetTick() - lastActivityTime > INACTIVITY_TIMEOUT_MS)) {
	  printf("\r\n[TIMEOUT] User abandoned session. Returning to sleep.\r\n");
	  LCD_Clear(COLOR_BLACK);
	  currentState = STATE_SLEEP;
	}

	// --- MAIN STATE MACHINE ---
	switch (currentState) {

		case STATE_SLEEP:
			  if (wakeup_flag) {
				  wakeup_flag = 0;
				  lastActivityTime = HAL_GetTick();
				  printf("\r\n[WAKE] Look at the lens and press 'D' to scan...\r\n");

				  LCD_Clear(COLOR_BLACK);
				  LCD_DrawString(5, 40, "Look at lens\nPress 'D' to scan", COLOR_GREEN, COLOR_BLACK, 1);

				  currentState = STATE_WAKE_PROMPT;
		  } else {
			  HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
		  }
		  break;

	  case STATE_WAKE_PROMPT:
		  {
			  char key = Keypad_GetKey();
			  if (key == 'D') {
				  lastActivityTime = HAL_GetTick();
				  currentState = STATE_SCANNING;
			  } else if (key == '*') {
				  currentState = STATE_ADMIN_MENU;
			  } else if (key == 'C') {
                  LCD_Clear(COLOR_BLACK);
                  currentState = STATE_SLEEP;
              }
		  }
		  break;

	  case STATE_SCANNING:
		  printf("[INFO] Capturing Frame... Disabling IRQ to prevent SPI tearing.\r\n");
		  HAL_IWDG_Refresh(&hiwdg);

			// Call your custom camera wrapper and pass the global image buffer
		  Camera_CaptureFace(cameraFrameBuffer);


		  HAL_IWDG_Refresh(&hiwdg);
		  printf("[INFO] Running AI Inference & Flash Search...\r\n");
		  int match_id = Run_Face_Inference(); // Capture the returned user ID

		  if (match_id >= 0) {
				  printf("[SUCCESS] Match found in Slot %d! Token: A-%03d\r\n", match_id, current_token);

				  char tokenMsg[32];
				  sprintf(tokenMsg, "ACCESS GRANTED\nToken: A-%03d", current_token);
				  LCD_Clear(COLOR_GREEN);

				  // Reduced font size to 1
				  LCD_DrawString(5, 40, tokenMsg, COLOR_BLACK, COLOR_GREEN, 1);

				  current_token++;
				  currentState = STATE_SUCCESS;
			  } else {
			  printf("[FAIL] Face not recognized. [#] Rescan  [A] Register  [C] Cancel\r\n");

			  LCD_Clear(COLOR_BLACK);
			  LCD_DrawString(10, 20, "Face Not\nFound", COLOR_RED, COLOR_BLACK, 2); // Moved Found to 2nd line
			  LCD_DrawString(5, 80, "[#] Rescan\n[A] Register\n[C] Cancel", COLOR_WHITE, COLOR_BLACK, 1);

			  currentState = STATE_REJECT_MENU;
		  }
		  break;

	  case STATE_SUCCESS:
		  printf("[OUTPUT] Triggering Relay/Token Dispenser...\r\n");

		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

		  // Break the 5-second delay into 1-second chunks to prevent IWDG reset
		  for(int i = 0; i < 5; i++) {
			  HAL_Delay(1000);
			  HAL_IWDG_Refresh(&hiwdg);
		  }

		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
		  LCD_Clear(COLOR_BLACK);
		  currentState = STATE_SLEEP;
		  break;

	  case STATE_ADMIN_MENU:
		  printf("\r\n[ADMIN] Enter 4-digit Master PIN to wipe database: ");
		  LCD_Clear(COLOR_RED);
		  LCD_DrawString(5, 20, "ADMIN MODE", COLOR_WHITE, COLOR_RED, 2);
		  LCD_DrawString(5, 50, "Enter PIN:", COLOR_WHITE, COLOR_RED, 1);

		  char admin_pin[5] = {0};
		  char display_pin[10] = ""; // Buffer for '*'
		  int pin_idx = 0;
		  uint32_t admin_timeout = HAL_GetTick();

		  while (pin_idx < 4 && (HAL_GetTick() - admin_timeout < 10000)) {
			  HAL_IWDG_Refresh(&hiwdg);
			  char k = Keypad_GetKey();
			  if (k >= '0' && k <= '9') {
				  admin_pin[pin_idx++] = k;
				  strcat(display_pin, "*");
				  LCD_DrawString(5, 70, display_pin, COLOR_WHITE, COLOR_RED, 2);
				  printf("*");
				  HAL_Delay(250);
			  } else if (k == 'C') {
				  break;
			  }
		  }

		  if (strcmp(admin_pin, "9999") == 0) {
			  printf("\r\n[ADMIN] PIN Accepted. Wiping W25Q32 Sector 0...\r\n");
			  LCD_Clear(COLOR_RED);
			  LCD_DrawString(10, 50, "WIPING MEMORY...", COLOR_WHITE, COLOR_RED, 1);

			  FlashM_EraseSector(0);
			  memset(baselineDB, 0, sizeof(baselineDB));

			  printf("[ADMIN] Wipe complete. Rebooting...\r\n");
			  HAL_Delay(1000);
			  HAL_NVIC_SystemReset();
		  } else {
			  printf("\r\n[ADMIN] Auth Failed.\r\n");
			  // Draw WRONG PIN, wait 2 seconds, then let it sleep
			  LCD_Clear(COLOR_RED);
			  LCD_DrawString(10, 50, "WRONG PIN", COLOR_WHITE, COLOR_RED, 2);
			  HAL_Delay(2000);
		  }
		  LCD_Clear(COLOR_BLACK);
		  currentState = STATE_SLEEP;
		  break;

	  case STATE_REJECT_MENU:
		  {
			  char key = Keypad_GetKey();
			  if (key != '\0') lastActivityTime = HAL_GetTick();

			  if (key == '#') {
				  currentState = STATE_SCANNING; // Rescan
			  } else if (key == 'A') {
				  printf("\r\n[REGISTER] Enter up to 8-digit Bank ID, press 'D' to confirm:\r\n");
				  keypadIndex = 0;
				  memset(keypadBuffer, 0, sizeof(keypadBuffer));

				  LCD_Clear(COLOR_BLUE);
				  LCD_DrawString(5, 20, "REGISTER", COLOR_WHITE, COLOR_BLUE, 2);
				  LCD_DrawString(5, 50, "Enter Bank ID:", COLOR_WHITE, COLOR_BLUE, 1);
				  currentState = STATE_REGISTER_ID;
			  } else if (key == 'C') {
				  LCD_Clear(COLOR_BLACK);
				  currentState = STATE_SLEEP;
			  }
		  }
		  break;

	  case STATE_REGISTER_ID:
		  {
			  char key = Keypad_GetKey();
			  if (key != '\0') {
				  lastActivityTime = HAL_GetTick();

				  if (key >= '0' && key <= '9') {
					  if (keypadIndex < MAX_ID_LENGTH) {
						  keypadBuffer[keypadIndex++] = key;
						  printf("%c", key);

						  LCD_Clear(COLOR_BLUE);
						  LCD_DrawString(5, 20, "REGISTER", COLOR_WHITE, COLOR_BLUE, 2);
						  LCD_DrawString(5, 50, "Enter Bank ID:", COLOR_WHITE, COLOR_BLUE, 1);
						  LCD_DrawString(5, 70, keypadBuffer, COLOR_YELLOW, COLOR_BLUE, 2);

						  // Show confirm prompt if array is full
						  if (keypadIndex == MAX_ID_LENGTH) {
							  LCD_DrawString(5, 100, "Press 'D' to confirm", COLOR_GREEN, COLOR_BLUE, 1);
						  }
					  }
				  } else if (key == 'B') {
					  if (keypadIndex > 0) {
						  keypadBuffer[--keypadIndex] = '\0';
						  printf("\b \b");

						  LCD_Clear(COLOR_BLUE);
						  LCD_DrawString(5, 20, "REGISTER", COLOR_WHITE, COLOR_BLUE, 2);
						  LCD_DrawString(5, 50, "Enter Bank ID:", COLOR_WHITE, COLOR_BLUE, 1);
						  LCD_DrawString(5, 70, keypadBuffer, COLOR_YELLOW, COLOR_BLUE, 2);
					  }
				  } else if (key == 'C') {
					  LCD_Clear(COLOR_BLACK);
					  currentState = STATE_SLEEP;
				  } else if (key == 'D') {
					  if (keypadIndex > 0) {
						  printf("\r\n[REGISTER] ID Locked: %s\r\n", keypadBuffer);
						  printf("Look at camera and press 'D' to link face...\r\n");

						  LCD_Clear(COLOR_BLUE);
						  LCD_DrawString(5, 20, "ID LOCKED", COLOR_YELLOW, COLOR_BLUE, 2);
						  LCD_DrawString(5, 60, "Look at lens\nPress 'D'", COLOR_WHITE, COLOR_BLUE, 1);
						  currentState = STATE_REGISTER_FACE;
					  }
				  }
			  }
		  }
		  break;

	  case STATE_REGISTER_FACE:
		  {
			  char key = Keypad_GetKey();
			  if (key == 'D') {
				  lastActivityTime = HAL_GetTick();

				  LCD_Clear(COLOR_BLUE);
				  LCD_DrawString(5, 40, "Scanning...", COLOR_WHITE, COLOR_BLUE, 2);
				  printf("[INFO] Capturing Face for DB... Writing to W25Q32 Flash...\r\n");

				  // 1. Find the first empty slot in the database
				  int new_idx = -1;
				  for (int i = 0; i < 10; i++) {
					  // Uninitialized RAM usually defaults to 0x00, Flash to 0xFF
					  if (baselineDB[i].bankID[0] == 0xFF || baselineDB[i].bankID[0] == '\0') {
						  new_idx = i;
						  break;
					  }
				  }

				  if (new_idx != -1) {
					  // 2. Generate Face Vector directly into the struct
					  Extract_Face_Vector(baselineDB[new_idx].faceVector);

					  // 3. Save Bank ID from the Keypad Buffer
					  strncpy(baselineDB[new_idx].bankID, keypadBuffer, MAX_ID_LENGTH);

					  // 4. Calculate sector offset and write to W25Q32 Flash
					  uint32_t address = new_idx * sizeof(CustomerRecord);
					  FlashM_WriteBytes(address, (uint8_t*)&baselineDB[new_idx], sizeof(CustomerRecord));
					  printf("[SUCCESS] Registered in Slot %d! Token: B-%03d\r\n", new_idx, current_token);

					  char tokenMsg[32];
					  sprintf(tokenMsg, "ACCESS GRANTED\nToken: B-%03d", current_token);
					  LCD_Clear(COLOR_GREEN);
					  LCD_DrawString(5, 40, tokenMsg, COLOR_BLACK, COLOR_GREEN, 1);

					  current_token++;
					  currentState = STATE_SUCCESS; // Routes to existing success block
				  } else {
					  printf("[ERR] Database Full!\r\n");
					  LCD_Clear(COLOR_RED);
					  LCD_DrawString(5, 40, "DB FULL!", COLOR_WHITE, COLOR_RED, 2);
					  HAL_Delay(2000);
					  LCD_Clear(COLOR_BLACK);
					  currentState = STATE_SLEEP;
				  }
			  } else if (key == 'C') {
				  LCD_Clear(COLOR_BLACK);
				  currentState = STATE_SLEEP;
			  }
		  }
		  break;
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 360;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
// Route standard printf() to UART4 (The FTDI console connection)
int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart4, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

// Capacitive Touch Sensor Interrupt Callback with 500ms Debounce
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == TOUCH_INT_Pin) {
        uint32_t currentTime = HAL_GetTick();
        if ((currentTime - lastTouchTime) > TOUCH_DEBOUNCE_MS) {
            wakeup_flag = 1;
            lastTouchTime = currentTime;
        }
    }
}

void Extract_Face_Vector(float* out_vector) {
    // 1. Capture Face
	HAL_IWDG_Refresh(&hiwdg);
    Camera_CaptureFace(cameraFrameBuffer);
    HAL_IWDG_Refresh(&hiwdg);

    // 2. Preprocess & Run AI
    if (network != AI_HANDLE_NULL) {
        ai_i8* in_data = (ai_i8*)ai_input[0].data;
        for(int i = 0; i < (112 * 112); i++) {
            uint16_t pixel = (cameraFrameBuffer[i*2] << 8) | cameraFrameBuffer[i*2 + 1];
            uint8_t r = (pixel & 0xF800) >> 8;
            uint8_t g = (pixel & 0x07E0) >> 3;
            uint8_t b = (pixel & 0x001F) << 3;

            in_data[i*3 + 0] = (ai_i8)((((float)r / 127.5f) - 1.0f) * 127.0f);
            in_data[i*3 + 1] = (ai_i8)((((float)g / 127.5f) - 1.0f) * 127.0f);
            in_data[i*3 + 2] = (ai_i8)((((float)b / 127.5f) - 1.0f) * 127.0f);
        }

        ai_network_run(network, &ai_input[0], &ai_output[0]);

        // 3. Dequantize directly into the provided output array
        ai_i8* out_data = (ai_i8*)ai_output[0].data;
        for(int i = 0; i < FACE_VECTOR_SIZE; i++) {
            out_vector[i] = ((float)out_data[i] - AI_OUT_ZP) * AI_OUT_SCALE;
        }
    }
}

int Run_Face_Inference(void) {
    ai_error err;

    if (network == AI_HANDLE_NULL) {
            ai_handle act_addr[] = { activations }; // Wrap in pointer array
            err = ai_network_create_and_init(&network, act_addr, NULL);
            if (err.type != AI_ERROR_NONE) {
                printf("[AI] Init Failed!\r\n");
                return -1;
            }
            ai_input = ai_network_inputs_get(network, NULL);
            ai_output = ai_network_outputs_get(network, NULL);
        }

    // Unpack Arducam RGB565 (2 bytes per pixel) to RGB888 Float to INT8
    ai_i8* in_data = (ai_i8*)ai_input[0].data;
    for(int i = 0; i < (112 * 112); i++) {
        uint16_t pixel = (cameraFrameBuffer[i*2] << 8) | cameraFrameBuffer[i*2 + 1];

        uint8_t r = (pixel & 0xF800) >> 8; // Extract and shift 5-bit Red
        uint8_t g = (pixel & 0x07E0) >> 3; // Extract and shift 6-bit Green
        uint8_t b = (pixel & 0x001F) << 3; // Extract and shift 5-bit Blue

        in_data[i*3 + 0] = (ai_i8)((((float)r / 127.5f) - 1.0f) * 127.0f);
        in_data[i*3 + 1] = (ai_i8)((((float)g / 127.5f) - 1.0f) * 127.0f);
        in_data[i*3 + 2] = (ai_i8)((((float)b / 127.5f) - 1.0f) * 127.0f);
    }

    printf("[AI] Running Inference...\r\n");
    ai_i32 n_batch = ai_network_run(network, &ai_input[0], &ai_output[0]);
    if (n_batch != 1) {
        printf("[AI] Run Failed!\r\n");
        return -1;
    }

    ai_i8* out_data = (ai_i8*)ai_output[0].data;
    float live_face[FACE_VECTOR_SIZE];
    for(int i = 0; i < FACE_VECTOR_SIZE; i++) {
        live_face[i] = ((float)out_data[i] - AI_OUT_ZP) * AI_OUT_SCALE;
    }

    int best_match_id = -1;
        float best_similarity = -999.0f;
        float auth_threshold = 0.95f; // Cosine similarity threshold (1.0 is perfect match)

        // Search the ENTIRE database (30 slots), not just the first 3
        for(int i = 0; i < 30; i++) {
            // Skip uninitialized users in the database
            if (baselineDB[i].bankID[0] == 0xFF || baselineDB[i].bankID[0] == '\0') continue;

            // Calculate Cosine Similarity
            float dot_product = 0.0f;
            float mag_live = 0.0f;
            float mag_db = 0.0f;

            for (int j = 0; j < FACE_VECTOR_SIZE; j++) {
                dot_product += live_face[j] * baselineDB[i].faceVector[j];
                mag_live += live_face[j] * live_face[j];
                mag_db += baselineDB[i].faceVector[j] * baselineDB[i].faceVector[j];
            }

            // Avoid division by zero
            if (mag_live == 0.0f || mag_db == 0.0f) continue;

            float similarity = dot_product / (sqrtf(mag_live) * sqrtf(mag_db));

            printf("[AI] Cosine Sim to Slot %d: %.3f\r\n", i, similarity);

            // We want the HIGHEST similarity, not the lowest distance
            if(similarity > best_similarity) {
                best_similarity = similarity;
                best_match_id = i;
            }
        }

        if(best_similarity > auth_threshold) {
            return best_match_id; // Success
        } else {
            return -1; // Fail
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
