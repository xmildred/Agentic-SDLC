#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_spi_flash.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "esp_tls.h"
#include "esp_http_client.h"
#include "mbedtls/sha256.h"
#include "driver/gpio.h"
#include "driver/i2c.h"

// --- Configuration ---
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
#define CLOUD_API_ENDPOINT  "https://your.cloud.api/verify_pin" // Placeholder
#define CLOUD_API_AUTH_KEY  "YOUR_API_KEY" // Placeholder for authorization header

// Dummy Root CA Certificate (Replace with actual CA for your endpoint)
extern const char cloud_api_root_cert_pem_start[] asm("_binary_cloud_api_root_cert_pem_start");
extern const char cloud_api_root_cert_pem_end[]   asm("_binary_cloud_api_root_cert_pem_end");

// Keypad Pin Map
#define KEYPAD_ROW_PINS     {GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_4, GPIO_NUM_5}
#define KEYPAD_COL_PINS     {GPIO_NUM_18, GPIO_NUM_19, GPIO_NUM_23, GPIO_NUM_25}
#define NUM_ROWS            4
#define NUM_COLS            4
const char keypad_keys[NUM_ROWS][NUM_COLS] = {
    {'1', '2', '3', 'A'}, // Assuming A, B, C, D are not used for numeric PIN
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// Relay Pin
#define RELAY_GPIO          GPIO_NUM_26

// MPU6050 I2C
#define I2C_SDA_GPIO        GPIO_NUM_21
#define I2C_SCL_GPIO        GPIO_NUM_22
#define I2C_MASTER_FREQ_HZ  100000
#define MPU6050_SENSOR_ADDR 0x68
#define MPU6050_PWR_MGMT_1_REG 0x6B
#define MPU6050_ACCEL_XOUT_H_REG 0x3B
#define MPU6050_ACCEL_THRESHOLD 2000 // Simple threshold for tamper detection

// Enclosure Tamper Switch
#define TAMPER_SWITCH_GPIO  GPIO_NUM_34

// Other constants
#define PIN_LENGTH          4
#define MAX_PIN_BUFFER_LEN  16 // Allow for more than PIN_LENGTH for robustness + null terminator
#define HASH_LENGTH         32 // SHA-256 output is 32 bytes
#define DEBOUNCE_TIME_MS    50
#define KEYPAD_SCAN_INTERVAL_MS 20

static const char *TAG = "IOT_DOOR_LOCK";

// --- Global Variables ---
static bool wifi_connected = false;
static bool tamper_detected = false;
static SemaphoreHandle_t wifi_semaphore = NULL;

// --- Function Prototypes ---
void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
esp_err_t http_client_post_hashed_pin(const char *hashed_pin_hex);
void keypad_task(void *pvParameters);
void tamper_monitor_task(void *pvParameters);
void mpu6050_init(void);
bool mpu6050_read_accel(int16_t *accelX, int16_t *accelY, int16_t *accelZ);
void door_lock_control(bool lock_state);
void sha256_hash(const char *input, uint8_t *output_hash);
void hex_encode(const uint8_t *data, size_t len, char *output_buffer);

// --- Wi-Fi Event Handler ---
void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Wi-Fi disconnected. Retrying...");
        esp_wifi_connect();
        wifi_connected = false;
        xSemaphoreTake(wifi_semaphore, 0); // Clear semaphore if disconnected
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP address: " IPSTR, IP2STR(&event->ip_info.ip));
        wifi_connected = true;
        xSemaphoreGive(wifi_semaphore); // Signal that Wi-Fi is connected
    }
}

// --- SHA-256 Hashing ---
void sha256_hash(const char *input, uint8_t *output_hash) {
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    mbedtls_sha256_starts_ret(&ctx, 0); // 0 for SHA256, 1 for SHA224
    mbedtls_sha256_update_ret(&ctx, (const unsigned char *)input, strlen(input));
    mbedtls_sha256_finish_ret(&ctx, output_hash);
    mbedtls_sha256_free(&ctx);
}

// --- Hex Encode ---
void hex_encode(const uint8_t *data, size_t len, char *output_buffer) {
    for (size_t i = 0; i < len; i++) {
        sprintf(&output_buffer[i * 2], "%02x", data[i]);
    }
    output_buffer[len * 2] = '\0';
}

// --- HTTP Client for Cloud API ---
esp_err_t _http_event_handler(esp_http_client_event_t *evt) {
    switch(evt->event_id) {
        case HTTP_EVENT_ERROR:
            ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
            break;
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_CONNECTED");
            break;
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGD(TAG, "HTTP_EVENT_HEADER_SENT");
            break;
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
            break;
        case HTTP_EVENT_ON_DATA:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
            // If response is small, store it. For large responses, stream or process as needed.
            // For this example, we assume response is just a status.
            break;
        case HTTP_EVENT_ON_FINISH:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_FINISH");
            break;
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGD(TAG, "HTTP_EVENT_DISCONNECTED");
            break;
        case HTTP_EVENT_REDIRECT:
            ESP_LOGD(TAG, "HTTP_EVENT_REDIRECT");
            break;
    }
    return ESP_OK;
}

esp_err_t http_client_post_hashed_pin(const char *hashed_pin_hex) {
    if (!wifi_connected) {
        ESP_LOGW(TAG, "Wi-Fi not connected. Cannot send data to cloud.");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Attempting to POST hashed PIN to cloud endpoint.");

    esp_http_client_config_t config = {
        .url = CLOUD_API_ENDPOINT,
        .event_handler = _http_event_handler,
        .method = HTTP_METHOD_POST,
        .cert_pem = cloud_api_root_cert_pem_start, // Root CA for TLS
        .timeout_ms = 5000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return ESP_FAIL;
    }

    char post_data[256];
    snprintf(post_data, sizeof(post_data), "{\"hashedPin\":\"%s\"}", hashed_pin_hex);

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Authorization", CLOUD_API_AUTH_KEY); // Example for API key
    esp_http_client_set_post_field(client, post_data, strlen(post_data));

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP POST Status = %d, content_length = %lld",
                 status_code, esp_http_client_get_content_length(client));
        char response_buffer[128];
        int read_len = esp_http_client_read_response(client, response_buffer, sizeof(response_buffer) - 1);
        if (read_len > 0) {
            response_buffer[read_len] = '\0';
            ESP_LOGI(TAG, "Cloud Response: %s", response_buffer);
            // Parse response: e.g., check for "accessGranted": true
            if (strstr(response_buffer, "\"accessGranted\":true")) {
                ESP_LOGI(TAG, "Access granted by cloud!");
                door_lock_control(true); // Unlock door
                vTaskDelay(pdMS_TO_TICKS(5000)); // Keep unlocked for 5 seconds
                door_lock_control(false); // Lock door
                return ESP_OK;
            } else {
                ESP_LOGW(TAG, "Access denied by cloud or invalid response.");
                door_lock_control(false); // Ensure locked
            }
        }
    } else {
        ESP_LOGE(TAG, "HTTP POST request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return ESP_FAIL;
}

// --- Keypad Driver ---
static gpio_num_t row_pins[] = KEYPAD_ROW_PINS;
static gpio_num_t col_pins[] = KEYPAD_COL_PINS;

char read_keypad_key() {
    for (int r = 0; r < NUM_ROWS; r++) {
        // Set current row low, others high
        for (int i = 0; i < NUM_ROWS; i++) {
            gpio_set_level(row_pins[i], (i == r) ? 0 : 1);
        }
        vTaskDelay(pdMS_TO_TICKS(1)); // Allow voltage to settle

        for (int c = 0; c < NUM_COLS; c++) {
            if (gpio_get_level(col_pins[c]) == 0) { // Column is pulled low
                return keypad_keys[r][c];
            }
        }
    }
    return '\0'; // No key pressed
}

void keypad_task(void *pvParameters) {
    char pin_buffer[MAX_PIN_BUFFER_LEN];
    int pin_idx = 0;
    char last_key = '\0';
    TickType_t last_key_press_time = xTaskGetTickCount();

    // Configure row pins as output
    gpio_config_t io_conf_rows = {
        .pin_bit_mask = 0, // Will set later
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    for (int i = 0; i < NUM_ROWS; i++) {
        io_conf_rows.pin_bit_mask |= (1ULL << row_pins[i]);
    }
    gpio_config(&io_conf_rows);

    // Configure column pins as input with pull-up
    gpio_config_t io_conf_cols = {
        .pin_bit_mask = 0, // Will set later
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, // Internal pull-up as per BOM
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    for (int i = 0; i < NUM_COLS; i++) {
        io_conf_cols.pin_bit_mask |= (1ULL << col_pins[i]);
    }
    gpio_config(&io_conf_cols);

    // Initial state for rows (all high initially)
    for (int i = 0; i < NUM_ROWS; i++) {
        gpio_set_level(row_pins[i], 1);
    }

    ESP_LOGI(TAG, "Keypad task started.");
    while (1) {
        char key = read_keypad_key();
        if (key != '\0') {
            // Debounce
            if (key == last_key && (xTaskGetTickCount() - last_key_press_time) < pdMS_TO_TICKS(DEBOUNCE_TIME_MS)) {
                // Still same key, within debounce window, ignore
            } else if (key != last_key || (xTaskGetTickCount() - last_key_press_time) >= pdMS_TO_TICKS(DEBOUNCE_TIME_MS)) {
                // New key pressed, or same key after debounce time
                last_key = key;
                last_key_press_time = xTaskGetTickCount();

                if (key >= '0' && key <= '9' && pin_idx < PIN_LENGTH) {
                    pin_buffer[pin_idx++] = key;
                    ESP_LOGI(TAG, "PIN entry: %c (current length: %d)", key, pin_idx);
                } else if (key == '#' && pin_idx == PIN_LENGTH) {
                    pin_buffer[pin_idx] = '\0'; // Null terminate the PIN
                    ESP_LOGI(TAG, "PIN entered: %s", pin_buffer);

                    uint8_t hashed_pin_bytes[HASH_LENGTH];
                    char hashed_pin_hex[HASH_LENGTH * 2 + 1];

                    sha256_hash(pin_buffer, hashed_pin_bytes);
                    hex_encode(hashed_pin_bytes, HASH_LENGTH, hashed_pin_hex);
                    ESP_LOGI(TAG, "Hashed PIN (SHA-256): %s", hashed_pin_hex);

                    // Clear PIN buffer immediately after hashing for security
                    memset(pin_buffer, 0, sizeof(pin_buffer));
                    pin_idx = 0; // Reset PIN index

                    // Wait for Wi-Fi to be connected before sending
                    if (xSemaphoreTake(wifi_semaphore, portMAX_DELAY) == pdTRUE) {
                        http_client_post_hashed_pin(hashed_pin_hex);
                        xSemaphoreGive(wifi_semaphore); // Release semaphore after use
                    } else {
                        ESP_LOGE(TAG, "Failed to get Wi-Fi semaphore. Cloud communication skipped.");
                    }
                } else if (key == '*' || pin_idx >= PIN_LENGTH) { // Allow '*' to clear, or reset if PIN is too long
                    ESP_LOGW(TAG, "PIN entry reset. Invalid key or length. Current PIN: %.*s", pin_idx, pin_buffer);
                    memset(pin_buffer, 0, sizeof(pin_buffer));
                    pin_idx = 0;
                }
            }
        } else {
            // No key pressed, reset last_key to allow detecting new presses immediately
            last_key = '\0';
        }
        vTaskDelay(pdMS_TO_TICKS(KEYPAD_SCAN_INTERVAL_MS));
    }
}

// --- Relay Control ---
void door_lock_control(bool unlock) {
    gpio_set_level(RELAY_GPIO, unlock ? 1 : 0); // Assuming HIGH unlocks, LOW locks. Adjust as per relay module wiring.
    ESP_LOGI(TAG, "Door lock: %s", unlock ? "UNLOCKED" : "LOCKED");
}

// --- MPU6050 Driver ---
void mpu6050_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    i2c_param_config(I2C_NUM_0, &conf);
    i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);

    // Wake up MPU6050 (PWR_MGMT_1 register)
    uint8_t write_buf[] = {MPU6050_PWR_MGMT_1_REG, 0x00}; // Clear sleep bit
    esp_err_t ret = i2c_master_write_to_device(I2C_NUM_0, MPU6050_SENSOR_ADDR, write_buf, sizeof(write_buf), pdMS_TO_TICKS(1000));
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "MPU6050 initialized successfully.");
    } else {
        ESP_LOGE(TAG, "Failed to initialize MPU6050: %s", esp_err_to_name(ret));
    }
}

bool mpu6050_read_accel(int16_t *accelX, int16_t *accelY, int16_t *accelZ) {
    uint8_t data[6];
    esp_err_t ret = i2c_master_write_read_device(I2C_NUM_0, MPU6050_SENSOR_ADDR,
                                                  (uint8_t[]){MPU6050_ACCEL_XOUT_H_REG}, 1,
                                                  data, 6, pdMS_TO_TICKS(1000));
    if (ret == ESP_OK) {
        *accelX = (int16_t)(data[0] << 8 | data[1]);
        *accelY = (int16_t)(data[2] << 8 | data[3]);
        *accelZ = (int16_t)(data[4] << 8 | data[5]);
        return true;
    } else {
        ESP_LOGE(TAG, "Failed to read MPU6050 accel data: %s", esp_err_to_name(ret));
        return false;
    }
}

// --- Tamper Monitor Task ---
static void IRAM_ATTR tamper_switch_isr_handler(void* arg) {
    // Only detect rising edge if we want to trigger on switch being released after pressing
    // Or falling edge if we want to trigger immediately on press
    // Given 'internal pull-up, connect to GND when tampered', a falling edge means tamper.
    // If it's Normally Open and closes on tamper, it pulls low.
    // If Normally Closed and opens on tamper, it goes high (pull-up).
    // Let's assume 'connect to GND when tampered' means it goes LOW when tampered.
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    tamper_detected = true; // Set flag immediately, task will handle logic
    vTaskNotifyGiveFromISR(xTaskGetHandle("TamperMonitor"), &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

void tamper_monitor_task(void *pvParameters) {
    // Enclosure Tamper Switch setup
    gpio_config_t io_conf_tamper = {
        .pin_bit_mask = (1ULL << TAMPER_SWITCH_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, // Internal pull-up as per BOM
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE, // Trigger on falling edge (pulled to GND)
    };
    gpio_config(&io_conf_tamper);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(TAMPER_SWITCH_GPIO, tamper_switch_isr_handler, NULL);
    ESP_LOGI(TAG, "Enclosure tamper switch configured on GPIO%d.", TAMPER_SWITCH_GPIO);

    // MPU6050 setup
    mpu6050_init();
    ESP_LOGI(TAG, "MPU6050 initialized for movement detection.");

    int16_t accelX, accelY, accelZ;
    while (1) {
        // Check enclosure tamper switch via ISR flag
        if (tamper_detected) {
            ESP_LOGE(TAG, "!!! ENCLOSURE TAMPER DETECTED on GPIO%d !!!", TAMPER_SWITCH_GPIO);
            // Implement security measures: disable lock, send alert to cloud, flash LED, etc.
            door_lock_control(false); // Ensure lock is engaged
            // For now, just reset flag and wait for next detection
            tamper_detected = false; // Reset after processing. A more robust system might keep it true and require reset via cloud.
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY); // Wait for next ISR notification
        }

        // Check MPU6050 for movement
        if (mpu6050_read_accel(&accelX, &accelY, &accelZ)) {
            // Simple absolute sum of acceleration for motion detection
            int32_t total_accel = abs(accelX) + abs(accelY) + abs(accelZ);
            if (total_accel > MPU6050_ACCEL_THRESHOLD) {
                ESP_LOGW(TAG, "MPU6050 movement detected! Accel: X=%d, Y=%d, Z=%d", accelX, accelY, accelZ);
                // Trigger tamper action, e.g., send alert, disable lock
                door_lock_control(false); // Ensure lock is engaged
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000)); // Check MPU6050 every second
    }
}

// --- Main Application ---
void app_main(void) {
    // Initialize NVS (Non-Volatile Storage) for Wi-Fi credentials
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Create Wi-Fi semaphore
    wifi_semaphore = xSemaphoreCreateBinary();
    if (wifi_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create Wi-Fi semaphore");
        return;
    }

    // Initialize TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // Register Wi-Fi event handler
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    // Wi-Fi Configuration
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi initialization complete. Connecting...");

    // Configure Relay GPIO
    gpio_reset_pin(RELAY_GPIO);
    gpio_set_direction(RELAY_GPIO, GPIO_MODE_OUTPUT);
    door_lock_control(false); // Ensure door is locked initially

    // Create FreeRTOS tasks
    xTaskCreate(keypad_task, "KeypadTask", 4096, NULL, 5, NULL);
    xTaskCreate(tamper_monitor_task, "TamperMonitor", 4096, NULL, 6, NULL); // Higher priority for tamper detection
}
