#include <memory>

#include <Arduino.h>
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

QueueHandle_t requestQueue = nullptr;
QueueHandle_t resultQueue = nullptr;
QueueHandle_t commandQueue = nullptr;
QueueHandle_t statusQueue = nullptr;

std::unique_ptr<AccessController> controller;
std::unique_ptr<NetworkService> network;

void controlTask(void* parameter) {
    (void)parameter;
    if (esp_task_wdt_add(nullptr) != ESP_OK) {
        Serial.println("Control task watchdog subscription failed");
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
        Serial.println("Network task watchdog subscription failed");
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
    statusQueue = xQueueCreate(1, sizeof(NetworkStatus));
    return requestQueue != nullptr && resultQueue != nullptr && commandQueue != nullptr &&
           statusQueue != nullptr;
}

} // namespace

void setup() {
    Serial.begin(115200);
    lock.begin();

    if (!createQueues()) {
        Serial.println("Queue creation failed");
        return;
    }

    cache.begin(secrets::SERVER.deviceId);
    journal.begin();
    controller = std::make_unique<AccessController>(reader,
                                                    indicator,
                                                    lock,
                                                    cache,
                                                    journal,
                                                    requestQueue,
                                                    resultQueue,
                                                    commandQueue,
                                                    statusQueue);
    network = std::make_unique<NetworkService>(
        wifi, api, cache, journal, requestQueue, resultQueue, commandQueue, statusQueue);

    if (xTaskCreatePinnedToCore(controlTask, "control", 6144, nullptr, 3, nullptr, 1) != pdPASS) {
        Serial.println("Control task creation failed");
    }
    if (xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 2, nullptr, 0) != pdPASS) {
        Serial.println("Network task creation failed");
    }
    vTaskDelete(nullptr);
}

void loop() {
}
