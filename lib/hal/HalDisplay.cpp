#include "HalDisplay.h"

#include <BoardConfig.h>
#include <EInkDisplay.h>
#include <Log.h>
#include <SPI.h>
#include <XteinkDetect.h>

HalDisplay display;

// SCLK, MOSI, CS, DC, RST, BUSY of the X3; MISO is the SD card's.
static constexpr int8_t PIN_SCLK = 8, PIN_MISO = 7, PIN_MOSI = 10, PIN_CS = 21, PIN_DC = 4, PIN_RST = 5, PIN_BUSY = 6;
static EInkDisplay panel(PIN_SCLK, PIN_MOSI, PIN_CS, PIN_DC, PIN_RST, PIN_BUSY);

bool HalDisplay::begin() {
  // Two panel controllers were built into X3s. The chip's id tells which.
  uint8_t id[5] = {}, flag = 0;
  const bool uc8279 = freeink::detectX3DisplayController(id, &flag) == freeink::X3DisplayVerdict::Uc8279Confirmed;
  LOG_INF("DSP", "panel id %02x %02x %02x: %s", id[0], id[1], id[2], uc8279 ? "UC8279" : "UC8253");
  BoardConfig::selectDevice(uc8279 ? BoardConfig::Board::XteinkX3Uc8279 : BoardConfig::Board::XteinkX3);
  SPI.begin(PIN_SCLK, PIN_MISO, PIN_MOSI, PIN_CS);
  panel.setDisplayX3();
  panel.begin();
  return panel.getFrameBuffer() != nullptr;
}

uint8_t* HalDisplay::frameBuffer() const { return panel.getFrameBuffer(); }
int HalDisplay::panelWidth() const { return panel.getDisplayWidth(); }
int HalDisplay::panelHeight() const { return panel.getDisplayHeight(); }

void HalDisplay::show(bool full) {
  panel.displayBuffer(full ? EInkDisplay::FULL_REFRESH : EInkDisplay::FAST_REFRESH, true);
}

void HalDisplay::sleep() { panel.deepSleep(); }
