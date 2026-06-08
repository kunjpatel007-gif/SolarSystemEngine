#define _USE_MATH_DEFINES
#include <iostream>
#include <cmath>
#include <chrono>
#include <ctime>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <optional>
#include <random>
#include <SFML/Graphics.hpp>

#define G 1
using namespace std;

auto start_time = chrono::steady_clock::now();
float getcurr(){
    auto now=chrono::steady_clock::now();
    chrono::duration<float> elapsed = now-start_time;
    return elapsed.count();
}
typedef struct coords{ double x; double y; }coords;
namespace Sun{ const double m=10000000; const double x=0; const double y=0; }

class CelestialBody{
protected:
    double m,r,dist,v,w;
public:
    CelestialBody(double m,double r,double dist,double v):m(m),r(r),dist(dist),v(v),w(v/dist){}
};
class Planet:protected CelestialBody{
protected:
    double x,y,theta;
public:
    Planet(double m,double r,double dist,double v,double theta):CelestialBody(m,r,dist,v),theta(theta),x(0),y(0){}

    coords getCoorAt(double t) const {
        coords c;
        c.x = dist*cos(theta + w*t);
        c.y = dist*sin(theta + w*t);
        return c;
    }
    coords getCoor(){
        double t = getcurr();
        x = dist*cos(theta + w*t);
        y = dist*sin(theta + w*t);
        coords c; c.x=x; c.y=y;
        return c;
    }

    double gravityfield(){ return dist*pow(m/Sun::m,0.4); }
    friend int main();
    friend class Ship;
};

typedef struct gravityvector{ double gx,gy; }gv;

class Ship{
protected:
    double x,y,vx,vy,f,b,T;
public:
    Ship(double x,double y,double vx,double vy,double f,double b,double T):x(x),y(y),vx(vx),vy(vy),f(f),b(b),T(T){}
    gv GV(Planet planets[], double simTime){
        int idx=-1;
        for(int i=0;i<8;i++){
            coords pc = planets[i].getCoorAt(simTime);
            double gf = planets[i].gravityfield();
            double dx = x - pc.x, dy = y - pc.y;
            if(gf*gf >= dx*dx + dy*dy){ idx=i; break; }
        }
        double d,ag,ang;
        if(idx==-1){
            d = sqrt(x*x + y*y);
            ag = Sun::m/(d*d);
            ang = atan2(-y,-x);
        } else {
            coords pc = planets[idx].getCoorAt(simTime);
            double dx = pc.x-x, dy = pc.y-y;
            d = sqrt(dx*dx + dy*dy);
            ag = planets[idx].m/(d*d);
            ang = atan2(dy,dx);
        }
        gv g; g.gx=ag*cos(ang); g.gy=ag*sin(ang);
        return g;
    }

    void motion(double burnAngleDeg, Planet planets[], double delT,double& burn_timer, double simTime){
        double tx=0,ty=0;
        if(burn_timer>0 && f>0){
            double rad = burnAngleDeg * M_PI / 180.0;
            tx = T*cos(rad);
            ty = T*sin(rad);
            burn_timer -= delT;
            f -= b*delT;
        }
        gv g = GV(planets, simTime);
        double ax = g.gx+tx, ay = g.gy+ty;
        vx += ax*delT; vy += ay*delT;
        x  += vx*delT; y  += vy*delT;
    }

    friend int main();
    friend class Planet;
};

// ── SFML helpers ─────────────────────────────────────────────────────────────
static const float SCALE=0.0024f;
static const float WIN_W=1280.f, WIN_H=900.f;
static const float CX=WIN_W/2.f, CY=WIN_H/2.f;

sf::Vector2f toScreen(double wx,double wy,float zoom,sf::Vector2f pan){
    return { CX+(float(wx)*SCALE*zoom)+pan.x,
             CY-(float(wy)*SCALE*zoom)+pan.y };
}
void drawOrbit(sf::RenderWindow& w,double radius,float zoom,sf::Vector2f pan,
               sf::Color col=sf::Color(60,60,60)){
    int N=360;
    sf::VertexArray va(sf::PrimitiveType::LineStrip, N+1);
    for(int i=0;i<=N;i++){
        double ang=i*2.0*M_PI/N;
        auto p=toScreen(radius*cos(ang),radius*sin(ang),zoom,pan);
        va[i].position=p; va[i].color=col;
    }
    w.draw(va);
}
void drawPlanetDot(sf::RenderWindow& w,double wx,double wy,float pr,
                   sf::Color col,float zoom,sf::Vector2f pan){
    float sr=max(2.f,pr*SCALE*zoom);
    sf::CircleShape c(sr);
    c.setFillColor(col);
    c.setOrigin({sr,sr});
    c.setPosition(toScreen(wx,wy,zoom,pan));
    w.draw(c);
}
string fmt2(double v){ ostringstream s; s<<fixed<<setprecision(2)<<v; return s.str(); }

// ─────────────────────────────────────────────────────────────────────────────
int main(){
    // Random initial angles for each planet
    mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
    uniform_real_distribution<double> angleDist(0.0, 2.0*M_PI);

    Planet planets[8]={
        Planet(3000,   60,   3200,  55.9, angleDist(rng)),
        Planet(40000,  140,  5600,  42.2, angleDist(rng)),
        Planet(50000,  150,  8000,  35.3, angleDist(rng)),
        Planet(5000,   80,  12000,  28.8, angleDist(rng)),
        Planet(1400000,500, 41600,  15.5, angleDist(rng)),
        Planet(400000, 420, 76000,  11.4, angleDist(rng)),
        Planet(125000, 250,152000,   8.1, angleDist(rng)),
        Planet(144000, 240,240000,   6.4, angleDist(rng))
    };
    const char* names[8]={"Mercury","Venus","Earth","Mars","Jupiter","Saturn","Uranus","Neptune"};
    sf::Color colors[8]={
        sf::Color(180,180,180),sf::Color(230,200,120),sf::Color(100,160,255),
        sf::Color(220,100,60), sf::Color(230,180,100),sf::Color(200,160,80),
        sf::Color(120,220,230),sf::Color(80,120,255)
    };
    float radii[8]={60,140,150,80,500,420,250,240};

    // Start near Earth (planet index 2)
    {
        const double orbitR = 10000.0;
        const double orbitV = sqrt(double(Sun::m) / orbitR);
        Ship player(orbitR, 0, 0, orbitV, 100, 1, 2.5);

        struct BurnCmd{ double burn_time; double angleDeg; };
        vector<BurnCmd> courseQueue;
        double active_burn_timer=0.0;
        double active_burn_angle=0.0; // degrees, absolute

        vector<sf::Vector2f> trajectory;
        const int TRAJ_STEPS=3000;

        auto last_time=chrono::steady_clock::now();

        sf::RenderWindow window(sf::VideoMode({(unsigned)WIN_W,(unsigned)WIN_H}),
                                "Solar System Sim");
        window.setFramerateLimit(60);

        sf::Font font;
        bool fontLoaded=false;
        for(auto& path:{
            "C:/Windows/Fonts/consola.ttf",
            "C:/Windows/Fonts/cour.ttf",
            "C:/Windows/Fonts/arial.ttf"
        }){
            if(font.openFromFile(path)){ fontLoaded=true; break; }
        }

        float zoom=1.f;
        sf::Vector2f pan(0,0);
        bool panning=false;
        sf::Vector2i panStart;
        sf::Vector2f panOrigin;
        sf::Vector2f cameraTarget(0,0); // world-space center of view

        string inputBurnTime="5.0";
        string inputAngle="0";    // degrees typed by user
        bool editingAngle=false;  // Tab toggles which field is active
        bool needRebuild=true;

        // ── trajectory builder ───────────────────────────────────────────────
        // Now passes simulated time into getCoorAt so planet positions are correct
        auto buildTrajectory=[&](){
            trajectory.clear();
            double sx=player.x, sy=player.y;
            double svx=player.vx, svy=player.vy;
            double sf_fuel=player.f;
            double sim_burn=active_burn_timer;
            double sim_angle=active_burn_angle;
            vector<BurnCmd> qcopy=courseQueue;
            double dt=2.0;
            double simT = getcurr(); // start sim from current real time

            for(int i=0;i<TRAJ_STEPS;i++){
                // Gravity: find dominant body at this sim position/time
                int idx=-1;
                for(int p=0;p<8;p++){
                    coords pc = planets[p].getCoorAt(simT);
                    double gf = planets[p].gravityfield();
                    double dx = sx - pc.x, dy = sy - pc.y;
                    if(gf*gf >= dx*dx + dy*dy){ idx=p; break; }
                }
                double d,ag,ang;
                if(idx==-1){
                    d=sqrt(sx*sx+sy*sy);
                    ag=Sun::m/(d*d);
                    ang=atan2(-sy,-sx);
                } else {
                    coords pc = planets[idx].getCoorAt(simT);
                    double dx=pc.x-sx, dy=pc.y-sy;
                    d=sqrt(dx*dx+dy*dy);
                    ag=planets[idx].m/(d*d);
                    ang=atan2(dy,dx);
                }
                double ax=ag*cos(ang), ay=ag*sin(ang);

                if(sim_burn>0 && sf_fuel>0){
                    double rad = sim_angle * M_PI / 180.0;
                    ax += player.T*cos(rad);
                    ay += player.T*sin(rad);
                    sim_burn-=dt; sf_fuel-=player.b*dt;
                } else if(!qcopy.empty()){
                    sim_burn=qcopy[0].burn_time;
                    sim_angle=qcopy[0].angleDeg;
                    qcopy.erase(qcopy.begin());
                }
                svx+=ax*dt; svy+=ay*dt;
                sx+=svx*dt; sy+=svy*dt;
                simT+=dt;
                trajectory.push_back(toScreen(sx,sy,zoom,pan));
            }
        };

        float rebuildClock=0;

        // ── main loop ─────────────────────────────────────────────────────────
        while(window.isOpen()){
            while(auto ev=window.pollEvent()){
                if(ev->is<sf::Event::Closed>()) window.close();

                if(auto* e=ev->getIf<sf::Event::MouseWheelScrolled>()){
                    float factor = e->delta>0 ? 1.15f : 0.87f;
                    
                    // Mouse position relative to screen center
                    float mx = e->position.x - CX;
                    float my = e->position.y - CY;
                    
                    // World point under cursor before zoom
                    float worldX = (mx - pan.x) / (SCALE * zoom);
                    float worldY = (my - pan.y) / (SCALE * zoom);  // no flip needed here
                    
                    zoom *= factor;
                    
                    // Recompute where that world point lands after zoom and cancel the drift
                    pan.x = mx - worldX * SCALE * zoom;
                    pan.y = my - worldY * SCALE * zoom;
                    
                    needRebuild=true;
                }
                if(auto* e=ev->getIf<sf::Event::MouseButtonPressed>()){
                    if(e->button==sf::Mouse::Button::Right){
                        panning=true;
                        panStart=sf::Vector2i(e->position.x,e->position.y);
                        panOrigin=pan;
                    }
                }
                if(auto* e=ev->getIf<sf::Event::MouseButtonReleased>()){
                    if(e->button==sf::Mouse::Button::Right){
                        panning=false; needRebuild=true;
                    }
                }
                if(auto* e=ev->getIf<sf::Event::MouseMoved>()){
                    if(panning){
                        pan=panOrigin+sf::Vector2f(
                            float(e->position.x-panStart.x),
                            float(e->position.y-panStart.y));
                        needRebuild=true;
                    }
                }
                if(auto* e=ev->getIf<sf::Event::KeyPressed>()){
                    using K=sf::Keyboard::Key;
                    if(e->code==K::Equal||e->code==K::Add)
                        { zoom*=1.15f; needRebuild=true; }
                    if(e->code==K::Hyphen||e->code==K::Subtract)
                        { zoom*=0.87f; needRebuild=true; }
                    if(e->code==K::R){ zoom=1.f; pan={0,0}; needRebuild=true; }

                    // Tab: switch between burn-time and angle fields
                    if(e->code==K::Tab){ editingAngle=!editingAngle; }

                    // Prograde/Retrograde shortcuts
                    if(e->code==K::P){
                        double alp=atan2(player.vy,player.vx)*180.0/M_PI;
                        inputAngle=fmt2(alp); needRebuild=true;
                    }
                    if(e->code==K::O){
                        double alp=atan2(player.vy,player.vx)*180.0/M_PI;
                        double retro=alp+180.0;
                        if(retro>180) retro-=360;
                        inputAngle=fmt2(retro); needRebuild=true;
                    }
                    if(e->code==K::N){
                        // Normal (90 deg from prograde, for plane changes)
                        double alp=atan2(player.vy,player.vx)*180.0/M_PI;
                        inputAngle=fmt2(alp+90.0); needRebuild=true;
                    }

                    if(e->code==K::Enter){
                        try{
                            double bt=stod(inputBurnTime);
                            double ba=stod(inputAngle);
                            if(bt>0){
                                if(active_burn_timer<=0&&courseQueue.empty()){
                                    active_burn_timer=bt;
                                    active_burn_angle=ba;
                                } else {
                                    courseQueue.push_back({bt,ba});
                                }
                                needRebuild=true;
                            }
                        }catch(...){}
                    }
                    if(e->code==K::C){
                        courseQueue.clear(); active_burn_timer=0; needRebuild=true;
                    }
                    if(e->code==K::Backspace){
                        if(editingAngle){ if(!inputAngle.empty()) inputAngle.pop_back(); }
                        else            { if(!inputBurnTime.empty()) inputBurnTime.pop_back(); }
                    }
                }
                if(auto* e=ev->getIf<sf::Event::TextEntered>()){
                    char c=(char)e->unicode;
                    bool valid = (c>='0'&&c<='9') || c=='.' || c=='-';
                    if(valid){
                        if(editingAngle) inputAngle+=c;
                        else             inputBurnTime+=c;
                    }
                }
            }

            // ── physics ──────────────────────────────────────────────────────
            auto current_time=chrono::steady_clock::now();
            chrono::duration<double> elapsed=current_time-last_time;
            double delT=elapsed.count();
            last_time=current_time;

            for(int i=0;i<8;i++) planets[i].getCoor();

            if(active_burn_timer<=0&&!courseQueue.empty()){
                active_burn_timer=courseQueue[0].burn_time;
                active_burn_angle=courseQueue[0].angleDeg;
                courseQueue.erase(courseQueue.begin());
                needRebuild=true;
            }

            double simNow = getcurr();
            player.motion(active_burn_angle, planets, delT, active_burn_timer, simNow);

            rebuildClock+=delT;
            if(needRebuild||rebuildClock>1.0f){
                buildTrajectory(); needRebuild=false; rebuildClock=0;
            }

            // ── draw ─────────────────────────────────────────────────────────
            window.clear(sf::Color(10,10,15));

            double orbitR[8]={3200,5600,8000,12000,41600,76000,152000,240000};
            for(int i=0;i<8;i++) drawOrbit(window,orbitR[i],zoom,pan);

            if(trajectory.size()>1){
                sf::VertexArray tva(sf::PrimitiveType::LineStrip,trajectory.size());
                for(size_t i=0;i<trajectory.size();i++){
                    tva[i].position=trajectory[i];
                    float alpha=50.f+150.f*(1.f-float(i)/trajectory.size());
                    tva[i].color=sf::Color(255,200,50,(uint8_t)alpha);
                }
                window.draw(tva);
            }

            drawPlanetDot(window,0,0,1000,sf::Color(255,220,50),zoom,pan);

            for(int i=0;i<8;i++){
                coords c=planets[i].getCoor();
                drawPlanetDot(window,c.x,c.y,radii[i],colors[i],zoom,pan);
                if(fontLoaded){
                    auto p=toScreen(c.x,c.y,zoom,pan);
                    sf::Text lbl(font, names[i], 11);
                    lbl.setFillColor(sf::Color(200,200,200));
                    lbl.setPosition({p.x+4,p.y-8});
                    window.draw(lbl);
                }
            }

            {
                auto sp=toScreen(player.x,player.y,zoom,pan);
                sf::CircleShape sh(4,3);
                sh.setFillColor(sf::Color(0,255,180));
                sh.setOrigin({4.f,4.f});
                sh.setPosition(sp);
                double ang=atan2(player.vy,player.vx)*180.0/M_PI;
                sh.setRotation(sf::degrees((float)ang-90.f));
                window.draw(sh);

                double speed=sqrt(player.vx*player.vx+player.vy*player.vy);
                if(speed>0){
                    float arrowLen=30.f;
                    sf::Vertex line[2];
                    line[0].position=sp;
                    line[0].color=sf::Color(0,255,100,180);
                    line[1].position={sp.x+(float)(player.vx/speed)*arrowLen,
                                       sp.y-(float)(player.vy/speed)*arrowLen};
                    line[1].color=sf::Color(0,255,100,60);
                    window.draw(line,2,sf::PrimitiveType::Lines);
                }
            }

            // ── HUD ──────────────────────────────────────────────────────────
            if(fontLoaded){
                sf::RectangleShape panel(sf::Vector2f(370,255));
                panel.setFillColor(sf::Color(0,0,0,170));
                panel.setPosition({10.f,10.f});
                window.draw(panel);

                auto txt=[&](const string& s,float x,float y,
                             sf::Color col=sf::Color::White,unsigned sz=12){
                    sf::Text t(font,s,sz);
                    t.setFillColor(col);
                    t.setPosition({x,y});
                    window.draw(t);
                };

                txt("=== SHIP ===",18,18,sf::Color(0,255,180),13);
                txt("Pos  x:"+fmt2(player.x)+"  y:"+fmt2(player.y),18,36);
                txt("Vel  x:"+fmt2(player.vx)+" y:"+fmt2(player.vy),18,52);
                double speed=sqrt(player.vx*player.vx+player.vy*player.vy);
                txt("Speed: "+fmt2(speed)+" U/s",18,68);
                txt("Prograde angle: "+fmt2(atan2(player.vy,player.vx)*180.0/M_PI)+" deg",18,84,
                    sf::Color(180,255,180));
                txt("Fuel:  "+fmt2(player.f),18,100,
                    player.f>20?sf::Color::White:sf::Color(255,80,80));
                string burnStatus=active_burn_timer>0
                    ?"BURNING  t-"+fmt2(active_burn_timer)+"s  ang:"+fmt2(active_burn_angle)+"deg"
                    :"COASTING";
                txt(burnStatus,18,116,
                    active_burn_timer>0?sf::Color(255,200,0):sf::Color(180,180,180));
                txt("Queue: "+to_string(courseQueue.size())+" burn(s)",18,132);

                txt("=== COURSE PLANNER ===",18,156,sf::Color(100,200,255),13);
                sf::Color btCol = !editingAngle ? sf::Color(255,255,100) : sf::Color::White;
                sf::Color angCol = editingAngle  ? sf::Color(255,255,100) : sf::Color::White;
                txt("Burn time (Tab to select): ["+inputBurnTime+"]",18,174,btCol);
                txt("Burn angle deg (0=+X):     ["+inputAngle+"]",18,190,angCol);
                txt("P=prograde  O=retrograde  N=normal",18,208,sf::Color(160,200,160),11);
                txt("Enter=queue  C=clear  R=reset view",18,222,sf::Color(160,160,160),11);
                txt("+/- scroll=zoom  MMB drag=pan",18,236,sf::Color(160,160,160),11);
            }

            window.display();
        }
    }
    return 0;
}