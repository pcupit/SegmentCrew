#ifdef CYD_DEMO
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Demo.hpp"
#include "Rotation.hpp"

namespace {
TFT_eSPI lcd;
TFT_eSprite tile(&lcd);
constexpr int left=198, top=100, width=122, height=116;
constexpr uint16_t dark=0x10e4, amber=0xfdea, steel=0x9575, light=0xe73c;
constexpr uint16_t ink=0x0842, blue=0x2b71, yellow=0xff05, orange=0xfba0;
scene::Scene yard(demo::start);
bool ready;
uint32_t began;

template<class Canvas>
void piece(Canvas &c, const scene::Piece &p, int ox, int oy, uint16_t color) {
    auto a=p.vertex(0,true);
    for(int i=1;i<5;++i) {
        auto b=p.vertex(i,true), d=p.vertex(i+1,true);
        c.fillTriangle(a.x-ox,a.y-oy,b.x-ox,b.y-oy,d.x-ox,d.y-oy,color);
    }
}

void box(int x,int y,int w,int h,uint16_t color) {
    tile.fillRect(x-left,y-top,w,h,color);
}

void ladder(const demo::Pose &p) {
    float angle=p.lift*1.57079633f, dx=cosf(angle), dy=sinf(angle);
    int baseX=p.lift==0 ? p.x : 229;
    int baseY=199+int(8*p.lift);
    auto point=[&](int along,int across) -> scene::Point {
        return {baseX-left+int(roundf(dx*along+dy*across)),
                baseY-top+int(roundf(dx*across-dy*along))};
    };
    auto bar=[&](scene::Point a,scene::Point b,uint16_t color) {
        tile.drawLine(a.x,a.y,b.x,b.y,color);
    };
    for(int i=2;i<83;i+=10) {
        bar(point(i,-8),point(i,8),steel);
        bar(point(i+1,-8),point(i+1,8),light);
    }
    for(int side : {-9,9}) {
        for(int w=-1;w<=1;++w)
            bar(point(-7,side+w),point(85,side+w),w==1?light:steel);
        bar(point(-7,side),point(-3,side),orange);
    }
}

void worker(const demo::Pose &p) {
    int x=p.x, y=p.feet;
    bool climbing=y<215;
    int facing=p.carrying || p.lift>0 ? 1 : -1;
    for(int side : {-1,1}) {
        int stride=climbing ? 0 : side*p.step*2;
        int foot=y-(side*p.step>0 ? (climbing?5:2) : 0);
        int leg=x+side*3+stride;
        box(leg-2,y-10,5,foot-y+9,blue);
        box(leg-2+(facing<0?-2:0),foot-3,7,4,ink);
        box(leg-2,foot-3,5,1,steel);
    }
    int b=y-(p.step==1 ? 1 : 0);
    box(x-7,b-21,14,13,ink);
    box(x-6,b-21,12,11,orange);
    box(x-4,b-21,2,10,yellow);
    box(x+2,b-21,2,10,yellow);
    box(x-6,b-15,12,2,light);
    box(x-7,b-10,14,2,blue);
    box(x-2,b-10,4,2,light);
    box(x-6,b-30,12,9,ink);
    box(x-5+facing,b-29,10,7,0xfe0f);
    box(x+facing*3-1,b-28,2,3,ink);
    box(x-6,b-34,12,5,orange);
    box(x-4,b-36,8,5,yellow);
    box(x-6,b-33,12,4,yellow);
    box(x-2,b-35,2,5,0xfff4);
    box(x-8+facing,b-30,16,2,orange);
    for(int side : {-1,1}) {
        int hand=b-15;
        if (climbing && !p.carrying) hand=b-21+side*p.step*5;
        if (side==1 && p.carrying) hand=b-18;
        int length=side==1 && p.carrying ? 252+p.offset.x-x-5 : 9;
        int end=x+side*length;
        for(int k=0;k<4;++k)
            tile.drawLine(x+side*5-left,b-20+k-top,end-left,hand+k-top,blue);
        box(end-2,hand,5,5,ink);
        box(end-1,hand,4,3,light);
    }
}

void frame(const demo::Pose &p) {
    tile.fillSprite(dark);
    auto &e=yard.pieces[3][scene::E];
    e.visible=!p.carrying;
    for(int d=2;d<4;++d)
        for(const auto &s:yard.pieces[d])
            if(s.visible) piece(tile,s,left,top,amber);
    ladder(p);
    if(p.carrying) {
        auto load=e;
        load.offset=p.offset;
        // A dark rim separates the carried bar from the stationary digits.
        for(int k : {-1,1}) {
            piece(tile,load,left+k,top,ink);
            piece(tile,load,left,top+k,ink);
        }
        piece(tile,load,left,top,amber);
    }
    worker(p);
    tile.pushSprite(left,top);
}
}

void setup() {
    Serial.begin(115200);
    lcd.init();
    lcd.setRotation(panelRotation);
    lcd.fillScreen(dark);
    for(const auto &digit:yard.pieces)
        for(const auto &s:digit)
            if(s.visible) piece(lcd,s,0,0,amber);
    for(int y : {100,130}) lcd.fillCircle(160,y,4,amber);
    lcd.fillRect(0,216,320,2,steel);
    for(int x=0;x<320;x+=16)
        for(int y=0;y<5;++y) lcd.drawFastHLine(x+4-y,220+y,8,0x62e5);
    ready=tile.createSprite(width,height)!=nullptr;
    began=millis();
    Serial.printf("Segment Crew demo ILI9341 8->9 tile=%s heap=%u\n",
                  ready?"ready":"failed",ESP.getFreeHeap());
}

void loop() {
    static uint32_t last=0;
    static bool carrying=false;
    uint32_t now=millis();
    if(ready && now-last>=50) {
        last=now;
        auto p=demo::pose(now-began);
        frame(p);
        if(p.carrying!=carrying) {
            carrying=p.carrying;
            Serial.println(carrying?"Segment Crew removing E":"Segment Crew reset 00:08");
        }
    }
    delay(2);
}
#endif
