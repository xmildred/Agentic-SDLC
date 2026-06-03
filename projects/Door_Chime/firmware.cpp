#include "stm32l0xx_hal.h" 
#include <stdbool.h>

// Pin Definitions based on bom_and_pinmap
#define DOOR_SENSOR_GPIO_PORT           GPIOA
#define DOOR_SENSOR_GPIO_PIN            GPIO_PIN_0

#define BUZZER_GPIO_PORT                GPIOA
#define BUZZER_GPIO_PIN                 GPIO_PIN_1

// Door states (assuming NO reed switch, pulled high internally)
// Door Closed: Reed switch open, PA0 pulled HIGH
// Door Open: Reed switch closed, PA0 pulled LOW (connected to GND)
#define DOOR_CLOSED                     GPIO_PIN_SET
#define DOOR_OPEN                       GPIO_PIN_RESET

// Function prototypes
static void MX_GPIO_Init(void);
static void SystemClock_Config(void);
void Error_Handler(void);

int main(void)
{
  // HAL initialization
  HAL_Init();

  // Configure the system clock
  SystemClock_Config();

  // Initialize all configured peripherals
  MX_GPIO_Init();

  bool previous_door_is_open = false; // Assume door is closed on boot
  bool current_door_is_open;

  while (1)
  {
    // Read current door sensor state
    // HAL_GPIO_ReadPin returns GPIO_PIN_RESET (0) or GPIO_PIN_SET (1)
    // If PIN_RESET, sensor is LOW, meaning door is OPEN
    if (HAL_GPIO_ReadPin(DOOR_SENSOR_GPIO_PORT, DOOR_SENSOR_GPIO_PIN) == DOOR_OPEN)
    {
      current_door_is_open = true;
    }
    else
    {
      current_door_is_open = false;
    }

    // Check for transition from closed to open
    if (!previous_door_is_open && current_door_is_open)
    {
      // Door just opened, activate buzzer
      HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_SET); // Buzzer ON

      // Keep buzzer active for 5 seconds
      HAL_Delay(5000); // Delay for 5000 milliseconds

      // Deactivate buzzer
      HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_RESET); // Buzzer OFF
    }

    // Update previous state for the next iteration
    previous_door_is_open = current_door_is_open;

    // Small delay to prevent excessive polling and allow the system to breathe
    // while still being "continuous" enough for a human-scale door opening.
    // This also provides a simple implicit debounce mechanism.
    HAL_Delay(50); // Poll every 50ms
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  // Configure the main internal regulator output voltage
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  // Initializes the RCC Oscillators according to the specified parameters
  // in the RCC_OscInitTypeDef structure.
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE; // No PLL for simplicity and low power
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  // Initializes the CPU, AHB and APB buses clocks
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI; // Use HSI as system clock
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) // Flash latency 0 for HSI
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

  // GPIO Ports Clock Enable
  __HAL_RCC_GPIOA_CLK_ENABLE();

  // Configure Door Sensor Pin (PA0) as Input with Pull-up
  GPIO_InitStruct.Pin = DOOR_SENSOR_GPIO_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP; // Internal pull-up as specified by Hardware Architect
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DOOR_SENSOR_GPIO_PORT, &GPIO_InitStruct);

  // Configure Buzzer Pin (PA1) as Output Push-Pull
  GPIO_InitStruct.Pin = BUZZER_GPIO_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; // Push-Pull as specified by Hardware Architect
  GPIO_InitStruct.Pull = GPIO_NOPULL; // No pull-up/down needed for an output
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // Low speed is sufficient for a buzzer
  HAL_GPIO_Init(BUZZER_GPIO_PORT, &GPIO_InitStruct);

  // Ensure buzzer is off initially for safety and power saving
  HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_RESET);
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  // User can add his own implementation to report the HAL error return state
  while (1)
  {
    // In a real application, this might blink an LED or log an error to a console.
    // For this simple application, the MCU will halt here indefinitely if an error occurs during initialization.
  }
}
