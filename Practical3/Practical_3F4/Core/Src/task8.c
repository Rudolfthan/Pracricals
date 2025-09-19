/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Task 8 - Power Measurement Analysis (STM32F4)
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include <stdio.h>
#include <stdint.h>

/* Private variables ---------------------------------------------------------*/
static const uint32_t kMaxIter = 100u;
static const uint16_t kWidth = 128;
static const uint16_t kHeight = 128;

/* Live Expressions for power measurement */
volatile double g_estimated_power_f4_mw = 0.0;
volatile double g_energy_consumption_f4_mj = 0.0;
volatile uint32_t g_power_measurement_cycles_f4 = 0u;

/* Function prototypes -------------------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

static uint32_t generate_mandelbrot_checksum_double(uint16_t width, uint16_t height, uint32_t max_iter);
static void dwt_cycle_counter_init(void);
static inline uint32_t dwt_get_cycles(void);

static void analyze_power_consumption_f4(void);
static double estimate_power_consumption_f4(uint32_t cycles);
static void extrapolate_power_consumption_f4(void);

int __io_putchar(int ch);

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  dwt_cycle_counter_init();

  printf("\r\nEEE3096S Practical 3 - Task 8: Power Measurement\r\n");
  printf("SYSCLK: %lu Hz\r\n", SystemCoreClock);

  while (1)
  {
    /* Turn LED0 ON as indicator */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);

    /* Run power analysis */
    analyze_power_consumption_f4();
    extrapolate_power_consumption_f4();

    /* LED1 ON for 2 seconds */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
    HAL_Delay(2000);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_RESET);

    HAL_Delay(3000); // wait before next run
  }
}

/* ---------------- Mandelbrot (Double Precision) ---------------- */
static uint32_t generate_mandelbrot_checksum_double(uint16_t width, uint16_t height, uint32_t max_iter)
{
  uint32_t mandelbrot_sum = 0u;
  for (uint16_t y = 0; y < height; ++y)
  {
    double y0 = ((double)y / (double)height) * 2.0 - 1.0;
    for (uint16_t x = 0; x < width; ++x)
    {
      double x0 = ((double)x / (double)width) * 3.5 - 2.5;
      double xi = 0.0, yi = 0.0;
      uint32_t iteration = 0u;
      while (iteration < max_iter && (xi*xi + yi*yi) <= 4.0)
      {
        double tmp = xi*xi - yi*yi + x0;
        yi = 2.0*xi*yi + y0;
        xi = tmp;
        ++iteration;
      }
      mandelbrot_sum += iteration;
    }
  }
  return mandelbrot_sum;
}

/* ---------------- Cycle Counter Utilities ---------------- */
static void dwt_cycle_counter_init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
#ifdef DWT_LAR
  DWT->LAR = 0xC5ACCE55;  // Unlock if needed
#endif
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline uint32_t dwt_get_cycles(void)
{
  return DWT->CYCCNT;
}

/* ---------------- Power Measurement ---------------- */
static void analyze_power_consumption_f4(void)
{
  printf("\r\n=== Task 8: Power Measurement Analysis - STM32F4 ===\r\n");

  DWT->CYCCNT = 0;
  uint32_t start_cycles = dwt_get_cycles();

  uint32_t checksum = generate_mandelbrot_checksum_double(kWidth, kHeight, kMaxIter);

  uint32_t end_cycles = dwt_get_cycles();
  uint32_t calculation_cycles = end_cycles - start_cycles;

  double calculation_time_s = (double)calculation_cycles / (double)SystemCoreClock;
  double estimated_power_mw = estimate_power_consumption_f4(calculation_cycles);
  double energy_consumption_mj = estimated_power_mw * calculation_time_s;

  g_estimated_power_f4_mw = estimated_power_mw;
  g_energy_consumption_f4_mj = energy_consumption_mj;
  g_power_measurement_cycles_f4 = calculation_cycles;

  printf("- Cycles: %lu\r\n", (unsigned long)calculation_cycles);
  printf("- Time: %.6f seconds\r\n", calculation_time_s);
  printf("- Power: %.2f mW\r\n", estimated_power_mw);
  printf("- Energy: %.6f mJ\r\n", energy_consumption_mj);
  printf("- Checksum: %lu\r\n", (unsigned long)checksum);
}

static double estimate_power_consumption_f4(uint32_t cycles)
{
  /* Approximate from STM32F4 datasheet (typical ~120 mW @ 180 MHz) */
  double base_power_mw = 120.0;
  return base_power_mw;
}

static void extrapolate_power_consumption_f4(void)
{
  static const uint16_t resolutions[5] = {128, 160, 192, 224, 256};
  static const char* names[5] = {"128x128", "160x160", "192x192", "224x224", "256x256"};

  printf("\r\nResolution scaling (100 iterations):\r\n");
  for (int i = 0; i < 5; ++i)
  {
    double scale_factor = (double)(resolutions[i] * resolutions[i]) / (128.0 * 128.0);
    double est_power = g_estimated_power_f4_mw * scale_factor;
    double est_energy = g_energy_consumption_f4_mj * scale_factor;
    printf("%s: %.1f mW, %.3f mJ\r\n", names[i], est_power, est_energy);
  }
}

/* ---------------- Retarget printf to SWV ---------------- */
int __io_putchar(int ch)
{
  if ((ITM->TCR & ITM_TCR_ITMENA_Msk) && (CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk))
  {
    while (ITM->PORT[0].u32 == 0) { __NOP(); }
    ITM->PORT[0].u8 = (uint8_t)ch;
  }
  return ch;
}

/* ---------------- System/Peripherals Init ---------------- */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 15;
  RCC_OscInitStruct.PLL.PLLN = 144;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) { Error_Handler(); }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK) { Error_Handler(); }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}
