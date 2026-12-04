#include "app.h"

class Snake : public Application
{
    static constexpr int COLS=32, ROWS=18, CAP=COLS*ROWS;
    static constexpr unsigned STEP=140;
    static constexpr uint32_t BG=0xffffffff, BODY=0xff208b50,
        HEAD=0xff14683c, FRUIT=0xffe53636, CRASH=0xffab3131;
    struct Point { int x,y; };
    Point body[CAP]{}, fruit{}, direction{1,0}, next{1,0};
    int length=0, cell=0, ox=0, oy=0;
    int start_x=0,start_y=0;
    unsigned last=0, rng=0x8e31a3b7;
    bool running=false, dead=false, turned=false, swiped=false, finger=false;

    static int abs(int n) { return n<0?-n:n; }
    static bool equal(Point a,Point b) { return a.x==b.x && a.y==b.y; }
    int cx(Point p) const { return ox+p.x*cell+cell/2; }
    int cy(Point p) const { return oy+p.y*cell+cell/2; }
    bool occupied(Point p,int count) const {
        for(int i=0;i<count;++i) if(equal(body[i],p)) return true;
        return false;
    }
    void spawn()
    {
        if(length==CAP) { dead=true; running=false; return; }
        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
        int offset=int(rng%CAP);
        for(int i=0;i<CAP;++i) {
            int k=(offset+i)%CAP;
            Point p{k%COLS,k/COLS};
            if(!occupied(p,length)) { fruit=p; return; }
        }
    }
    void render()
    {
        vector_gfx.clear(BG);
        if(cell<2) { vector_gfx.present(); return; }
        const int radius=cell*3/8;
        // A connected snake with a rounded head and tail, all via KEHMRA.
        for(int i=length-1;i>0;--i) {
            int x=cx(body[i]),y=cy(body[i]),nx=cx(body[i-1]),ny=cy(body[i-1]);
            int left=x<nx?x:nx,top=y<ny?y:ny;
            vector_gfx.rect(left-radius,top-radius,abs(nx-x)+2*radius,
                            abs(ny-y)+2*radius,BODY);
        }
        // Round each corner using circles; rects above keep the body connected.
        // On this small board a full redraw at 7 Hz is sufficient.
        vector_gfx.circle(cx(body[length-1]),cy(body[length-1]),radius,BODY);
        vector_gfx.circle(cx(body[0]),cy(body[0]),radius+1,dead?CRASH:HEAD);
        if(length<CAP) vector_gfx.circle(cx(fruit),cy(fruit),cell/3,FRUIT);
        vector_gfx.present();
    }
    void reset()
    {
        length=5;
        for(int i=0;i<length;++i) body[i]={COLS/2-i,ROWS/2};
        direction=next={1,0};
        fruit={COLS/2+3,ROWS/2}; // immediately reachable; later fruit is random
        rng^=timer.now(); if(!rng) rng=1;
        running=false; dead=false; turned=false; finger=false; swiped=false;
        last=timer.now();
        render();
    }
    void steer(int dx,int dy)
    {
        if(!dx && !dy) return;
        Point d=abs(dx)>=abs(dy)?Point{dx>0?1:-1,0}:Point{0,dy>0?1:-1};
        if(!turned && !(d.x==-direction.x && d.y==-direction.y)) {
            next=d;
            turned=true;
        }
        if(!running && !dead) { running=true; last=timer.now(); }
    }
    void step()
    {
        direction=next; turned=false;
        Point p{body[0].x+direction.x,body[0].y+direction.y};
        bool eat=equal(p,fruit);
        if(p.x<0||p.x>=COLS||p.y<0||p.y>=ROWS||
           occupied(p,length-(eat?0:1))) {
            dead=true; running=false; render(); return;
        }
        if(eat) ++length;
        for(int i=length-1;i>0;--i) body[i]=body[i-1];
        body[0]=p;
        if(eat) { speaker.tone(196); spawn(); }
        render();
    }
public:
    void setup() override
    {
        cell=display.width()/COLS;
        if(display.height()/ROWS<cell) cell=display.height()/ROWS;
        ox=(display.width()-COLS*cell)/2; oy=(display.height()-ROWS*cell)/2;
        reset();
    }
    void resume() override { last=timer.now(); finger=false; }
    void loop() override
    {
        if(!running) return;
        unsigned now=timer.now();
        if(now-last>=STEP) { last=now; step(); } // no catch-up burst after backgrounding
    }
    bool event(const Event& e) override
    {
        if(e.state==TouchState::Down) {
            if(dead) reset();
            start_x=e.x; start_y=e.y; finger=true; swiped=false;
        } else if(e.state==TouchState::Cancel) {
            finger=false;
        } else if(finger) {
            int dx=e.x-start_x,dy=e.y-start_y;
            if(!swiped && (abs(dx)>cell/2 || abs(dy)>cell/2)) {
                steer(dx,dy); swiped=true;
            }
            if(e.state==TouchState::Up) {
                if(!swiped) {
                    if(!running) { running=true; last=timer.now(); }
                    else steer(e.x-cx(body[0]),e.y-cy(body[0]));
                }
                finger=false;
            }
        }
        return true;
    }
};
APP_REGISTER("snake",Snake);
