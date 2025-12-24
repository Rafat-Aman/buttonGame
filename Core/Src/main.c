/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Reflex Game Main Program
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "fonts.h"
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    STATE_IDLE,       // Waiting for players to press button to start
    STATE_WAIT_RAND,  // Screen blank, waiting for random time (2-5s)
    STATE_GAME_ACTIVE,// Green LED is ON, waiting for reaction
    STATE_SHOW_RESULT // Displaying winner
} GameState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
volatile GameState_t gameState = STATE_IDLE;
volatile uint32_t gameStartTime = 0;
volatile uint32_t reactionTime = 0;
volatile uint8_t winner = 0; // 0=None, 1=P1, 2=P2

uint32_t randomTargetTime = 0;
uint32_t waitStartTime = 0;
char msgBuffer[32]; // For creating strings for OLED
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void Beep(uint16_t duration_ms);
void ResetGame(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void Beep(uint16_t duration_ms)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_Delay(duration_ms);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
}

void ResetGame(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET); // P1 LED OFF
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET); // P2 LED OFF
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // Game LED OFF

    SSD1306_Clear();
    SSD1306_GotoXY(10, 10);
    SSD1306_Puts("ReflexGame", &Font_11x18, 1);
    SSD1306_GotoXY(10, 35);
    SSD1306_Puts("Press Btn to", &Font_7x10, 1);
    SSD1306_GotoXY(10, 45);
    SSD1306_Puts("Start Round", &Font_7x10, 1);
    SSD1306_UpdateScreen();

    gameState = STATE_IDLE;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_I2C1_Init();

  /* USER CODE BEGIN 2 */
  SSD1306_Init(); // Initialize OLED
  Beep(100);      // Boot sound
  ResetGame();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    // --- STATE MACHINE ---

    // 1. WAITING PHASE (Random countdown)
    if (gameState == STATE_WAIT_RAND)
    {
        // Check if random time has passed
        if (HAL_GetTick() - waitStartTime >= randomTargetTime)
        {
            // TIME IS UP! GO!
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); // Game LED ON
            gameStartTime = HAL_GetTick();
            gameState = STATE_GAME_ACTIVE;
        }
    }

    // 2. SHOW RESULT PHASE
    if (gameState == STATE_SHOW_RESULT)
    {
        SSD1306_Clear();

        if (winner == 1) {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET); // P1 LED
            SSD1306_GotoXY(10, 10);
            SSD1306_Puts("P1 WINS!", &Font_11x18, 1);
        } else if (winner == 2) {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET); // P2 LED
            SSD1306_GotoXY(10, 10);
            SSD1306_Puts("P2 WINS!", &Font_11x18, 1);
        }

        // Display Time
        if (reactionTime > 0) {
            sprintf(msgBuffer, "Time: %lu ms", reactionTime);
        } else {
            sprintf(msgBuffer, "FALSE START!");
            Beep(500); // Long beep for foul
        }

        SSD1306_GotoXY(10, 40);
        SSD1306_Puts(msgBuffer, &Font_7x10, 1);
        SSD1306_UpdateScreen();

        HAL_Delay(3000); // Show result for 3 seconds
        ResetGame();     // Go back to start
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA1 PA2 PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB1 PB10 */
  GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    uint32_t currentTick = HAL_GetTick();

    // === IDLE STATE: START THE GAME ===
    if (gameState == STATE_IDLE)
    {
        // Any button press starts the round (Fixed Typo Here)
        if (GPIO_Pin == GPIO_PIN_1 || GPIO_Pin == GPIO_PIN_10)
        {
            // Seed random number generator with current time
            srand(currentTick);

            // Generate random delay between 2000ms and 5000ms
            randomTargetTime = (rand() % 3000) + 2000;
            waitStartTime = currentTick;

            // Clear screen and indicate "Get Ready"
            SSD1306_Clear();
            SSD1306_GotoXY(20, 25);
            SSD1306_Puts("READY...", &Font_11x18, 1);
            SSD1306_UpdateScreen();

            gameState = STATE_WAIT_RAND;
        }
    }

    // === WAIT STATE: FALSE START PENALTY ===
    else if (gameState == STATE_WAIT_RAND)
    {
        if (GPIO_Pin == GPIO_PIN_1) winner = 2; // P1 pressed early, P2 wins
        else if (GPIO_Pin == GPIO_PIN_10) winner = 1; // P2 pressed early, P1 wins

        reactionTime = 0; // 0 indicates foul
        gameState = STATE_SHOW_RESULT;
    }

    // === ACTIVE STATE: VALID REACTION ===
    else if (gameState == STATE_GAME_ACTIVE)
    {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // Turn off Game LED
        reactionTime = currentTick - gameStartTime;

        if (GPIO_Pin == GPIO_PIN_1) winner = 1;
        else if (GPIO_Pin == GPIO_PIN_10) winner = 2;

        gameState = STATE_SHOW_RESULT;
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
