/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Task 5 - FPU Impact Testing (STM32F4 ONLY)
  ******************************************************************************
  * Test float vs double with FPU enabled/disabled
  * Modify Makefile: FPU = -mfpu=fpv4-sp-d16 (enabled) or FPU = (disabled)
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include <stdint.h>

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define MAX_ITER        100    // Fixed for Task 5
#define TEST_WIDTH      256    // Single size for consistent testing
#define TEST_HEIGHT     256

/* Test modes */
#define TEST_FLOAT      1
#define TEST_DOUBLE     2
#define CURRENT_TEST    TEST_FLOAT  // Changing this to switch between float/double

/* LEDs */
#define LED_START       GPIO_PIN_0
#define LED_END         GPIO_PIN_1
#define LED_PORT        GPIOB

/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

// Results for comparison
static volatile uint32_t exec_time_ms = 0;
static volatile uint64_t checksum_result = 0;
static volatile uint32_t binary_size = 0;  // Check this in IDE or with 'size' command

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

uint64_t mandelbrot_float(int width, int height, int max_iterations);
uint64_t mandelbrot_double(int width, int height, int max_iterations);

/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* USER CODE BEGIN 2 */
  
  while (1) {
    // Visual indicator - processing start
    HAL_GPIO_WritePin(LED_PORT, LED_START, GPIO_PIN_SET);
    
    const uint32_t start_time = HAL_GetTick();
    
    // Run the test based on CURRENT_TEST setting
    #if (CURRENT_TEST == TEST_FLOAT)
      checksum_result = mandelbrot_float(TEST_WIDTH, TEST_HEIGHT, MAX_ITER);
    #elif (CURRENT_TEST == TEST_DOUBLE) 
      checksum_result = mandelbrot_double(TEST_WIDTH, TEST_HEIGHT, MAX_ITER);
    #endif
    
    exec_time_ms = HAL_GetTick() - start_time;
    
    // Visual indicator - processing end
    HAL_GPIO_WritePin(LED_PORT, LED_START, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_PORT, LED_END, GPIO_PIN_SET);
    
    // Keep results visible for 3 seconds
    HAL_Delay(3000);
    HAL_GPIO_WritePin(LED_PORT, LED_END, GPIO_PIN_RESET);
    HAL_Delay(1000);
    
    // Check variables in debugger/Live Expressions:
    // - exec_time_ms (execution time)
    // - checksum_result (for accuracy comparison)
  }
  /* USER CODE END 2 */
}

/* USER CODE BEGIN 4 */

/**
 * @brief Mandelbrot calculation using float precision
 * @note Test this with FPU enabled vs disabled
 */
uint64_t mandelbrot_float(int width, int height, int max_iterations)
{
  const float ESC = 4.0f;
  uint64_t sum = 0;

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      // Map pixel to complex plane
      const float cr = ((float)x * 3.5f) / (float)width  - 2.5f;
      const float ci = ((float)y * 2.0f) / (float)height - 1.0f;

      float zr = 0.0f, zi = 0.0f;
      int iter = 0;

      // Mandelbrot iteration
      while (iter < max_iterations) {
        const float zr2 = zr * zr;
        const float zi2 = zi * zi;
        
        if (zr2 + zi2 > ESC) break;

        const float temp = zr2 - zi2 + cr;
        zi = 2.0f * zr * zi + ci;
        zr = temp;
        ++iter;
      }
      sum += (uint64_t)iter;
    }
  }
  return sum;
}

/**
 * @brief Mandelbrot calculation using double precision  
 * @note Test this with FPU enabled vs disabled
 */
uint64_t mandelbrot_double(int width, int height, int max_iterations)
{
  const double ESC = 4.0;
  uint64_t sum = 0;

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      // Map pixel to complex plane
      const double cr = ((double)x * 3.5) / (double)width  - 2.5;
      const double ci = ((double)y * 2.0) / (double)height - 1.0;

      double zr = 0.0, zi = 0.0;
      int iter = 0;

      // Mandelbrot iteration
      while (iter < max_iterations) {
        const double zr2 = zr * zr;
        const double zi2 = zi * zi;
        
        if (zr2 + zi2 > ESC) break;

        const double temp = zr2 - zi2 + cr;
        zi = 2.0 * zr * zi + ci;
        zr = temp;
        ++iter;
      }
      sum += (uint64_t)iter;
    }
  }
  return sum;
}

/* USER CODE END 4 */

/**
 * @brief System Clock Configuration - 168MHz for STM32F4
 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief GPIO Initialization Function
 */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(LED_PORT, LED_START | LED_END, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = LED_START | LED_END;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) { }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file; (void)line;
}
#endif