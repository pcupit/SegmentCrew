#pragma once
#include <esp_bt.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <qrcode.h>
#include <wifi_provisioning/manager.h>
#include <wifi_provisioning/scheme_ble.h>
#include "PhoneStorage.hpp"

namespace phone {
static TFT_eSPI *screen;
static bool active=false;
static uint32_t started=0, showResult=0;
enum Result { Pending, Joined, Rejected };
static std::atomic<Result> result{Pending};

#ifdef CREW_CORES3SE
// No BOOT button on this board: a touch anywhere on the screen instead.
constexpr char cancelHint[]="Scan in app   /   Touch to cancel";
inline void prepareButton() {}
inline bool pressing() {
    int32_t x,y;
    return screen->getTouch(&x,&y);
}
#else
constexpr char cancelHint[]="Scan in app   /   BOOT to cancel";
inline void prepareButton() { pinMode(CREW_SETUP_BUTTON,INPUT_PULLUP); }
inline bool pressing() { return digitalRead(CREW_SETUP_BUTTON)==LOW; }
#endif

inline void message(const char *text) {
    screen->fillScreen(TFT_BLACK);
    screen->setTextColor(TFT_WHITE,TFT_BLACK);
    screen->setTextDatum(MC_DATUM);
    screen->setTextSize(2);
    screen->drawString(text,160,115);
}

inline void displayQR(esp_qrcode_handle_t qr) {
    const int n=esp_qrcode_get_size(qr);
    const int scale=196/(n+8);
    const int left=(320-scale*n)/2, top=(240-scale*n)/2;
    screen->fillScreen(TFT_WHITE);
    for(int y=0;y<n;++y) for(int x=0;x<n;++x)
        if(esp_qrcode_get_module(qr,x,y))
            screen->fillRect(left+x*scale,top+y*scale,scale,scale,TFT_BLACK);
    screen->setTextColor(TFT_BLACK,TFT_WHITE);
    screen->drawString("ESP BLE Provisioning",160,13);
    screen->setTextSize(1);
    screen->drawString(cancelHint,160,226);
}

inline void finish(const char *status) {
    message(status);
    showResult=millis();
}

// Dedicated setup boot. No competing station retries, drawing or BLE after restart.
inline void begin(TFT_eSPI &lcd) {
    active=true;
    screen=&lcd;
    message("Starting Bluetooth");
    prepareButton();
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t) {
        if(event==ARDUINO_EVENT_PROV_CRED_SUCCESS) result=Joined;
        if(event==ARDUINO_EVENT_PROV_CRED_FAIL) result=Rejected;
    });
    if(!WiFi.mode(WIFI_STA)) return finish("Wi-Fi start failed");
    wifi_prov_mgr_config_t config={};
    config.scheme=wifi_prov_scheme_ble;
    config.scheme_event_handler.event_cb=wifi_prov_scheme_ble_event_cb_free_bt;
    if(wifi_prov_mgr_init(config)!=ESP_OK) return finish("BLE init failed");
    static char proof[25];
    static char name[16];
    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_STA,mac);
    snprintf(name,sizeof(name),"PROV_%02X%02X%02X",mac[3],mac[4],mac[5]);
    // Wi-Fi radio is active before requesting device randomness.
    for(int i=0;i<3;++i) snprintf(proof+8*i,9,"%08x",unsigned(esp_random()));
    if(wifi_prov_mgr_start_provisioning(WIFI_PROV_SECURITY_1,proof,name,nullptr)!=ESP_OK)
        return finish("BLE start failed");
    char payload[144];
    snprintf(payload,sizeof(payload),
        "{\"ver\":\"v1\",\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"ble\"}",name,proof);
    esp_qrcode_config_t qr={displayQR,8,ESP_QRCODE_ECC_LOW};
    if(esp_qrcode_generate(&qr,payload)!=ESP_OK) return finish("QR failed");
    started=millis();
    Serial.println("Segment Crew BLE setup ready");
}

inline void tick() {
    const uint32_t now=millis();
    if(showResult) {
        if(now-showResult>=3500) ESP.restart();
        return;
    }
    if(result==Joined) {
        wifi_config_t cfg{};
        Entry entry{};
        if(esp_wifi_get_config(WIFI_IF_STA,&cfg)!=ESP_OK) return finish("Read failed");
        memcpy(entry.ssid,cfg.sta.ssid,32);
        memcpy(entry.password,cfg.sta.password,64);
        bool ok=save(entry);
        Serial.println(ok?"Segment Crew profile saved":"Segment Crew save failed");
        finish(ok?"Wi-Fi saved":"Save failed");
    } else if(result==Rejected) finish("Wi-Fi failed. Retry");
    else if(now-started>180000 || (now-started>1000 && pressing()))
        finish("Setup cancelled");
}

inline void button() {
    static uint32_t pressed=0;
    static bool armed=false;
    if(pressing()) {
        if(!pressed) pressed=millis();
        if(!armed && millis()-pressed>=2000) {
            armed=true;
            screen->fillRect(0,0,320,40,TFT_BLACK);
            screen->setTextColor(TFT_WHITE,TFT_BLACK);
            screen->setTextSize(2);
            screen->drawString("Release for BLE",65,10);
        }
    } else {
        pressed=0;
        if(armed) {
            armed=false;
            if(request()) ESP.restart();
            else Serial.println("Segment Crew setup request failed");
        }
    }
}
}
