#pragma once

#include <Gfx.h>
#include <HalInput.h>
#include <activities/Activity.h>
#include <time.h>

#include <string>

#include "FileSource.h"

// Stands in for the device in the tests: everything in src/ but main.cpp and the
// Wi-Fi code runs on it, with a clock, settings and an internet the tests control.
namespace fake {

extern time_t now;      // the clock, UTC; 0: never set
extern int battery;     // percent
extern bool wifiWorks;  // NetTask reaches the services
extern FileSource openF1, jolpica;

void reset();            // as on the first start
void start();            // what setup() in main.cpp does, up to the home screen
void press(Key k);       // and handles it like the main loop
bool pass(uint32_t ms);  // time goes by; true: the screen wants to be drawn
void drain();            // lets the network task do all that was asked

// The panel's picture: 528 x 792 pixels, drawn from the open screen.
void draw();
bool save(const std::string& path);  // as a PBM file
Gfx& gfx();

}  // namespace fake
