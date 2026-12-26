#include "HalInput.h"

#include <Arduino.h>
#include <InputManager.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

HalInput input;
static InputManager manager;

static_assert(static_cast<int>(Key::Back) == InputManager::BTN_BACK);
static_assert(static_cast<int>(Key::Confirm) == InputManager::BTN_CONFIRM);
static_assert(static_cast<int>(Key::Left) == InputManager::BTN_LEFT);
static_assert(static_cast<int>(Key::Right) == InputManager::BTN_RIGHT);
static_assert(static_cast<int>(Key::Up) == InputManager::BTN_UP);
static_assert(static_cast<int>(Key::Down) == InputManager::BTN_DOWN);
static_assert(static_cast<int>(Key::Power) == InputManager::BTN_POWER);

void HalInput::begin() { manager.begin(); }
bool HalInput::isHeldNow(Key k) { return manager.getState() >> static_cast<int>(k) & 1; }

void HalInput::start() {
  if (queue) return;
  queue = xQueueCreate(8, sizeof(Key));
  xTaskCreate(task, "keys", 3072, this, 6, nullptr);
}

void HalInput::task(void* arg) {
  auto* self = static_cast<HalInput*>(arg);
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(10));
    manager.update();
    uint8_t held = 0;
    for (uint8_t i = 0; i <= static_cast<uint8_t>(Key::Power); i++) {
      if (manager.isPressed(i)) held |= 1 << i;
      if (!manager.wasPressed(i)) continue;
      self->press(static_cast<Key>(i));
    }
    self->heldKeys = held;
  }
}

void HalInput::press(Key k) {
  lastPress = millis();
  if (k != Key::Power) xQueueSend(static_cast<QueueHandle_t>(queue), &k, 0);
}

Key HalInput::next() {
  Key k;
  return xQueueReceive(static_cast<QueueHandle_t>(queue), &k, 0) == pdTRUE ? k : Key::None;
}

void HalInput::flush() { xQueueReset(static_cast<QueueHandle_t>(queue)); }
bool HalInput::held(Key k) const { return heldKeys >> static_cast<int>(k) & 1; }
