#ifndef INIT_FUNCTIONS
#define INIT_FUNCTIONS

#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen_TT.h>
#include "CoordinateData.h"
#include <string>

extern TFT_eSPI* tft;
extern XPT2046_Touchscreen* touchScreen;

void InitializeDisplay();
bool InitializeTouchScreen();
void InitializeWiFi(String wifi_SSID, String wifi_Password);

#endif