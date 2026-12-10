#include <memory>

#include <Arduino.h>
#include <esp_log.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "AccessCache.h"
#include "AccessController.h"
#include "ApiClient.h"
#include "AppMessages.h"
#include "Config.h"
#include "Indicator.h"
#include "Lock.h"
#include "NetworkService.h"
#include "OfflineJournal.h"
#include "RfidReader.h"
#include "Secrets.h"
#include "WifiConnection.h"

namespace {

RfidReader reader(config::RFID_PINS);
Indicator indicator(config::INDICATOR_PINS);
Lock lock(config::RELAY_PIN);
WifiConnection wifi(secrets::WIFI);
ApiClient api(secrets::SERVER);
AccessCache cache;
OfflineJournal journal;
SharedState shared;

QueueHandle_t requestQueue = nullptr;
QueueHandle_t resultQueue = nullptr;
QueueHandle_t commandQueue = nullptr;

std::unique_ptr<AccessController> controller;
std::unique_ptr<NetworkService> network;

void configureTaskWatchdog() {
    const esp_task_wdt_config_t settings{
        .timeout_ms = config::TASK_WDT_TIMEOUT_MS,
        .idle_core_mask = 1U << 0,
        .trigger_panic = true,
    };

    esp_err_t err = esp_task_wdt_reconfigure(&settings);
    if (err == ESP_ERR_INVALID_STATE) {
        err = esp_task_wdt_init(&settings);
    }
    if (err != ESP_OK) {
        ESP_LOGE("main", "task watchdog configuration failed: %s", esp_err_to_name(err));
    }
}

void controlTask(void* parameter) {
    (void)parameter;
    if (esp_task_wdt_add(nullptr) != ESP_OK) {
        ESP_LOGE("main", "control task watchdog subscription failed");
    }
    reader.begin();
    indicator.begin();
    for (;;) {
        controller->update();
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(config::CONTROL_TASK_PERIOD_MS));
    }
}

void networkTask(void* parameter) {
    (void)parameter;
    if (esp_task_wdt_add(nullptr) != ESP_OK) {
        ESP_LOGE("main", "network task watchdog subscription failed");
    }
    network->begin();
    for (;;) {
        network->update();
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(config::NETWORK_TASK_PERIOD_MS));
    }
}

bool createQueues() {
    requestQueue = xQueueCreate(2, sizeof(AccessRequest));
    resultQueue = xQueueCreate(2, sizeof(AccessResult));
    commandQueue = xQueueCreate(2, sizeof(RemoteOpenCommand));
    return requestQueue != nullptr && resultQueue != nullptr && commandQueue != nullptr;
}

} // namespace

void setup() {
    Serial.begin(115200);
    esp_log_level_set("main", ESP_LOG_INFO);
    esp_log_level_set("rfid", ESP_LOG_INFO);
    esp_log_level_set("wifi-client", ESP_LOG_INFO);
    esp_log_level_set("net", ESP_LOG_INFO);
    esp_log_level_set("access", ESP_LOG_INFO);
    esp_log_level_set("cache", ESP_LOG_INFO);
    esp_log_level_set("journal", ESP_LOG_INFO);
    configureTaskWatchdog();
    lock.begin();

    if (!createQueues()) {
        ESP_LOGE("main", "queue creation failed");
        return;
    }

    cache.begin(secrets::SERVER.deviceId);
    journal.begin();
    controller = std::make_unique<AccessController>(
        reader, indicator, lock, cache, journal, shared, requestQueue, resultQueue, commandQueue);
    network = std::make_unique<NetworkService>(
        wifi, api, cache, journal, shared, requestQueue, resultQueue, commandQueue);

    if (xTaskCreatePinnedToCore(controlTask, "control", 6144, nullptr, 3, nullptr, 1) != pdPASS) {
        ESP_LOGE("main", "control task creation failed");
    }
    if (xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 2, nullptr, 0) != pdPASS) {
        ESP_LOGE("main", "network task creation failed");
    }
    vTaskDelete(nullptr);
}

void loop() {
}
