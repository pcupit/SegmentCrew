#if !defined(CYD_DEMO) && !defined(CYD_CREW)
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Segments.hpp"
#include "Network.hpp"
#ifdef CYD_LIVE
#include "LiveTime.hpp"
#endif

namespace {
TFT_eSPI panel;
#ifdef CYD_LIVE
constexpr bool narrow = true;
#else
constexpr bool narrow = false;
#endif
scene::Face current = scene::format(0,0);
scene::Scene visible(current);
const uint16_t background = panel.color565(21,28,35);
const uint16_t amber = panel.color565(255,191,84);

void dots(bool on) {
    const auto color = on ? amber : background;
    panel.fillCircle(160,100,4,color);
    panel.fillCircle(160,130,4,color);
}

void drawPiece(const scene::Piece &piece, uint16_t color) {
    const auto a = piece.vertex(0,narrow);
    for (unsigned i=1; i<5; ++i) {
        const auto b = piece.vertex(i,narrow), c = piece.vertex(i+1,narrow);
        panel.fillTriangle(a.x,a.y,b.x,b.y,c.x,c.y,color);
    }
}

#ifdef CYD_LIVE
void updateClock() {
    tm local{};
    if (!live::next(network::state == network::Connected,local)) return;
    const auto target = scene::reading(local);
    static bool first = true;
    if (first) panel.fillCircle(307,12,3,background);
    bool changed = first;
    first = false;
    for (unsigned d=0; d<4; ++d) {
        const auto delta = scene::diff(current.digits[d],target.face.digits[d]);
        if (!(delta.removed | delta.added)) continue;
        changed = true;
        for (auto &piece : visible.pieces[d]) {
            const unsigned bit = 1u << piece.id;
            if (!((delta.removed | delta.added) & bit)) continue;
            piece.visible = delta.added & bit;
            drawPiece(piece,piece.visible ? amber : background);
        }
    }
    current = target.face;
    dots(target.dots);
    if (changed) Serial.printf("Time %02d:%02d:%02d %s\n",local.tm_hour,
                               local.tm_min,local.tm_sec,local.tm_isdst ? "AEDT" : "AEST");
}
#endif

void draw() {
    panel.init();
    panel.setRotation(PANEL_ROTATION);
    Serial.printf("Segment Crew " PANEL_NAME " %dx%d rotation %d\n",
                  panel.width(),panel.height(),PANEL_ROTATION);
    panel.fillScreen(background);
    for (const auto &digit : visible.pieces)
        for (const auto &piece : digit)
            if (piece.visible) drawPiece(piece, amber);
    dots(true);
#ifdef CYD_LIVE
    panel.fillCircle(307,12,3,amber); // Unsynchronized at cold start.
#endif
#ifdef CYD_DIAG
    Serial.println("Diagnostic");
    const uint16_t bars[] = {TFT_RED,TFT_GREEN,TFT_BLUE,TFT_WHITE,TFT_BLACK};
    for (int i=0; i<5; ++i) panel.fillRect(i*64,18,64,30,bars[i]);
    panel.drawRect(0,0,320,240,TFT_WHITE);
    for (int i=0; i<4; ++i)
        panel.fillRect(i%2 ? 308 : 0,i>=2 ? 228 : 0,12,12,bars[i]);
#endif
}
}

void setup() {
    Serial.begin(115200);
    draw();
    reportHeap();
#ifndef CYD_DIAG
    network::start();
#endif
}

void loop() {
    static uint32_t lastSample = 0;
    const uint32_t now = millis();
    network::tick(now);
#ifdef CYD_LIVE
    updateClock();
#endif
    if (now-lastSample >= 60000) {
        reportHeap();
        lastSample = now;
    }
    delay(25);
}
#endif
