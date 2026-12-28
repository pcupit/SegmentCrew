#ifdef CYD_CREW
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <sys/time.h>
#include "Crew.hpp"
#include "Network.hpp"
#include "LiveTime.hpp"
#include "Readout.hpp"
#include "PhoneSetup.hpp"

namespace {
using scene::Point;
using scene::Face;
TFT_eSPI lcd;
TFT_eSprite strip(&lcd);
constexpr int band=32;
constexpr uint16_t dark=0x10e4, green=0x3fee, ink=0x0842, steel=0x7410;
constexpr uint16_t blue=0x2b71, yellow=0xff05, orange=0xfba0, white=0xe73c;

crew::Plan plan;
crew::Pose actors[28];
int top;
bool buffered;

void box(int x,int y,int w,int h,uint16_t color) {
    strip.fillRect(x,y-top,w,h,color);
}

template<class Canvas>
void bar(Canvas &out,const Point *v,int x,int y) {
    for(int i=1;i<5;++i)
        out.fillTriangle(x+v[0].x,y+v[0].y,x+v[i].x,y+v[i].y,
                         x+v[i+1].x,y+v[i+1].y,TFT_WHITE);
    for(int i=0;i<6;++i) {
        const auto &end=v[(i+1)%6];
        out.drawLine(x+v[i].x,y+v[i].y,x+end.x,y+end.y,green);
    }
}

template<class Canvas>
void colon(Canvas &out,int y0,int rows,bool on) {
    for(int y : {100,130}) if(y+4>=y0 && y-4<y0+rows) {
        out.fillCircle(160,y-y0,4,on?green:dark);
        if(on) out.fillCircle(160,y-y0,3,TFT_WHITE);
    }
}

template<class Canvas>
void digits(Canvas &out,Face face,int y0,int rows,bool dots) {
    for(int d=0;d<4;++d) for(int i=0;i<7;++i) {
        if(!(face.digits[d]&(1<<i))) continue;
        const auto &v=scene::crewBars[i];
        if(65+v[3].y<y0 || 65+v[0].y>=y0+rows) continue;
        bar(out,v,scene::origins[d],65-y0);
    }
    colon(out,y0,rows,dots);
}

template<class Canvas>
void field(Canvas &out,int x,const char *text) {
    for(;*text;++text,x+=14) {
        int id=*text==':'?10:*text=='/'?11:*text=='-'?12:*text-'0';
        for(int row=0;row<7;++row) for(int col=0;col<5;++col)
            if(readout::glyphs[id][row] & (16>>col))
                out.fillRect(x+2*col,11+3*row,2,3,TFT_WHITE);
    }
}

uint16_t iconColor() {
    uint32_t now=millis();
    if(network::state==network::Connected)
        return live::synced.load() && now-live::lastSyncMs<1200 ? TFT_WHITE : green;
    if(network::state==network::Joining || network::state==network::Scanning)
        return (now/400)%2 ? orange : yellow;
    return steel;
}

template<class Canvas>
void wifiIcon(Canvas &out,uint16_t color) {
    // The date ends at x=297. The icon occupies its own 17-pixel gutter.
    for(int radius : {4,8}) {
        for(int dx=-radius;dx<=radius;++dx) {
            int dy=(abs(dx)*abs(dx)+radius)/(2*radius);
            out.fillRect(310+dx,25-radius+dy,1,2,color);
        }
    }
    out.fillCircle(310,26,1,color);
}

void header(const readout::Line &line) {
    // Reuse the animation strip before drawing any worker bands.
    if(buffered) {
        strip.fillSprite(dark);
        field(strip,22,line.clock);
        field(strip,162,line.date);
        wifiIcon(strip,iconColor());
        strip.pushSprite(0,0);
    } else {
        lcd.fillRect(0,0,320,band,dark);
        field(lcd,22,line.clock);
        field(lcd,162,line.date);
        wifiIcon(lcd,iconColor());
    }
}

void ladder(const crew::Job &j,const crew::Pose &p) {
    if(p.ladder>=p.ground || p.ladder>=top+band || p.ground<top) return;
    int x=j.ladderX();
    for(int side : {-7,7}) box(x+side,p.ladder,2,p.ground-p.ladder,steel);
    for(int y=p.ground-5;y>=p.ladder;y-=9) box(x-5,y,12,2,steel);
}

void worker(const crew::Pose &p) {
    int x=p.x,y=p.feet;
    if(x<-14 || x>334 || y<top || y-30>=top+band) return;
    for(int s : {-1,1}) {
        int f=y-(p.step*s>0?3:0);
        int leg=x+s*3+(y==p.ground?s*p.step:0);
        box(leg-2,y-9,4,f-y+9,blue);
        box(leg-2+(p.direction<0?-1:0),f-2,5,3,ink);
        box(leg-2,f-2,4,1,white);
    }
    y-=p.step==1;
    box(x-6,y-17,12,11,ink);
    box(x-5,y-17,10,9,orange);
    for(int s : {-3,2}) box(x+s,y-16,2,8,yellow);
    box(x-5,y-12,10,2,white);
    box(x-5,y-24,10,7,ink);
    box(x-4+p.direction,y-23,8,5,0xfe0f);
    box(x+2*p.direction-1,y-23,2,3,ink);
    box(x-5,y-27,10,4,yellow);
    box(x-3,y-29,6,3,yellow);
    box(x-1,y-28,2,3,0xfff4);
    box(x-6+p.direction,y-25,12,2,orange);
    for(int s : {-1,1}) {
        int hand=p.carrying?y-17:(y<p.ground?y-16+s*p.step*4:y-12+s*p.step);
        int end=x+7*s;
        if(s*p.reach>0) {
            end+=p.reach;
            hand=y-19;
        }
        for(int k=0;k<3;++k)
            strip.drawLine(x+4*s,y-16+k-top,end,hand+k-top,blue);
        box(end-1,hand,3,3,white);
    }
}

void cargo(const crew::Pose &p) {
    if(!p.carrying || p.load.y+24<top || p.load.y-24>=top+band) return;
    float c=cosf(p.angle),s=sinf(p.angle);
    Point v[6];
    const Point shape[]={{-16,-5},{16,-5},{21,0},{16,4},{-16,4},{-21,0}};
    for(int i=0;i<6;++i) {
        int x=shape[i].x,y=shape[i].y;
        v[i]={p.load.x+int(roundf(c*x-s*y)),p.load.y+int(roundf(s*x+c*y))};
    }
    bar(strip,v,0,-top);
}

void paint(Face face,bool dots,int t) {
    if(!buffered) {
        lcd.fillRect(0,60,320,110,dark);
        digits(lcd,face,0,240,dots);
        return;
    }
    int count=t< -crew::lead?0:plan.count;
    for(int i=0;i<count;++i) actors[i]=crew::pose(plan,i,t);
    for(top=40;top<232;top+=band) {
        strip.fillSprite(dark);
        digits(strip,face,top,band,dots);
        if(top==200) {
            box(0,225,320,2,steel);
            for(int x=0;x<320;x+=16)
                for(int k=0;k<4;++k) box(x+3-k,228+k,8,1,0x62e5);
        }
        for(int i=0;i<count;++i) ladder(plan.jobs[i],actors[i]);
        for(int lane=2;lane>=0;--lane)
            for(int i=0;i<count;++i) if(plan.jobs[i].lane==lane) {
                cargo(actors[i]);
                worker(actors[i]);
            }
        strip.pushSprite(0,top);
    }
}

Face faceAt(time_t epoch) {
    tm local{};
    localtime_r(&epoch,&local);
    return scene::format(local.tm_hour,local.tm_min);
}

void tick() {
    tm local{};
    bool second=live::next(network::state==network::Connected,local);
    static uint16_t lastIcon=0;
    uint16_t color=iconColor();
    if(color!=lastIcon) {
        wifiIcon(lcd,color);
        lastIcon=color;
    }
    if(!live::synced.load()) return;
    static time_t deadline=0, shown=-1;
    static uint32_t last=0, began=0, frames=0;
    timeval tv{};
    gettimeofday(&tv,nullptr);
    time_t minute=tv.tv_sec-tv.tv_sec%60;
    int phase=int(tv.tv_sec%60)*1000+tv.tv_usec/1000;
    bool dots=tv.tv_sec%2==0;
    bool changed=minute!=shown;
    if(second || changed) {
        shown=minute;
        tm here{};
        localtime_r(&tv.tv_sec,&here);
        readout::Line line;
        line.set(here);
        header(line);
        if(changed) Serial.printf("Time %s %s\n",line.clock,line.date);
    }
    // Schedule by epoch minute, including DST jumps. Discard obsolete work
    // immediately if a time correction moves outside this job's window.
    constexpr int normalStart=60000-crew::boundary;
    static time_t prepared=0;
    if(buffered && phase>=normalStart-crew::lead && prepared!=minute+60) {
        prepared=minute+60;
        plan.make(faceAt(minute),faceAt(prepared),esp_random());
    }
    bool approaching=buffered && prepared==minute+60 && phase>=normalStart+plan.first;
    bool active=approaching || (buffered && deadline==minute && phase+crew::boundary<plan.finish);
    time_t due=approaching?minute+60:minute;
    if(active) {
        bool start=deadline!=due;
        if(start) {
            deadline=due;

            frames=0;
            began=millis();
            Serial.printf("Segment Crew workers=%d reused=%d incoming=%d surplus=%d ladderPasses=%d\n",
                          plan.count,plan.pairs,plan.additions-plan.pairs,
                          plan.count-plan.additions-plan.pairs,plan.passes);
        }
        if(!start && !changed && millis()-last<55) return;
        last=millis();
        int t=approaching?phase-normalStart:phase+crew::boundary;
        paint(plan.stationary(t),dots,t);
        ++frames;
    } else if(changed || deadline) {
        if(deadline) {
            Serial.printf("Segment Crew settled frames=%u ms=%u heap=%u\n",
                          frames,millis()-began,ESP.getFreeHeap());
        }
        deadline=0;
        paint(faceAt(minute),dots,-crew::lead-1);
    } else if(second) {
        colon(lcd,0,240,dots);
    }
}
}

void setup() {
    Serial.begin(115200);
    lcd.init();
    lcd.setRotation(PANEL_ROTATION);
    lcd.fillScreen(dark);
    if(phone::load()) {
        phone::begin(lcd);
        return;
    }
    phone::screen=&lcd;
    pinMode(CREW_SETUP_BUTTON,INPUT_PULLUP);
    esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
    buffered=strip.createSprite(320,band)!=nullptr;
    paint(scene::format(0,0),true,-crew::lead-1);
    header(readout::Line{});
    Serial.printf("Segment Crew BLE-capable ILI9341 strip=%s\n",buffered?"ready":"fallback");
    reportHeap();
    network::start(&phone::profiles);
}

void loop() {
    if(phone::active) {
        phone::tick();
        delay(10);
        return;
    }
    phone::button();
    network::tick(millis());
    tick();
    delay(3);
}
#endif
