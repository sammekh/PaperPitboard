#include "Mutex.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

Mutex::Mutex() : handle(xSemaphoreCreateMutex()) {}
void Mutex::lock() { xSemaphoreTake(static_cast<SemaphoreHandle_t>(handle), portMAX_DELAY); }
void Mutex::unlock() { xSemaphoreGive(static_cast<SemaphoreHandle_t>(handle)); }
