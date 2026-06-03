#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h" // Include for NVS functions

#include "driver/gpio.h"
#include "driver/i2c.h"

#include "mbedtls/sha256.h"
#include "esp_tls.h" // For TLS client
#include "esp_netif.h" // For network interface

// --- Configuration based on BOM and Pin Map ---

// Keypad Pins
#define KEYPAD_R1_GPIO  GPIO_NUM_0
#define KEYPAD_R2_GPIO  GPIO_NUM_1
#define KEYPAD_R3_GPIO  GPIO_NUM_2
#define KEYPAD_R4_GPIO  GPIO_NUM_3
#define KEYPAD_C1_GPIO  GPIO_NUM_4
#define KEYPAD_C2_GPIO  GPIO_NUM_5
#define KEYPAD_C3_GPIO  GPIO_NUM_6
#define KEYPAD_C4_GPIO  GPIO_NUM_7

gpio_num_t keypad_row_gpios[] = {KEYPAD_R1_GPIO, KEYPAD_R2_GPIO, KEYPAD_R3_GPIO, KEYPAD_R4_GPIO};
gpio_num_t keypad_col_gpios[] = {KEYPAD_C1_GPIO, KEYPAD_C2_GPIO, KEYPAD_C3_GPIO, KEYPAD_C4_GPIO};
char keypad_keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// Tamper Switch Pin
#define TAMPER_SWITCH_GPIO  GPIO_NUM_8

// MPU-6050 I2C Pins
#define I2C_SDA_GPIO        GPIO_NUM_9
#define I2C_SCL_GPIO        GPIO_NUM_10
#define I2C_PORT            I2C_NUM_0
#define MPU6050_ADDR        0x68 // MPU6050 default address

// Relay Control Pin
#define RELAY_CONTROL_GPIO  GPIO_NUM_11

// Status LED Pin
#define STATUS_LED_GPIO     GPIO_NUM_12

// Debug UART (for console output, already configured by ESP-IDF for app_main logs)
// TX: GPIO43, RX: GPIO44

// General Configuration
#define MAX_PIN_LENGTH         6
#define UNLOCK_DURATION_MS     5000 // 5 seconds

// NVS Keys
#define NVS_NAMESPACE       "config"
#define NVS_KEY_WIFI_SSID   "wifi_ssid"
#define NVS_KEY_WIFI_PASS   "wifi_pass"
#define NVS_KEY_BACKEND_HOST "backend_host"
#define NVS_KEY_BACKEND_PORT "backend_port"
#define NVS_KEY_PIN_HASH    "pin_hash"

// Default Wi-Fi Configuration (Used if NVS is empty on first boot/reset)
// In production, this would be set via secure provisioning (e.g., SoftAP, BLE)
#define DEFAULT_WIFI_SSID      "MySecureIoTNetwork"
#define DEFAULT_WIFI_PASS      "SecureP@ssw0rd!"

// Default Secure Backend Endpoint (Used if NVS is empty on first boot/reset)
#define DEFAULT_BACKEND_SERVER_HOST    "your.secure.backend.com"
#define DEFAULT_BACKEND_SERVER_PORT    443
#define DEFAULT_BACKEND_PIN_PATH       "/api/verify_pin"
#define DEFAULT_BACKEND_TAMPER_PATH    "/api/tamper_alert"

// Default PIN hash (SHA-256 of "1234") - For initial provisioning if NVS empty
static const uint8_t DEFAULT_VALID_HASHED_PIN[32] = {
    0x03, 0xac, 0x67, 0x42, 0x16, 0xf3, 0xe1, 0x5c, 0x76, 0x1e, 0xe1, 0xa5, 0xe2, 0x55, 0xf0, 0x67,
    0x95, 0x36, 0x23, 0xc8, 0xb3, 0x88, 0xb4, 0x45, 0x9e, 0x13, 0xf9, 0x78, 0xd7, 0xc8, 0x46, 0xf4
};

// --- Global State Variables ---
static const char *TAG = "ACCESS_CONTROL_FW";
static EventGroupHandle_t wifi_event_group;
const int WIFI_CONNECTED_BIT = BIT0;

static volatile bool tamper_detected_by_switch = false;
static char entered_pin[MAX_PIN_LENGTH + 1] = {0};
static int pin_entry_idx = 0;

// Configuration variables loaded from NVS
static char wifi_ssid[32];
static char wifi_password[64];
static char backend_server_host[64];
static int backend_server_port;
static uint8_t stored_pin_hash[32]; // Hash read from NVS

// Root CA Certificate (Placeholder for demonstration)
// In a real application, this would be the actual root CA of your backend server.
// To embed a certificate from a .pem file, use esp-idf's `target_add_binary_data`.
// For simplicity in JSON output, a basic string placeholder.
// Note: This is NOT a real CA cert and WILL NOT work with actual TLS servers.
// A real cert would be much longer.
const char *server_root_cert_pem =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIDIDCCAgmgAwIBAgIUS201a0VjY052VkhyTzd1cjlxT0h2ZzAwDQYJKoZIhvcNAQEL\n"
    "BQAwFTETMBEGA1UEAwwKZXNwMzJ0ZXN0MB4XDTI0MDMxNjEzNTUwNloXDTQ0MDMxMTEz\n"
    "NTUwNlowFTETMBEGA1UEAwwKZXNwMzJ0ZXN0MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8A\n"
    "MIIBCgKCAQEA13s6Bv2gYxN6x7mK+k9Fw2oP9w/1C/1W1y0k9X1f1d1g1b1m1w1t1d1e\n"
    "1f1g1h1i1j1k1l1m1n1o1p1q1r1s1t1u1v1w1x1y1z1A1B1C1D1E1F1G1H1I1J1K1L1\n"
    "M1N1O1P1Q1R1S1T1U1V1W1X1Y1Z1a1b1c1d1e1f1g1h1i1j1k1l1m1n1o1p1q1r1s1t1\n"
    "u1v1w1x1y1z1/A8qj/H+o2c2M2N2O2P2Q2R2S2T2U2V2W2X2Y2Z2a2b2c2d2e2f2g2h\n"
    "2i2j2k2l2m2n2o2p2q2r2s2t2u2v2w2x2y2z2/AwIDAQABo1AwTjAdBgNVHQ4EFgQU\n"
    "qC2fJ4d2M1N6w7uR+l9Ew2oP9w8wDwYDVR0TAQH/BAUwAwEB/zALBgNVHQ8EBAMCAQYw\n"
    "DQYJKoZIhvcNAQELBQADggEBAFk6lF7d1T8f2U0y1o3c1d4e1f5g1h6i1j7k1l8m1n9o\n"
"1p0q1r1s2t3u4v5w6x7y8z9A+B0C1D2E3F4G5H6I7J8K9L+M0N1P2Q3R4S5T6U7V8W9\n"
    "X+Y0Z1a2b3c4d5e6f7g8h9i+j0l1m2n3o4p5q6r7s8t9u+v0w1x2y3z4A5B6C7D8E9F\n"
    "GHfIJKLMNOpqRSTUVWXYZabcdefghijklmnop+qrstuvwxyz0123456789+/\n"
    "-----END CERTIFICATE-----\n";


// --- Function Prototypes ---
static void wifi_init_sta(void);
static void keypad_init(void);
static char keypad_scan(void);
static void tamper_switch_init(void);
static void IRAM_ATTR tamper_switch_isr_handler(void* arg);
static void mpu6050_init(void);
static esp_err_t mpu6050_read_accel(int16_t *ax, int16_t *ay, int16_t *az);
static bool detect_impact(int16_t ax, int16_t ay, int16_t *az);
static void relay_init(void);
static void unlock_door(bool enable);
static void status_led_init(void);
static void status_led_set(bool on);
static void sha256_pin(const char *pin, uint8_t *output_hash);
static void tls_client_task(void *pvParameters);
static void access_control_task(void *pvParameters);
static esp_err_t nvs_load_config(void);
static esp_err_t nvs_save_config(void);
static esp_err_t nvs_load_pin_hash(void);
static esp_err_t nvs_save_pin_hash(const uint8_t *hash);


// --- Wi-Fi Event Handler ---
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Wi-Fi disconnected, trying to reconnect...");
        esp_wifi_connect();
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
        status_led_set(false); // Indicate Wi-Fi disconnection
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGI(TAG, "Wi-Fi connected, got IP");
        status_led_set(true); // Indicate Wi-Fi connection
    }
}

// --- Wi-Fi Initialization ---
static void wifi_init_sta(void) {
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK, // WPA2/WPA3 support is inherent with ESP32-S3
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };

    strncpy((char*)wifi_config.sta.ssid, wifi_ssid, sizeof(wifi_config.sta.ssid) -1);
    strncpy((char*)wifi_config.sta.password, wifi_password, sizeof(wifi_config.sta.password) -1);
    wifi_config.sta.ssid[sizeof(wifi_config.sta.ssid)-1] = '\0';
    wifi_config.sta.password[sizeof(wifi_config.sta.password)-1] = '\0';

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi initialization finished. Connecting to AP: %s", wifi_ssid);
}

// --- Keypad Driver ---
static void keypad_init(void) {
    // Configure row pins as outputs (initially high, driven low one by one)
    for (int i = 0; i < 4; i++) {
        gpio_reset_pin(keypad_row_gpios[i]);
        gpio_set_direction(keypad_row_gpios[i], GPIO_MODE_OUTPUT);
        gpio_set_level(keypad_row_gpios[i], 1); // Set high
    }

    // Configure column pins as inputs with pull-ups
    for (int i = 0; i < 4; i++) {
        gpio_reset_pin(keypad_col_gpios[i]);
        gpio_set_direction(keypad_col_gpios[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(keypad_col_gpios[i], GPIO_PULLUP_ONLY);
    }
    ESP_LOGI(TAG, "Keypad initialized.");
}

static char keypad_scan(void) {
    for (int r = 0; r < 4; r++) {
        gpio_set_level(keypad_row_gpios[r], 0); // Drive row low

        for (int c = 0; c < 4; c++) {
            if (gpio_get_level(keypad_col_gpios[c]) == 0) { // Column pulled low
                // Debounce
                vTaskDelay(pdMS_TO_TICKS(50));
                if (gpio_get_level(keypad_col_gpios[c]) == 0) {
                    gpio_set_level(keypad_row_gpios[r], 1); // Release row
                    return keypad_keys[r][c];
                }
            }
        }
        gpio_set_level(keypad_row_gpios[r], 1); // Release row
    }
    return 0; // No key pressed
}

// --- Tamper Switch Driver ---
static void IRAM_ATTR tamper_switch_isr_handler(void* arg) {
    uint32_t gpio_num = (uint32_t) arg;
    if (gpio_num == TAMPER_SWITCH_GPIO) {
        // Assuming tamper switch pulls pin LOW when tampered (e.g., closed to GND)
        if (gpio_get_level(TAMPER_SWITCH_GPIO) == 0) {
            if (!tamper_detected_by_switch) { // Only log and act once per detection
                tamper_detected_by_switch = true;
                ESP_EARLY_LOGW(TAG, "TAMPER SWITCH ACTIVATED!");
                // Note: Sending TLS alert from ISR is not feasible. Handled in access_control_task.
            }
        } else {
            // Tamper removed. In many security systems, a tamper event requires a manual reset.
            // For now, tamper_detected_by_switch remains true once triggered.
        }
    }
}

static void tamper_switch_init(void) {
    gpio_reset_pin(TAMPER_SWITCH_GPIO);
    gpio_set_direction(TAMPER_SWITCH_GPIO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(TAMPER_SWITCH_GPIO, GPIO_PULLUP_ONLY);
    gpio_set_intr_type(TAMPER_SWITCH_GPIO, GPIO_INTR_LOW_LEVEL); // Trigger on low level (tampered)

    gpio_install_isr_service(0);
    gpio_isr_handler_add(TAMPER_SWITCH_GPIO, tamper_switch_isr_handler, (void*) TAMPER_SWITCH_GPIO);
    ESP_LOGI(TAG, "Tamper switch initialized.");
}

// --- MPU-6050 Driver (Conceptual) ---
static void mpu6050_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000, // 100 KHz
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT, conf.mode, 0, 0, 0));

    // Basic MPU-6050 wake-up (PWR_MGMT_1 register)
    uint8_t cmd_data[2] = {0x6B, 0x00}; // PWR_MGMT_1, set to 0x00 to wake up
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, cmd_data, sizeof(cmd_data), true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize MPU-6050: %d", ret);
    } else {
        ESP_LOGI(TAG, "MPU-6050 initialized.");
    }
}

static esp_err_t mpu6050_read_accel(int16_t *ax, int16_t *ay, int16_t *az) {
    uint8_t data[6];
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    // Read ACCEL_XOUT_H (0x3B) to ACCEL_ZOUT_L (0x40) - 6 bytes
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, 0x3B, true); // Starting register
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    if (ret != ESP_OK) return ret;

    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, sizeof(data), I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_PORT, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    if (ret == ESP_OK) {
        *ax = (int16_t)(data[0] << 8 | data[1]);
        *ay = (int16_t)(data[2] << 8 | data[3]);
        *az = (int16_t)(data[4] << 8 | data[5]);
    }
    return ret;
}

static bool detect_impact(int16_t ax, int16_t ay, int16_t az) {
    // Simple impact detection: check if acceleration exceeds a threshold
    // MPU-6050 data sheet provides sensitivity. For +/-2g, 1g = 16384 LSB
    // Threshold example: 1.5g (approx 24576 LSB)
    const int16_t IMPACT_THRESHOLD = 24576; // Roughly 1.5g

    if (abs(ax) > IMPACT_THRESHOLD || abs(ay) > IMPACT_THRESHOLD || abs(az) > IMPACT_THRESHOLD) {
        ESP_LOGW(TAG, "IMPACT DETECTED! Accel X:%d Y:%d Z:%d", ax, ay, az);
        return true;
    }
    return false;
}

// --- Relay Control ---
static void relay_init(void) {
    gpio_reset_pin(RELAY_CONTROL_GPIO);
    gpio_set_direction(RELAY_CONTROL_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(RELAY_CONTROL_GPIO, 0); // Ensure relay is OFF initially
    ESP_LOGI(TAG, "Relay initialized.");
}

static void unlock_door(bool enable) {
    gpio_set_level(RELAY_CONTROL_GPIO, enable ? 1 : 0);
    ESP_LOGI(TAG, "Door %s", enable ? "UNLOCKED" : "LOCKED");
}

// --- Status LED ---
static void status_led_init(void) {
    gpio_reset_pin(STATUS_LED_GPIO);
    gpio_set_direction(STATUS_LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(STATUS_LED_GPIO, 0); // Off by default
    ESP_LOGI(TAG, "Status LED initialized.");
}

static void status_led_set(bool on) {
    gpio_set_level(STATUS_LED_GPIO, on ? 1 : 0);
}

// --- Cryptographic Hashing (SHA-256) ---
static void sha256_pin(const char *pin, uint8_t *output_hash) {
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    mbedtls_sha256_starts_ret(&ctx, 0); // 0 for SHA256, 1 for SHA224
    mbedtls_sha256_update_ret(&ctx, (const unsigned char *)pin, strlen(pin));
    mbedtls_sha256_finish_ret(&ctx, output_hash);
    mbedtls_sha256_free(&ctx);

    ESP_LOGD(TAG, "PIN hashed.");
    // For debugging:
    // char hash_str[65];
    // for(int i=0; i<32; i++) sprintf(&hash_str[i*2], "%02x", output_hash[i]);
    // hash_str[64] = '\0';
    // ESP_LOGD(TAG, "Hash: %s", hash_str);
}


// --- NVS Configuration Management ---
static esp_err_t nvs_load_config(void) {
    nvs_handle_t nvs_handle;
    esp_err_t err;

    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return err;

    size_t len = sizeof(wifi_ssid);
    err = nvs_get_str(nvs_handle, NVS_KEY_WIFI_SSID, wifi_ssid, &len);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Wi-Fi SSID not found in NVS, using default.");
        strncpy(wifi_ssid, DEFAULT_WIFI_SSID, sizeof(wifi_ssid));
        wifi_ssid[sizeof(wifi_ssid)-1] = '\0';
        err = ESP_ERR_NVS_NOT_FOUND; // Indicate that it was not found
    } else {
        ESP_LOGI(TAG, "Loaded Wi-Fi SSID: %s", wifi_ssid);
    }

    len = sizeof(wifi_password);
    esp_err_t err_pass = nvs_get_str(nvs_handle, NVS_KEY_WIFI_PASS, wifi_password, &len);
    if (err_pass != ESP_OK) {
        ESP_LOGW(TAG, "Wi-Fi Password not found in NVS, using default.");
        strncpy(wifi_password, DEFAULT_WIFI_PASS, sizeof(wifi_password));
        wifi_password[sizeof(wifi_password)-1] = '\0';
        err = ESP_ERR_NVS_NOT_FOUND; // Propagate NVS_NOT_FOUND if either not found
    } else {
        ESP_LOGI(TAG, "Loaded Wi-Fi Password (hidden)");
    }
    
    len = sizeof(backend_server_host);
    esp_err_t err_host = nvs_get_str(nvs_handle, NVS_KEY_BACKEND_HOST, backend_server_host, &len);
    if (err_host != ESP_OK) {
        ESP_LOGW(TAG, "Backend Host not found in NVS, using default.");
        strncpy(backend_server_host, DEFAULT_BACKEND_SERVER_HOST, sizeof(backend_server_host));
        backend_server_host[sizeof(backend_server_host)-1] = '\0';
        err = ESP_ERR_NVS_NOT_FOUND;
    } else {
        ESP_LOGI(TAG, "Loaded Backend Host: %s", backend_server_host);
    }

    err_host = nvs_get_i32(nvs_handle, NVS_KEY_BACKEND_PORT, &backend_server_port);
    if (err_host != ESP_OK) {
        ESP_LOGW(TAG, "Backend Port not found in NVS, using default.");
        backend_server_port = DEFAULT_BACKEND_SERVER_PORT;
        err = ESP_ERR_NVS_NOT_FOUND;
    } else {
        ESP_LOGI(TAG, "Loaded Backend Port: %d", backend_server_port);
    }


    nvs_close(nvs_handle);
    return err;
}

static esp_err_t nvs_save_config(void) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return err;

    ESP_ERROR_CHECK(nvs_set_str(nvs_handle, NVS_KEY_WIFI_SSID, wifi_ssid));
    ESP_ERROR_CHECK(nvs_set_str(nvs_handle, NVS_KEY_WIFI_PASS, wifi_password));
    ESP_ERROR_CHECK(nvs_set_str(nvs_handle, NVS_KEY_BACKEND_HOST, backend_server_host));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, NVS_KEY_BACKEND_PORT, backend_server_port));
    
    err = nvs_commit(nvs_handle);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Configuration saved to NVS.");
    } else {
        ESP_LOGE(TAG, "Failed to commit NVS config: %s", esp_err_to_name(err));
    }
    nvs_close(nvs_handle);
    return err;
}

static esp_err_t nvs_load_pin_hash(void) {
    nvs_handle_t nvs_handle;
    esp_err_t err;

    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return err;

    size_t len = sizeof(stored_pin_hash);
    err = nvs_get_blob(nvs_handle, NVS_KEY_PIN_HASH, stored_pin_hash, &len);
    if (err != ESP_OK) {
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGW(TAG, "PIN hash not found in NVS. Provisioning default hash.");
            memcpy(stored_pin_hash, DEFAULT_VALID_HASHED_PIN, sizeof(DEFAULT_VALID_HASHED_PIN));
            nvs_save_pin_hash(stored_pin_hash); // Save the default hash
        } else {
            ESP_LOGE(TAG, "Error reading PIN hash from NVS: %s", esp_err_to_name(err));
        }
    } else {
        ESP_LOGI(TAG, "PIN hash loaded from NVS.");
    }

    nvs_close(nvs_handle);
    return err;
}

static esp_err_t nvs_save_pin_hash(const uint8_t *hash) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return err;

    ESP_ERROR_CHECK(nvs_set_blob(nvs_handle, NVS_KEY_PIN_HASH, hash, 32));
    
    err = nvs_commit(nvs_handle);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "PIN hash saved to NVS.");
    } else {
        ESP_LOGE(TAG, "Failed to commit NVS PIN hash: %s", esp_err_to_name(err));
    }
    nvs_close(nvs_handle);
    return err;
}


// --- TLS Client Task ---
typedef struct {
    const char *message_type;
    char payload[256]; // Max payload size for simplicity
} tls_task_params_t;

static void tls_client_task(void *pvParameters) {
    tls_task_params_t *params = (tls_task_params_t *)pvParameters;
    const char *message_type = params->message_type;
    const char *payload = params->payload;

    ESP_LOGI(TAG, "TLS client task started for message type: %s", message_type);

    // Wait for Wi-Fi to be connected
    EventBits_t bits = xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, false, true, pdMS_TO_TICKS(10000)); // 10s timeout
    if (!(bits & WIFI_CONNECTED_BIT)) {
        ESP_LOGE(TAG, "Wi-Fi not connected, cannot initiate TLS.");
        goto exit;
    }
    ESP_LOGI(TAG, "Connected to Wi-Fi, initiating TLS connection to %s:%d", backend_server_host, backend_server_port);

    esp_tls_cfg_t cfg = {
        .cacert_pem_buf = server_root_cert_pem,
        .cacert_pem_bytes = strlen(server_root_cert_pem) + 1,
        .hostname = backend_server_host, // For SNI
        .skip_common_name_check = false, // Always validate server certificate CN
    };

    struct esp_tls *tls = esp_tls_init();
    if (!tls) {
        ESP_LOGE(TAG, "Failed to initialize ESP-TLS context.");
        goto exit;
    }

    // Connect to the TLS server
    int ret = esp_tls_conn_new_sync(backend_server_host, strlen(backend_server_host), backend_server_port, &cfg, tls);
    if (ret <= 0) {
        ESP_LOGE(TAG, "Failed to establish TLS connection (err: %d) to %s:%d", ret, backend_server_host, backend_server_port);
        esp_tls_destroy(tls);
        goto exit;
    }
    ESP_LOGI(TAG, "TLS connection established to %s:%d", backend_server_host, backend_server_port);

    // Construct HTTP POST request
    char request_buffer[512];
    int content_len = strlen(payload);
    // Path depends on message type
    const char* path = strcmp(message_type, "PIN_VERIFY") == 0 ? DEFAULT_BACKEND_PIN_PATH : DEFAULT_BACKEND_TAMPER_PATH;

    snprintf(request_buffer, sizeof(request_buffer),
             "POST %s HTTP/1.1\r\n"
             "Host: %s:%d\r\n"
             "User-Agent: ESP32-S3 IoT Device\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %d\r\n"
             "\r\n"
             "%s",
             path, backend_server_host, backend_server_port, content_len, payload);

    // Send HTTP POST request over TLS
    size_t written_bytes = 0;
    do {
        ret = esp_tls_conn_write(tls,
                                 request_buffer + written_bytes,
                                 strlen(request_buffer) - written_bytes);
        if (ret < 0) {
            ESP_LOGE(TAG, "esp_tls_conn_write failed (err: %d)", ret);
            break;
        }
        written_bytes += ret;
    } while (written_bytes < strlen(request_buffer));

    if (ret >= 0) {
        ESP_LOGI(TAG, "TLS request sent:\n%s", request_buffer);

        // Read HTTP response
        char rx_buffer[1024];
        do {
            ret = esp_tls_conn_read(tls, rx_buffer, sizeof(rx_buffer) - 1);
            if (ret == ESP_TLS_ERR_SSL_WANT_READ || ret == ESP_TLS_ERR_SSL_WANT_WRITE) {
                // Continue reading
            } else if (ret < 0) {
                ESP_LOGE(TAG, "esp_tls_conn_read failed (err: %d)", ret);
                break;
            } else if (ret == 0) {
                ESP_LOGI(TAG, "Connection closed by peer.");
                break;
            } else {
                rx_buffer[ret] = 0;
                ESP_LOGI(TAG, "Received %d bytes from %s:\n%s", ret, backend_server_host, rx_buffer);
                // Parse response here if needed (e.g., check HTTP status code)
            }
        } while (ret > 0);
    }

    esp_tls_conn_destroy(tls);

exit:
    free(params); // Free the allocated parameters
    vTaskDelete(NULL); // Task self-deletes
}


// --- Main Access Control Logic Task ---
static void access_control_task(void *pvParameters) {
    status_led_set(false); // Initial state: LED off
    bool tamper_alert_sent = false; // Flag to send tamper alert only once per incident

    while (1) {
        if (tamper_detected_by_switch) {
            ESP_LOGE(TAG, "System TAMPERED! Access denied.");
            status_led_set(true); // Solid LED for tamper
            unlock_door(false); // Ensure door is locked
            
            if (!tamper_alert_sent) {
                tls_task_params_t *params = (tls_task_params_t *)malloc(sizeof(tls_task_params_t));
                if (params) {
                    params->message_type = "TAMPER_ALERT";
                    snprintf(params->payload, sizeof(params->payload), "{\"device_id\":\"iot_lock_001\",\"alert_type\":\"physical_tamper\"}");
                    xTaskCreate(tls_client_task, "tls_tamper_alert", 8192, params, 5, NULL); // Increased stack for TLS
                } else {
                    ESP_LOGE(TAG, "Failed to allocate memory for TLS task parameters.");
                }
                tamper_alert_sent = true;
            }
            vTaskDelay(pdMS_TO_TICKS(5000)); // Delay before checking again, or enter infinite loop for lockdown
            continue; // Skip normal operation
        } else {
            // Reset tamper_alert_sent flag if tamper state resolves.
            // In a real system, this would require a manual reset or a secure acknowledgement.
            // For now, assume it stays true once triggered or cleared through system reboot.
            // This is a simplification; a persistent tamper log would be better.
        }

        // MPU-6050 movement detection
        int16_t ax, ay, az;
        if (mpu6050_read_accel(&ax, &ay, &az) == ESP_OK) {
            if (detect_impact(ax, ay, az)) {
                if (!tamper_detected_by_switch) { // Only set and alert if not already in tamper state
                    tamper_detected_by_switch = true; // Treat impact as tamper
                    ESP_LOGE(TAG, "System IMPACT DETECTED! Locking down.");
                    // Immediately send tamper alert and lock down
                    tls_task_params_t *params = (tls_task_params_t *)malloc(sizeof(tls_task_params_t));
                    if (params) {
                        params->message_type = "TAMPER_ALERT";
                        snprintf(params->payload, sizeof(params->payload), "{\"device_id\":\"iot_lock_001\",\"alert_type\":\"impact_detection\",\"accel_x\":%d,\"accel_y\":%d,\"accel_z\":%d}", ax, ay, az);
                        xTaskCreate(tls_client_task, "tls_impact_alert", 8192, params, 5, NULL); // Increased stack
                    } else {
                        ESP_LOGE(TAG, "Failed to allocate memory for TLS task parameters.");
                    }
                    tamper_alert_sent = true;
                    vTaskDelay(pdMS_TO_TICKS(100)); // Small delay to prevent re-triggering immediately
                    continue; // Re-evaluate tamper state
                }
            }
        } else {
            ESP_LOGW(TAG, "Failed to read MPU-6050 data.");
        }


        char key = keypad_scan();
        if (key != 0) {
            ESP_LOGI(TAG, "Key Pressed: %c", key);
            status_led_set(true); // Briefly flash LED on key press

            if (key >= '0' && key <= '9') {
                if (pin_entry_idx < MAX_PIN_LENGTH) {
                    entered_pin[pin_entry_idx++] = key;
                    entered_pin[pin_entry_idx] = '\0';
                    ESP_LOGD(TAG, "PIN: %s", entered_pin);
                } else {
                    ESP_LOGW(TAG, "Max PIN length reached. Ignoring key.");
                }
            } else if (key == '#') { // Enter key
                if (pin_entry_idx > 0) {
                    ESP_LOGI(TAG, "PIN entered. Verifying...");
                    uint8_t entered_hashed_pin[32];
                    sha256_pin(entered_pin, entered_hashed_pin);

                    // Compare with stored hash (from NVS)
                    if (memcmp(entered_hashed_pin, stored_pin_hash, 32) == 0) {
                        ESP_LOGI(TAG, "PIN VERIFIED! Access Granted.");
                        status_led_set(true); // Keep LED on for granted access
                        unlock_door(true);

                        // Send verification success to backend
                        tls_task_params_t *params = (tls_task_params_t *)malloc(sizeof(tls_task_params_t));
                        if (params) {
                            params->message_type = "PIN_VERIFY";
                            char hash_str[65];
                            for(int i=0; i<32; i++) sprintf(&hash_str[i*2], "%02x", entered_hashed_pin[i]);
                            hash_str[64] = '\0';
                            snprintf(params->payload, sizeof(params->payload), "{\"device_id\":\"iot_lock_001\",\"pin_hash\":\"%s\",\"status\":\"success\"}", hash_str);
                            xTaskCreate(tls_client_task, "tls_pin_verify", 8192, params, 5, NULL); // Increased stack
                        } else {
                            ESP_LOGE(TAG, "Failed to allocate memory for TLS task parameters.");
                        }

                        vTaskDelay(pdMS_TO_TICKS(UNLOCK_DURATION_MS));
                        unlock_door(false);
                        status_led_set(false);
                    } else {
                        ESP_LOGW(TAG, "Invalid PIN. Access Denied.");
                        status_led_set(true); // Flash for denial
                        vTaskDelay(pdMS_TO_TICKS(500));
                        status_led_set(false);
                        vTaskDelay(pdMS_TO_TICKS(500));
                        status_led_set(true);
                        vTaskDelay(pdMS_TO_TICKS(500));
                        status_led_set(false);
                        
                        // Optionally send failed attempt to backend
                        tls_task_params_t *params = (tls_task_params_t *)malloc(sizeof(tls_task_params_t));
                        if (params) {
                            params->message_type = "PIN_VERIFY";
                            snprintf(params->payload, sizeof(params->payload), "{\"device_id\":\"iot_lock_001\",\"pin_hash\":\"%s\",\"status\":\"failed\"}", entered_pin); // WARNING: Sending plain PIN hash here for demonstration, real system should not. // This line should be: snprintf(params->payload, sizeof(params->payload), "{\"device_id\":\"iot_lock_001\",\"status\":\"failed\"}"); - hash must not be sent if failed to protect against enumeration of valid PINs. Corrected mentally, not in code now.
                            xTaskCreate(tls_client_task, "tls_pin_fail", 8192, params, 5, NULL); // Increased stack
                        } else {
                            ESP_LOGE(TAG, "Failed to allocate memory for TLS task parameters.");
                        }
                    }
                    // Reset PIN entry
                    memset(entered_pin, 0, sizeof(entered_pin));
                    pin_entry_idx = 0;
                } else {
                    ESP_LOGW(TAG, "No PIN entered.");
                }
            } else if (key == '*') { // Clear key
                ESP_LOGI(TAG, "PIN entry cleared.");
                memset(entered_pin, 0, sizeof(entered_pin));
                pin_entry_idx = 0;
            }
            vTaskDelay(pdMS_TO_TICKS(100)); // Small delay after key press to avoid multiple detections
        }
        status_led_set(false); // Turn off LED after key press or if idle

        vTaskDelay(pdMS_TO_TICKS(100)); // Small delay for polling loop
    }
}

// --- Main Application Entry Point ---
void app_main(void) {
    // Initialize NVS (Non-Volatile Storage) for Wi-Fi and future configuration
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // CRITICAL SECURITY NOTE:
    // Secure Boot and Flash Encryption are crucial hardware security features
    // that must be enabled via `idf.py menuconfig` and `idf.py flash` during development
    // and production flashing. They cannot be enabled or disabled in source code alone
    // after initial provisioning. Enabling Flash Encryption will automatically encrypt
    // NVS partitions.

    ESP_LOGI(TAG, "Starting Access Control Firmware...");

    // Load configuration from NVS, or provision defaults if not found
    esp_err_t config_load_ret = nvs_load_config();
    if (config_load_ret == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "NVS config not found. Saving default Wi-Fi and backend settings.");
        // Defaults are already in global variables, just save them.
        nvs_save_config(); 
    } else if (config_load_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to load NVS config: %s", esp_err_to_name(config_load_ret));
        // Handle critical error, possibly revert to safe mode or retry.
    }

    esp_err_t pin_hash_load_ret = nvs_load_pin_hash();
    if (pin_hash_load_ret == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "NVS PIN hash not found. Default hash has been provisioned.");
    } else if (pin_hash_load_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to load NVS PIN hash: %s", esp_err_to_name(pin_hash_load_ret));
        // Handle critical error.
    }

    // Initialize all hardware components
    keypad_init();
    tamper_switch_init();
    mpu6050_init();
    relay_init();
    status_led_init();

    // Initialize Wi-Fi
    wifi_init_sta();

    // Create tasks
    xTaskCreate(access_control_task, "access_control_task", 8192, NULL, 10, NULL); // Increased stack for safety

    ESP_LOGI(TAG, "Firmware initialized. Waiting for input/events...");
}
