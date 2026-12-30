#pragma once
#include "ClockConfig.hpp"

// "flip": true in clock.local.json turns the image 180 degrees.
constexpr int panelRotation = clockcfg::flip ? PANEL_ROTATION + 2 : PANEL_ROTATION;