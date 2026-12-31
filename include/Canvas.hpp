#pragma once
// The M5Stack CoreS3 SE draws through M5GFX, which also sets up the board's
// power, backlight and touch. Its drawing calls match TFT_eSPI's.
#ifdef CREW_CORES3SE
#include <M5GFX.h>
using TFT_eSPI = M5GFX;
using TFT_eSprite = M5Canvas;
#define PANEL_ROTATION 0  // Landscape in M5GFX
#define PANEL_NAME "CoreS3 SE"
#else
#include <TFT_eSPI.h>
#endif
