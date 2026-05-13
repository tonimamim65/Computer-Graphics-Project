#include<windows.h>
#include<GL/glut.h>
#include<math.h>
#include<cstdlib>
#include<ctime>

float cloudX = 0.0;
float boatX = 350;
int isDay = 1;
int isEvening = 0;
float waterFlow = 0.0f;
float swingAngle = 0.0f;
float swingDir   = 1.0f;
float ballX = 282.0f;
float ballY = 357.0f;
float ballSpeedX = 1.5f;
float ballSpeedY = 0.0f;
float ballGravity = -0.15f;
bool ballBouncing = true;
float balloonX = 320.0f;
float balloonY = 545.0f;
float balloonDir = 1.0f;

// ── DUCKS ──────────────────────────────────────────────────────────────────
struct Duck {
    float x;        // current x position
    float y;        // y position on the river (slight vertical spread)
    float speed;    // horizontal speed (positive = right, negative = left)
    float bobPhase; // phase offset for up-down bob
    float wingPhase;// phase for wing flap
};

Duck ducks[3];

void initDucks()
{
    ducks[0].x = 120.0f;  ducks[0].y = 448.0f; ducks[0].speed =  0.55f;
    ducks[0].bobPhase  = 0.0f;  ducks[0].wingPhase = 0.0f;

    ducks[1].x = 400.0f;  ducks[1].y = 444.0f; ducks[1].speed = -0.40f;
    ducks[1].bobPhase  = 2.1f;  ducks[1].wingPhase = 1.0f;

    ducks[2].x = 650.0f;  ducks[2].y = 450.0f; ducks[2].speed =  0.65f;
    ducks[2].bobPhase  = 4.2f;  ducks[2].wingPhase = 2.5f;
}

// Draw one yellow duck centred at (cx, cy), facing right if speed>0, left if speed<0
void drawDuck(float cx, float cy, float speed, float wingPhase)
{
    int fr = (speed >= 0.0f) ? 1 : -1;   // facing direction: +1 right, -1 left

    // ── Water ripple (draw first so duck sits on top) ──
    glColor3f(0.25f, 0.6f, 1.0f);
    glLineWidth(1.2f);
    glBegin(GL_LINE_STRIP);
    for(int i = 0; i <= 24; i++){
        float t = (float)i / 24.0f * 3.1416f;
        glVertex2f(cx - 14.0f + i * 1.17f, cy - 5.5f + sin(t) * 1.8f);
    }
    glEnd();

    // ── Body — large yellow ellipse, lower half submerged look ──
    glColor3f(1.0f, 0.88f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(cx + 14.0f * cos(t), cy + 8.0f * sin(t));
    }
    glEnd();

    // ── Wing highlight (slightly darker yellow arc on body) ──
    float wob = sin(wingPhase) * 1.5f;
    glColor3f(0.95f, 0.75f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 180; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(cx + fr * 2.0f + 10.0f * cos(t),
                   cy + 1.0f + wob + 6.0f * sin(t));
    }
    glEnd();

    // ── Tail bump ──
    glColor3f(1.0f, 0.88f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 90; i <= 270; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(cx - fr * 12.0f + 5.0f * cos(t),
                   cy + 4.0f + 5.0f * sin(t));
    }
    glEnd();

    // ── Neck ──
    float nx = cx + fr * 11.0f;
    float ny = cy + 7.0f;
    glColor3f(1.0f, 0.88f, 0.0f);
    glBegin(GL_POLYGON);
    glVertex2f(nx - fr * 3.0f, cy + 5.0f);
    glVertex2f(nx + fr * 3.0f, cy + 5.0f);
    glVertex2f(nx + fr * 4.0f, ny + 6.0f);
    glVertex2f(nx - fr * 2.0f, ny + 6.0f);
    glEnd();

    // ── Head — round yellow circle ──
    float hx = cx + fr * 13.0f;
    float hy = cy + 14.0f;
    glColor3f(1.0f, 0.88f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(hx + 6.5f * cos(t), hy + 6.5f * sin(t));
    }
    glEnd();

    // ── Eye — small black dot ──
    glColor3f(0.05f, 0.05f, 0.05f);
    float ex = hx + fr * 2.8f;
    float ey = hy + 1.5f;
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(ex + 1.5f * cos(t), ey + 1.5f * sin(t));
    }
    glEnd();

    // ── Beak — flat orange triangle ──
    glColor3f(1.0f, 0.5f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(hx + fr * 6.0f,  hy + 1.0f);
    glVertex2f(hx + fr * 12.5f, hy + 0.0f);
    glVertex2f(hx + fr * 6.0f,  hy - 2.5f);
    glEnd();
    // beak lower jaw line
    glColor3f(0.8f, 0.35f, 0.0f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(hx + fr * 6.5f,  hy - 0.5f);
    glVertex2f(hx + fr * 12.0f, hy - 0.5f);
    glEnd();
}

void drawDucks()
{
    if(!isDay) return;   // only visible during daytime
    for(int i = 0; i < 3; i++){
        float bob = sin(ducks[i].bobPhase) * 1.5f;
        drawDuck(ducks[i].x, ducks[i].y + bob, ducks[i].speed, ducks[i].wingPhase);
    }
}
// ───────────────────────────────────────────────────────────────────────────

// ───────────────────────────────────────────────────────────────────────────

// ── FALLING LEAVES ─────────────────────────────────────────────────────────
struct Leaf {
    float x, y;
    float speed;
    float wobble;
    float wobbleSpeed;
    float size;
    float alpha;
};

const int MAX_LEAVES = 40;
Leaf leaves[MAX_LEAVES];

void initLeaves()
{
    for(int i = 0; i < MAX_LEAVES; i++) {
        bool leftTree = (i < MAX_LEAVES / 2);
        if(leftTree) {
            leaves[i].x = 10.0f  + (rand() % 180);
            leaves[i].y = 480.0f + (rand() % 120);
        } else {
            leaves[i].x = 620.0f + (rand() % 180);
            leaves[i].y = 530.0f + (rand() % 80);
        }
        leaves[i].speed       = 0.3f + (rand() % 10) * 0.1f;
        leaves[i].wobble      = (rand() % 628) * 0.01f;
        leaves[i].wobbleSpeed = 0.02f + (rand() % 5) * 0.01f;
        leaves[i].size        = 4.0f + (rand() % 5);
        leaves[i].alpha       = 0.7f + (rand() % 3) * 0.1f;
    }
}

void ddaLine(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float steps = (fabs(dx) > fabs(dy)) ? fabs(dx) : fabs(dy);
    float xInc = dx / steps;
    float yInc = dy / steps;
    float x = x1, y = y1;
    glBegin(GL_POINTS);
    for(int i = 0; i <= (int)steps; i++){
        glVertex2f(x, y);
        x += xInc;
        y += yInc;
    }
    glEnd();
}
// ───────────────────────────────────────────────────────────────────────────

// ── COLOUR HELPER ──────────────────────────────────────────────────────────
// setColor now understands three modes: day / evening / night
void setColor(float r, float g, float b)
{
    if(isDay)
        glColor3f(r, g, b);
    else if(isEvening)
        // Warm dusk tint: multiply by a warm amber factor
        glColor3f(r * 0.75f, g * 0.58f, b * 0.38f);
    else
        glColor3f(r * 0.35f, g * 0.35f, b * 0.35f);
}

void setLampLightColor()
{
    if(isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else if(isEvening)
        glColor3f(1.0f, 0.75f, 0.2f);   // warm amber glow at dusk
    else
        glColor3f(1.0f, 0.9f, 0.3f);
}
// ───────────────────────────────────────────────────────────────────────────

void init(void)
{
    glClearColor(0.0,0.0,0.0,0.0);
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(0.0,800.0,0.0,600.0);
}

// ── SKY ────────────────────────────────────────────────────────────────────
void drawSky()
{
    if(isDay) {
        glColor3f(0.5f, 0.8f, 1.0f);
        glBegin(GL_POLYGON);
            glVertex2i(0,600); glVertex2i(800,600);
            glVertex2i(800,0); glVertex2i(0,0);
        glEnd();
    } else if(isEvening) {
        // Gradient-like dusk sky: deep orange near horizon, purple-blue at top
        // Approximate with two quads blended top-to-bottom
        glBegin(GL_POLYGON);
            glColor3f(0.18f, 0.12f, 0.35f);   // deep purple-blue at top
            glVertex2i(0,600);
            glVertex2i(800,600);
            glColor3f(0.95f, 0.45f, 0.1f);    // warm orange at horizon
            glVertex2i(800,430);
            glVertex2i(0,430);
        glEnd();
        glBegin(GL_POLYGON);
            glColor3f(0.95f, 0.45f, 0.1f);    // orange at top of lower band
            glVertex2i(0,430);
            glVertex2i(800,430);
            glColor3f(0.85f, 0.28f, 0.05f);   // deeper red-orange at bottom
            glVertex2i(800,0);
            glVertex2i(0,0);
        glEnd();
    } else {
        glColor3f(0.0f, 0.0f, 0.2f);
        glBegin(GL_POLYGON);
            glVertex2i(0,600); glVertex2i(800,600);
            glVertex2i(800,0); glVertex2i(0,0);
        glEnd();
    }
}
// ───────────────────────────────────────────────────────────────────────────

void drawHotAirBalloon()
{
    // ── Balloon body ──
    setColor(1.0f, 0.3f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(balloonX + 12 * cos(t), balloonY + 15 * sin(t));
    }
    glEnd();

    setColor(1.0f, 1.0f, 0.0f);
    for(int s = 0; s < 6; s++){
        float startA = s * 60.0f;
        float endA   = startA + 30.0f;
        glBegin(GL_POLYGON);
        glVertex2f(balloonX, balloonY);
        for(int i = (int)startA; i <= (int)endA; i++){
            float t = i * 3.1416f / 180.0f;
            glVertex2f(balloonX + 12 * cos(t), balloonY + 15 * sin(t));
        }
        glEnd();
    }

    setColor(0.6f, 0.15f, 0.0f);
    glBegin(GL_POLYGON);
    for(int i = 180; i <= 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(balloonX + 12 * cos(t), balloonY + 3 * sin(t));
    }
    glEnd();

    setColor(0.3f, 0.2f, 0.1f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(balloonX - 6,  balloonY - 15); glVertex2f(balloonX - 4,  balloonY - 22);
    glVertex2f(balloonX + 6,  balloonY - 15); glVertex2f(balloonX + 4,  balloonY - 22);
    glVertex2f(balloonX - 2,  balloonY - 15); glVertex2f(balloonX - 2,  balloonY - 22);
    glVertex2f(balloonX + 2,  balloonY - 15); glVertex2f(balloonX + 2,  balloonY - 22);
    glEnd();

    setColor(0.6f, 0.4f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(balloonX - 5,  balloonY - 22); glVertex2f(balloonX + 5,  balloonY - 22);
    glVertex2f(balloonX + 4,  balloonY - 27); glVertex2f(balloonX - 4,  balloonY - 27);
    glEnd();

    setColor(0.4f, 0.25f, 0.05f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(balloonX - 5, balloonY - 22); glVertex2f(balloonX + 5, balloonY - 22);
    glEnd();

    setColor(0.35f, 0.2f, 0.05f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(balloonX - 4, balloonY - 24); glVertex2f(balloonX + 4, balloonY - 24);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(balloonX,     balloonY - 22); glVertex2f(balloonX,     balloonY - 27);
    glEnd();

    if(isDay)        glColor3f(1.0f, 0.6f, 0.0f);
    else if(isEvening) glColor3f(1.0f, 0.55f, 0.0f);
    else             glColor3f(0.35f, 0.175f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(balloonX,     balloonY - 14);
    glVertex2f(balloonX - 2, balloonY - 18);
    glVertex2f(balloonX + 2, balloonY - 18);
    glEnd();
}

// ── SUN / MOON ─────────────────────────────────────────────────────────────
void drawSunMoon()
{
    float cx, cy, r = 25;

    if(isDay) {
        cx = 550; cy = 560;
        glColor3f(1.0f, 1.0f, 0.0f);
    } else if(isEvening) {
        // Large setting sun low on the right horizon
        cx = 700; cy = 440;
        r  = 35;
        glColor3f(1.0f, 0.35f, 0.0f);
    } else {
        cx = 550; cy = 560;
        glColor3f(0.85f, 0.85f, 0.85f);
    }

    glBegin(GL_POLYGON);
    for(int i = 0; i < 360; i++){
        float t = i * 3.1416f / 180.0f;
        glVertex2f(cx + r * cos(t), cy + r * sin(t));
    }
    glEnd();

    // Evening: add a soft glow halo
    if(isEvening) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.5f, 0.0f, 0.18f);
        glBegin(GL_POLYGON);
        for(int i = 0; i < 360; i++){
            float t = i * 3.1416f / 180.0f;
            glVertex2f(cx + (r + 22) * cos(t), cy + (r + 22) * sin(t));
        }
        glEnd();
        glDisable(GL_BLEND);
    }
}
// ───────────────────────────────────────────────────────────────────────────

// ── STARS ──────────────────────────────────────────────────────────────────
void drawStars()
{
    if(isDay) return;

    if(isEvening) {
        // Only a few faint stars visible at dusk
        glColor3f(0.9f, 0.85f, 0.7f);
        glPointSize(1.5f);
        glBegin(GL_POINTS);
        for(int i = 0; i < 30; i++)
            glVertex2i((i * 79 + 50) % 800, 510 + (i * 31) % 90);
        glEnd();
    } else {
        glColor3f(1,1,1);
        glPointSize(2);
        glBegin(GL_POINTS);
        for(int i = 0; i < 120; i++)
            glVertex2i((i * 37) % 800, 480 + (i * 53) % 120);
        glEnd();
    }
}
// ───────────────────────────────────────────────────────────────────────────

void drawCloud(float x, float y)
{
    float r = 12;
    for(int c = 0; c < 3; c++){
        float cx = x + c * 18;
        glBegin(GL_POLYGON);
        for(int i = 0; i < 360; i++){
            float t = i * 3.1416f / 180.0f;
            glVertex2f(cx + r * cos(t), y + r * sin(t));
        }
        glEnd();
    }
}

// ── CLOUDS ─────────────────────────────────────────────────────────────────
void drawClouds()
{
    if(isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else if(isEvening)
        glColor3f(0.95f, 0.62f, 0.35f);   // warm peach-orange clouds at dusk
    else
        glColor3f(0.35f, 0.35f, 0.35f);

    drawCloud(cloudX,     540);
    drawCloud(cloudX-200, 560);
    drawCloud(cloudX-400, 520);
}
// ───────────────────────────────────────────────────────────────────────────

void drawBirds()
{
    if(!isDay && !isEvening) return;
    if(isEvening) glColor3f(0.15f, 0.08f, 0.05f);
    else          glColor3f(0,0,0);

    glPointSize(1.5f);
    for(int i = 0; i < 5; i++){
        int x = 100 + i * 80, y = 540 + (i % 2) * 15;
        ddaLine(x,    y,     x+8,  y+8);
        ddaLine(x+8,  y+8,   x+16, y);
    }
    glPointSize(1.0f);
}

// ── BUILDINGS ──────────────────────────────────────────────────────────────
void drawBuildings()
{
    int x = 0;
    while(x < 800){
        int w = 25, h = 20 + (x % 3) * 8;
        if((x/25) % 3 == 0)      setColor(0.9f, 0.3f, 0.3f);
        else if((x/25) % 3 == 1) setColor(0.3f, 0.3f, 0.9f);
        else                     setColor(0.9f, 0.8f, 0.2f);
        glBegin(GL_POLYGON);
            glVertex2i(x,470);     glVertex2i(x+w,470);
            glVertex2i(x+w,470+h); glVertex2i(x,470+h);
        glEnd();

        for(int wx = x+4; wx < x+w-4; wx += 6)
            for(int wy = 475; wy < 470+h-5; wy += 8){
                // Evening windows glow warm yellow-orange
                if(isEvening)       glColor3f(1.0f, 0.82f, 0.3f);
                else if(isDay)      glColor3f(1.0f, 1.0f, 1.0f);
                else                glColor3f(1.0f, 1.0f, 0.6f);
                glBegin(GL_POLYGON);
                    glVertex2i(wx,wy);   glVertex2i(wx+3,wy);
                    glVertex2i(wx+3,wy+4); glVertex2i(wx,wy+4);
                glEnd();
            }
        x += w;
    }
}
// ───────────────────────────────────────────────────────────────────────────

void drawRiver()
{
    // River colour changes at evening to a warm reflection
    if(isEvening) glColor3f(0.7f, 0.35f, 0.1f);
    else          setColor(0.2f, 0.6f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2i(0,470); glVertex2i(800,470);
        glVertex2i(800,430); glVertex2i(0,430);
    glEnd();
    setColor(0,0,0);
    glBegin(GL_POLYGON);
        glVertex2i(0,470);  glVertex2i(800,470);
        glVertex2i(800,473); glVertex2i(0,473);
    glEnd();
    glBegin(GL_POLYGON);
        glVertex2i(0,427);  glVertex2i(800,427);
        glVertex2i(800,430); glVertex2i(0,430);
    glEnd();
}

void drawFence()
{
    int bY=430, tY=445;
    setColor(0.1f,0.1f,0.1f);
    glPointSize(3.0f);

    // Bottom horizontal rail
    ddaLine(0, bY, 800, bY);

    // Top horizontal rail
    ddaLine(0, tY, 800, tY);

    // Vertical pickets every 25 pixels
    for(int x = 0; x <= 800; x += 25)
        ddaLine(x, bY, x, tY);

    glPointSize(1.0f);
}

void drawBoat()
{
    float y=450;
    setColor(0.5f,0.2f,0.1f);
    glBegin(GL_POLYGON);
        glVertex2f(boatX,y);       glVertex2f(boatX+50,y);
        glVertex2f(boatX+40,y-12); glVertex2f(boatX+10,y-12);
    glEnd();
    setColor(1,1,1);
    glBegin(GL_TRIANGLES);
        glVertex2f(boatX+25,y);
        glVertex2f(boatX+25,y+25);
        glVertex2f(boatX+40,y);
    glEnd();
}

void drawGrassPath()
{
    // Grass is more golden/amber at evening
    if(isEvening) glColor3f(0.42f, 0.48f, 0.18f);
    else          setColor(0.3f, 0.65f, 0.2f);
    glBegin(GL_POLYGON);
        glVertex2i(0,430); glVertex2i(800,430);
        glVertex2i(800,0); glVertex2i(0,0);
    glEnd();

    if(isEvening) glColor3f(0.52f, 0.36f, 0.22f);
    else          setColor(0.639f, 0.478f, 0.396f);

    glBegin(GL_POLYGON);
        glVertex2i(528,375); glVertex2i(480,393); glVertex2i(510,420);
        glVertex2i(480,430); glVertex2i(600,430); glVertex2i(666,405);
        glVertex2i(630,393); glVertex2i(678,375); glVertex2i(600,372);
    glEnd();

    glBegin(GL_POLYGON);
        glVertex2i(525,333); glVertex2i(450,351); glVertex2i(528,375);
        glVertex2i(678,375); glVertex2i(600,372); glVertex2i(660,345);
        glVertex2i(600,315); glVertex2i(663,300); glVertex2i(600,270);
        glVertex2i(429,270);
    glEnd();

    glBegin(GL_POLYGON);
        glVertex2i(102,126); glVertex2i(429,270); glVertex2i(600,270);
        glVertex2i(660,255); glVertex2i(573,225); glVertex2i(669,189);
        glVertex2i(510,150); glVertex2i(642,126);
    glEnd();

    glBegin(GL_POLYGON);
        glVertex2i(471,60);  glVertex2i(615,30);  glVertex2i(540,0);
        glVertex2i(0,0);     glVertex2i(0,90);    glVertex2i(102,126);
        glVertex2i(642,126);
    glEnd();

    if(isEvening) glColor3f(0.38f, 0.22f, 0.18f);
    else          setColor(0.431f, 0.29f, 0.29f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2i(553,430); glVertex2i(486,390);
    glVertex2i(639,415); glVertex2i(90,0);
    glVertex2i(664,405); glVertex2i(493,405);
    glVertex2i(527,375); glVertex2i(676,375);
    glVertex2i(523,333); glVertex2i(635,333);
    glVertex2i(630,309); glVertex2i(300,0);
    glVertex2i(612,276); glVertex2i(436,276);
    glVertex2i(612,210); glVertex2i(294,210);
    glVertex2i(612,210); glVertex2i(570,165);
    glVertex2i(555,144); glVertex2i(480,63);
    glVertex2i(476,59);  glVertex2i(423,0);
    glVertex2i(640,126); glVertex2i(102,126);
    glVertex2i(615,30);  glVertex2i(0,30);
    glEnd();
}

void circle(GLfloat rx, GLfloat ry, GLfloat cx, GLfloat cy)
{
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 360; i++){
        float angle = i * 3.1416f / 180.0f;
        glVertex2f(rx * cos(angle) + cx, ry * sin(angle) + cy);
    }
    glEnd();
}

void half_circle(GLfloat rx, GLfloat ry, GLfloat cx, GLfloat cy)
{
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 180; i++){
        float angle = i * 3.1416f / 180.0f;
        glVertex2f(rx * cos(angle) + cx, ry * sin(angle) + cy);
    }
    glEnd();
}

void halfcircle(GLfloat rx, GLfloat ry, GLfloat cx, GLfloat cy)
{
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy);
    for (int i = 180; i <= 360; i++){
        float angle = i * 3.1416f / 180.0f;
        glVertex2f(rx * cos(angle) + cx, ry * sin(angle) + cy);
    }
    glEnd();
}

void drawbush1()
{
    setColor(0.067f, 0.471f, 0.263f);
    circle(9,9,717,486);   circle(12,12,708,470); circle(12,12,725,470);
    circle(15,15,702,453); circle(15,15,725,453); circle(15,15,730,453);
    circle(15,15,693,433); circle(15,15,720,433); circle(15,15,739,433);
    circle(18,12,687,414); circle(18,15,714,414); circle(18,12,745,414);
    circle(21,21,684,390); circle(12,12,695,400); circle(18,21,716,390);
    circle(12,12,730,400); circle(21,21,747,390);
}

void drawbush2()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(9,9,612,435);    circle(9,10.5f,625,435); circle(9,9,639,438);
    circle(9,9,655,440);    circle(9,9,636,426);    circle(9,9,645,430);
    circle(9,9,641,437);    circle(9,9,665,435);    circle(10.5f,9,670,421);
    circle(9,10.5f,660,428); circle(9,9,663,417);   circle(9,9,647,423);
    glBegin(GL_POLYGON);
    glVertex2i(601,430); glVertex2i(639,441); glVertex2i(675,435); glVertex2i(675,405);
    glEnd();
}

void drawbush3()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(7.5f,7.5f,636,365); circle(8,8,649,365);   circle(9,9,635,370);
    circle(9,9,622,373);       circle(7.5f,7.5f,649,375); circle(7.5f,7.5f,670,360);
    circle(8,8,661,366);       circle(8,8,670,350);
    glBegin(GL_POLYGON);
    glVertex2i(615,365); glVertex2i(650,370); glVertex2i(675,345); glVertex2i(660,345);
    glEnd();
}

void drawbush4()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(9,9,606,324);    circle(7.5f,10.5f,618,332); circle(9,9,640,325);
    circle(9,9,630,319);    circle(9,9,622,320);        circle(8,8,630,335);
    circle(8,8,645,316);    circle(8,8,653,314);
    glBegin(GL_POLYGON);
    glVertex2i(600,318); glVertex2i(617,325); glVertex2i(655,313); glVertex2i(650,305);
    glEnd();
}

void drawbush5()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(7.5f,9,606,277); circle(10.5f,10.5f,620,280); circle(10.5f,10.5f,620,277);
    circle(9,9,629,274);    circle(9,9,638,271);         circle(9,9,630,285);
    circle(9,9,640,285);    circle(9,9,650,271);         circle(9,9,655,281);
    circle(9,9,662,273);    circle(9,9,650,267);         circle(7.5f,7.5f,662,266);
    glBegin(GL_POLYGON);
    glVertex2i(600,270); glVertex2i(615,276); glVertex2i(655,265); glVertex2i(658,258);
    glEnd();
}

void drawbush6()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(9,6,519,155);        circle(10.5f,10.5f,535,155); circle(15,12,555,155);
    circle(16.5f,10.5f,575,150); circle(15,15,582,163);      circle(15,12,594,157);
    circle(15,12,596,150);      circle(15,12,599,148);       circle(15,15,620,163);
    circle(9,9,636,163);        circle(15,10.5f,635,150);    circle(15.5f,10.5f,620,140);
    circle(9,9,637,140);
    glBegin(GL_POLYGON);
    glVertex2i(519,150); glVertex2i(538,160); glVertex2i(636,142); glVertex2i(630,129);
    glEnd();
}

void drawbush7()
{
    setColor(0.404f, 0.678f, 0.302f);
    circle(7.5f,7.5f,480,431); circle(10.5f,10.5f,475,436); circle(15,12,475,425);
    circle(9.5f,9.0f,460,418); circle(8,8,463,428);
    circle(15,12,594,157);     circle(15,12,596,150);       circle(15,12,599,148);
    circle(15,15,620,163);     circle(9,9,636,163);         circle(15,10.5f,635,150);
    circle(15.5f,10.5f,620,140); circle(9,9,637,140);
    glBegin(GL_POLYGON);
    glVertex2i(519,150); glVertex2i(538,160); glVertex2i(636,142); glVertex2i(630,129);
    glEnd();
}

void drawbush8()
{
    setColor(0.067f, 0.471f, 0.263f);
    half_circle(30,30,411,0);  half_circle(30,21,450,0);  half_circle(30,24,490,0);
    half_circle(30,24,540,0);  half_circle(30,24,590,0);  half_circle(30,24,640,0);
    half_circle(30,24,690,0);  half_circle(30,24,740,0);  half_circle(30,24,790,0);
    circle(24,24,435,30);  circle(18,18,455,60);  circle(18,18,480,70);
    circle(30,30,513,80);  circle(18,18,545,90);  circle(18,18,570,100);
    circle(22,22,600,110); circle(18,18,630,110); circle(18,18,660,110);
    circle(22,22,690,120); circle(22,22,720,130); circle(22,22,750,120);
    circle(22,22,780,130); circle(24,24,480,50);  circle(30,30,480,40);
    circle(30,30,513,40);  circle(30,30,545,40);  circle(30,30,580,40);
    circle(30,30,620,40);  circle(30,30,670,40);  circle(30,30,720,40);
    circle(30,30,770,40);  circle(30,30,780,40);  circle(30,30,513,50);
    circle(30,30,545,70);  circle(30,30,580,70);  circle(30,30,620,70);
    circle(30,30,670,70);  circle(30,30,720,90);  circle(30,30,770,90);
    circle(30,30,780,90);  circle(30,30,620,90);  circle(30,30,670,90);
    circle(30,30,720,70);  circle(30,30,770,70);  circle(30,30,780,70);
    circle(30,30,800,90);
}

void drawFlowerStem1(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX+8,p1y=baseY+25,p2x=baseX+3,p2y=baseY+30;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}
void drawFlowerStem2(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX-8,p1y=baseY+25,p2x=baseX+3,p2y=baseY+30;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}
void drawFlowerStem3(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX-25,p1y=baseY+42,p2x=baseX+20,p2y=baseY+47;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}
void drawFlowerStem4(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX+25,p1y=baseY+42,p2x=baseX+20,p2y=baseY+47;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}
void drawFlowerStem5(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX+45,p1y=baseY+62,p2x=baseX+40,p2y=baseY+80;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}
void drawFlowerStem6(float baseX, float baseY)
{
    setColor(0.404f,0.678f,0.302f); glLineWidth(2.0f);
    float p0x=baseX,p0y=baseY,p1x=baseX-45,p1y=baseY+62,p2x=baseX+40,p2y=baseY+75;
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=40;i++){float t=(float)i/40.0f,mt=1-t;glVertex2f(mt*mt*p0x+2*mt*t*p1x+t*t*p2x,mt*mt*p0y+2*mt*t*p1y+t*t*p2y);}
    glEnd();
}

void drawFlower(float cx, float cy, float size)
{
    setColor(0.9f,0.3f,0.4f);
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f(cx+size*cos(t),cy+size*sin(t));}
    glEnd();
    setColor(0.85f,0.25f,0.35f);
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f((cx-size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
    setColor(0.85f,0.25f,0.35f);
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f((cx+size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
    setColor(0.404f,0.678f,0.302f);
    glBegin(GL_POLYGON);
        glVertex2f(cx-size,cy); glVertex2f(cx+size,cy);
        glVertex2f(cx+size*0.7f,cy-size*0.6f); glVertex2f(cx-size*0.7f,cy-size*0.6f);
    glEnd();
}

void drawTreeBark1() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(750,315); glVertex2i(790,330); glVertex2i(800,330); glVertex2i(800,315); glEnd(); }
void drawTreeBark2() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(790,330); glVertex2i(790,450); glVertex2i(800,450); glVertex2i(800,330); glEnd(); }
void drawTreeBark3() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(790,450); glVertex2i(790,525); glVertex2i(800,525); glVertex2i(800,450); glEnd(); }

void drawTreeLeaves1()
{
    setColor(0.1f,0.5f,0.1f);
    circle(24,24,615,585); circle(18,18,620,560); circle(18,18,635,550);
    circle(30,30,620,600); circle(18,18,650,540); circle(18,18,670,530);
    circle(22,22,690,530); circle(18,18,710,530); circle(18,18,740,530);
    circle(22,22,770,540); circle(22,22,800,530);
    circle(24,24,680,570); circle(30,30,660,600); circle(30,30,690,600);
    circle(30,30,720,600); circle(30,30,750,600); circle(30,30,790,600);
    circle(30,30,650,570); circle(30,30,710,570); circle(30,30,740,560);
    circle(30,30,770,560); circle(30,30,800,560);
}

void drawTreeShade1()  { setColor(0.404f,0.678f,0.302f); circle(9,9,765,565); }
void drawTreeShade2()  { setColor(0.404f,0.678f,0.302f); circle(9,9,765,578); }
void drawTreeShade3()  { setColor(0.404f,0.678f,0.302f); circle(9,9,773,580); }
void drawTreeShade4()  { setColor(0.404f,0.678f,0.302f); circle(9,9,790,570); }
void drawTreeShade5()  { setColor(0.404f,0.678f,0.302f); circle(12,12,780,580); }
void drawTreeShade6()  { setColor(0.404f,0.678f,0.302f); circle(12,12,780,565); }

void drawTreeShade7(float cx, float cy, float size)
{
    setColor(0.404f,0.678f,0.302f);
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(cx+size*cos(t),cy+size*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f((cx-size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f((cx+size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
}

void drawTreeShade8()  { setColor(0.404f,0.678f,0.302f); circle(10,10,710,560); circle(10,10,695,555); circle(10,10,700,545); circle(10,10,715,545); }
void drawTreeShade9()  { setColor(0.404f,0.678f,0.302f); circle(10,10,650,590); circle(10,10,635,585); circle(10,10,640,575); circle(10,10,655,575); }

void drawTreeBark4()
{
    setColor(0.439f,0.322f,0.094f);
    glBegin(GL_POLYGON);
        glVertex2i(790,525); glVertex2i(772,567); glVertex2i(778,573);
        glVertex2i(793,537); glVertex2i(800,552); glVertex2i(800,525);
    glEnd();
}

void drawbush9()
{
    setColor(0.067f,0.471f,0.263f);
    half_circle(18,18,705,270); half_circle(18,30,735,270);
    half_circle(18,45,765,270); half_circle(18,60,795,270);
}

void drawgrass(float cx, float cy, float size)
{
    setColor(0.404f,0.678f,0.302f);
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f(cx+size*cos(t),cy+size*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f((cx-size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){float t=i*3.1416f/180.0f;glVertex2f((cx+size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
}

void drawWell1() { setColor(0.749f,0.659f,0.49f);  circle(70,22.5f,725,200); }
void drawWell2() { setColor(0.463f,0.835f,0.969f); circle(65,18.5f,725,200); }
void drawWell3()
{
    setColor(0.749f,0.659f,0.49f);
    glBegin(GL_QUADS);
        glVertex2i(655,200); glVertex2i(795,200); glVertex2i(795,0); glVertex2i(655,0);
    glEnd();
}
void drawWell4()
{
    setColor(0.749f,0.659f,0.49f);
    glBegin(GL_POLYGON);
    glVertex2i(720,200); glVertex2i(690,240); glVertex2i(760,240); glVertex2i(730,200);
    glEnd();
}
void drawWell5()
{
    setColor(0.749f,0.659f,0.49f);
    glBegin(GL_POLYGON);
    glVertex2i(720,240); glVertex2i(710,260); glVertex2i(740,260); glVertex2i(730,240);
    glEnd();
}
void drawWell6()
{
    setColor(0.749f,0.659f,0.49f);
    glBegin(GL_POLYGON);
    glVertex2i(720,260); glVertex2i(715,270); glVertex2i(735,270); glVertex2i(730,260);
    glEnd();
}
void drawWell7()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if(isDay)         glColor4f(0.463f,0.835f,0.969f,0.5f);
    else if(isEvening) glColor4f(0.6f,0.3f,0.1f,0.55f);
    else              glColor4f(0.1f,0.2f,0.35f,0.6f);
    glBegin(GL_POLYGON);
    for(int i=0;i<=180;i++){
        float angle=i*3.1416f/180.0f;
        float x=52*cos(angle);
        float y=78.5f*sin(angle);
        if(isDay) y+=5*sin(waterFlow+i*0.1f);
        glVertex2f(725+x,200+y);
    }
    glVertex2f(725+52,200); glVertex2f(725-52,200);
    glEnd();
    glDisable(GL_BLEND);
}

void drawbush10()
{
    setColor(0.067f,0.471f,0.263f);
    circle(10.5f,10.5f,180,173); circle(12,12,170,185);  circle(15,12,155,197);
    circle(15,12,140,209);       circle(15,12,125,221);   circle(18,18,110,233);
    circle(21,21,90,250);        circle(21,21,60,250);    circle(21,21,30,233);
    circle(21,21,15,215);        circle(21,21,0,200);     circle(21,21,0,170);
    circle(21,21,0,140);         circle(21,21,0,130);     circle(21,21,0,120);
    circle(21,21,0,112);         circle(21,21,30,123);
    circle(30,30,30,210);  circle(30,30,60,170);  circle(30,30,60,210);
    circle(30,30,90,170);  circle(30,30,90,210);  circle(30,30,120,170);
    circle(30,30,10,170);  circle(30,30,10,150);  circle(30,30,30,150);
    circle(30,30,50,140);  circle(30,30,70,155);  circle(25,25,145,170);
    circle(30,30,125,180); circle(30,30,30,150);  circle(30,30,50,140);
    glBegin(GL_POLYGON);
    glVertex2i(0,90); glVertex2i(15,120); glVertex2i(167,174); glVertex2i(183,161);
    glEnd();
}

void drawTree1() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(0,90); glVertex2i(40,135); glVertex2i(69,135); glVertex2i(96,123); glEnd(); }
void drawTree2() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(40,135); glVertex2i(40,240); glVertex2i(69,240); glVertex2i(69,135); glEnd(); }
void drawTree3() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(40,240); glVertex2i(40,360); glVertex2i(69,360); glVertex2i(69,240); glEnd(); }
void drawTree4() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(40,360); glVertex2i(40,480); glVertex2i(69,480); glVertex2i(69,360); glEnd(); }
void drawTree5()
{
    setColor(0.439f,0.322f,0.094f);
    glBegin(GL_POLYGON);
    glVertex2i(40,480); glVertex2i(30,525); glVertex2i(36,528); glVertex2i(54,486);
    glVertex2i(70,561); glVertex2i(81,564); glVertex2i(75,528); glVertex2i(108,570);
    glVertex2i(120,567); glVertex2i(69,480);
    glEnd();
}

void drawTreeLeaves2()
{
    setColor(0.1f,0.5f,0.1f);
    circle(9,6,234,596);    circle(10.5f,9,233,584);    circle(12,10.5f,228,572);
    circle(10.5f,9,227,560); circle(12,10.5f,220,548);   circle(10.5f,10.5f,205,542);
    circle(9,10.5f,195,535); circle(7.5f,12,189,530);    circle(10.5f,12,179,525);
    circle(10.5f,13.5f,167,523); circle(10.5f,12,155,525); circle(9,15,144,516);
    circle(9,15,135,507);   circle(7.5f,22.5f,125,503); circle(9,12,117,498);
    circle(7.5f,13.5f,105,490); circle(10.5f,13.5f,94,490); circle(13.5f,13.5f,80,490);
    circle(13.5f,13.5f,64,490); circle(13.5f,13.5f,48,490); circle(13.5f,13.5f,32,490);
    circle(13.5f,13.5f,18,490); circle(13.5f,13.5f,2,485);
    circle(30,30,205,580); circle(30,30,200,580); circle(30,30,170,580);
    circle(30,30,140,580); circle(30,30,110,580); circle(30,30,80,580);
    circle(30,30,50,580);  circle(30,30,30,580);  circle(30,30,0,580);
    circle(30,30,0,530);   circle(30,30,30,530);  circle(30,30,50,530);
    circle(30,30,80,530);  circle(30,30,110,530); circle(30,30,140,530);
    circle(30,30,170,560); circle(30,30,110,520); circle(30,30,0,520);
}

void drawTreeShade10()
{
    setColor(0.404f,0.678f,0.302f);
    circle(9,13.5f,127,557);   circle(15,13.5f,125,555); circle(15,13.5f,135,575);
    circle(15,13.5f,135,560);  circle(15,13.5f,112,578); circle(15,13.5f,95,572);
    circle(15,13.5f,95,590);   circle(15,13.5f,112,590); circle(15,15,55,565);
    circle(15,13.5f,75,565);   circle(15,15,65,580);     circle(15,15,75,590);
}

void drawTreeShade11()
{
    setColor(0.404f,0.678f,0.302f);
    circle(13.5f,10.5f,35,542); circle(12,12,30,535);   circle(12,15,20,535);
    circle(12,15,5,530);        circle(15,15,5,545);    circle(12,15,5,560);
    circle(15,15,20,560);
}

void drawTreeShade12(float cx, float cy, float size)
{
    setColor(0.404f,0.678f,0.302f);
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(cx+size*cos(t),cy+size*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f((cx-size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
    glBegin(GL_POLYGON);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f((cx+size*0.8f)+size*0.7f*cos(t),cy+size*0.7f*sin(t));}
    glEnd();
}

void drawbush11()
{
    setColor(0.067f,0.471f,0.263f);
    half_circle(9,36,9,390);   half_circle(12,51,24,390);
    half_circle(12,66,40,390); half_circle(12,51,60,390);
    half_circle(9,36,76,390);
}

void drawTree6() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(411,411); glVertex2i(417,417); glVertex2i(423,417); glVertex2i(429,411); glEnd(); }
void drawTree7() { setColor(0.439f,0.322f,0.094f); glBegin(GL_POLYGON); glVertex2i(417,417); glVertex2i(417,459); glVertex2i(423,456); glVertex2i(423,417); glEnd(); }
void drawTree8()
{
    setColor(0.439f,0.322f,0.094f);
    glBegin(GL_POLYGON);
    glVertex2i(417,453); glVertex2i(414,458); glVertex2i(417,461); glVertex2i(420,452);
    glVertex2i(432,480); glVertex2i(435,474); glVertex2i(423,456);
    glEnd();
}

void drawTreeLeaves3()
{
    setColor(0.1f,0.5f,0.1f);
    circle(9,9,399,456);    circle(9,9,399,466);    circle(8.5f,8.5f,410,466);
    circle(9,9,410,476);    circle(9,9,399,476);    circle(9,9,430,486);
    circle(9,9,410,486);    circle(7.5f,12,430,476); circle(9,9,430,466);
    circle(7.5f,12,418,474); circle(9,9,418,496);   circle(9,9,410,493);
    circle(9,9,400,490);    circle(9,9,405,500);    circle(9,9,435,496);
    circle(9,9,420,500);    circle(9,9,445,493);    circle(9,9,445,482);
    circle(9,9,445,471);    circle(9,9,445,460);    circle(9,9,418,510);
    circle(9,9,435,505);    circle(9,9,435,485);
}

void drawStall1() { setColor(1,0,0); glBegin(GL_POLYGON); glVertex2i(78,405); glVertex2i(96,432); glVertex2i(150,432); glVertex2i(168,405); glEnd(); }
void drawStall2()
{
    setColor(0.988f,0.945f,0.298f);
    glBegin(GL_POLYGON);
    glVertex2i(84,354); glVertex2i(84,405); glVertex2i(162,405); glVertex2i(162,354);
    glEnd();
}
void drawStall3()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.463f,0.835f,0.969f,0.4f);
    glBegin(GL_POLYGON);
        glVertex2i(90,378); glVertex2i(90,399); glVertex2i(156,399); glVertex2i(156,378);
    glEnd();
    glDisable(GL_BLEND);
}
void drawStall4() { setColor(1,0,0); glBegin(GL_POLYGON); glVertex2i(90,360); glVertex2i(90,372); glVertex2i(156,372); glVertex2i(156,360); glEnd(); }
void drawStall5() { setColor(0.859f,0.424f,0.09f); half_circle(7.5f,12,143,378); }
void drawStall6()
{
    setColor(0.89f,0.792f,0.145f);
    glBegin(GL_LINES);
    glVertex2i(102,432); glVertex2i(93,405);
    glVertex2i(114,432); glVertex2i(108,405);
    glVertex2i(126,432); glVertex2i(126,405);
    glVertex2i(138,432); glVertex2i(144,405);
    glVertex2i(150,432); glVertex2i(159,405);
    glEnd();
}

// ── LAMP GLOW (evening only) ───────────────────────────────────────────────
void drawLampGlow(float cx, float cy, float radius)
{
    if(!isEvening) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.75f, 0.2f, 0.18f);
    glBegin(GL_POLYGON);
    for(int i=0;i<360;i++){
        float t=i*3.1416f/180.0f;
        glVertex2f(cx+radius*cos(t), cy+radius*sin(t));
    }
    glEnd();
    glDisable(GL_BLEND);
}
// ───────────────────────────────────────────────────────────────────────────

void drawLamp1() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(747,339); glVertex2i(747,345); glVertex2i(768,345); glVertex2i(768,339); glEnd(); }
void drawLamp2() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(753,345); glVertex2i(753,480); glVertex2i(762,480); glVertex2i(762,345); glEnd(); }
void drawLamp3() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(747,474); glVertex2i(747,480); glVertex2i(768,480); glVertex2i(768,474); glEnd(); }
void drawLamp4()
{
    setLampLightColor();
    glBegin(GL_POLYGON);
    glVertex2i(747,480); glVertex2i(741,495); glVertex2i(774,495); glVertex2i(768,480);
    glEnd();
    drawLampGlow(757,502,38);
}
void drawLamp5() { setColor(0,0,0); glBegin(GL_TRIANGLES); glVertex2i(741,495); glVertex2i(759,510); glVertex2i(774,495); glEnd(); }

void drawLamp6() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(468,357); glVertex2i(468,510); glVertex2i(477,510); glVertex2i(477,360); glEnd(); }
void drawLamp7() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(462,504); glVertex2i(462,510); glVertex2i(483,510); glVertex2i(483,504); glEnd(); }
void drawLamp8()
{
    setLampLightColor();
    glBegin(GL_POLYGON);
    glVertex2i(462,510); glVertex2i(456,525); glVertex2i(489,525); glVertex2i(483,510);
    glEnd();
    drawLampGlow(472,532,38);
}
void drawLamp9() { setColor(0,0,0); glBegin(GL_TRIANGLES); glVertex2i(456,525); glVertex2i(474,540); glVertex2i(489,525); glEnd(); }

void drawLamp10() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(579,141); glVertex2i(579,300); glVertex2i(588,300); glVertex2i(588,138); glEnd(); }
void drawLamp11() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(573,300); glVertex2i(573,306); glVertex2i(594,306); glVertex2i(594,300); glEnd(); }
void drawLamp12()
{
    setLampLightColor();
    glBegin(GL_POLYGON);
    glVertex2i(573,306); glVertex2i(567,321); glVertex2i(600,321); glVertex2i(594,306);
    glEnd();
    drawLampGlow(583,328,40);
}
void drawLamp13() { setColor(0,0,0); glBegin(GL_TRIANGLES); glVertex2i(567,321); glVertex2i(585,336); glVertex2i(600,321); glEnd(); }

void drawbench1()
{
    setColor(0.588f,0.388f,0.235f);
    glBegin(GL_POLYGON);
    glVertex2i(120,190); glVertex2i(120,208); glVertex2i(246,232); glVertex2i(246,205);
    glEnd();
    glColor3f(0,0,0);
    glBegin(GL_LINES);
    glVertex2i(120,190); glVertex2i(120,208); glVertex2i(120,208); glVertex2i(246,232);
    glVertex2i(246,232); glVertex2i(246,205); glVertex2i(246,205); glVertex2i(120,190);
    glEnd();
    glColor3f(0,0,0); glLineWidth(1.0f);
    glBegin(GL_LINES); glVertex2i(120,199); glVertex2i(246,218); glEnd();
}
void drawbench2() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(225,184); glVertex2i(225,208); glVertex2i(234,211); glVertex2i(234,190); glEnd(); }
void drawbench3() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(135,172); glVertex2i(135,196); glVertex2i(144,199); glVertex2i(144,175); glEnd(); }
void drawbench4()
{
    setColor(0.588f,0.388f,0.235f);
    glBegin(GL_POLYGON);
    glVertex2i(159,157); glVertex2i(129,175); glVertex2i(243,193); glVertex2i(255,178);
    glEnd();
    glColor3f(0,0,0);
    glBegin(GL_LINES);
    glVertex2i(159,157); glVertex2i(129,175); glVertex2i(129,175); glVertex2i(243,193);
    glVertex2i(243,193); glVertex2i(255,178); glVertex2i(255,178); glVertex2i(159,157);
    glEnd();
    glColor3f(0,0,0); glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2i(140,168); glVertex2i(248,188);
    glVertex2i(150,163); glVertex2i(250,183);
    glEnd();
}
void drawbench5()
{
    setColor(0.588f,0.388f,0.235f);
    glBegin(GL_POLYGON); glVertex2i(129,166); glVertex2i(129,176); glVertex2i(159,157); glVertex2i(159,148); glEnd();
    glColor3f(0,0,0);
    glBegin(GL_LINES); glVertex2i(129,166); glVertex2i(129,176); glVertex2i(129,176); glVertex2i(159,157); glVertex2i(159,157); glVertex2i(159,148); glVertex2i(159,148); glVertex2i(129,166); glEnd();
}
void drawbench6()
{
    setColor(0.588f,0.388f,0.235f);
    glBegin(GL_POLYGON); glVertex2i(159,148); glVertex2i(159,157); glVertex2i(255,178); glVertex2i(255,169); glEnd();
    glColor3f(0,0,0);
    glBegin(GL_LINES); glVertex2i(159,148); glVertex2i(159,157); glVertex2i(159,157); glVertex2i(255,178); glVertex2i(255,178); glVertex2i(255,169); glVertex2i(255,169); glVertex2i(159,148); glEnd();
}
void drawbench7() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(129,144); glVertex2i(129,166); glVertex2i(137,166); glVertex2i(137,144); glEnd(); }
void drawbench8() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(159,126); glVertex2i(159,148); glVertex2i(167,150); glVertex2i(167,126); glEnd(); }
void drawbench9() { setColor(0,0,0); glBegin(GL_POLYGON); glVertex2i(247,138); glVertex2i(247,169); glVertex2i(255,172); glVertex2i(255,138); glEnd(); }

void drawSlide1()  { setColor(0.988f,0,0); glBegin(GL_TRIANGLES); glVertex2i(150,348); glVertex2i(165,339); glVertex2i(210,387); glEnd(); }
void drawSlide2()  { setColor(0.851f,0.063f,0.063f); glBegin(GL_TRIANGLES); glVertex2i(165,339); glVertex2i(255,339); glVertex2i(210,387); glEnd(); }
void drawSlide3()  { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(165,285); glVertex2i(165,339); glVertex2i(174,339); glVertex2i(174,285); glEnd(); }
void drawSlide4()  { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(246,285); glVertex2i(246,339); glVertex2i(255,339); glVertex2i(255,285); glEnd(); }
void drawSlide5()  { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(150,300); glVertex2i(150,348); glVertex2i(159,345); glVertex2i(159,300); glEnd(); }
void drawSlide6()  { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(216,300); glVertex2i(216,339); glVertex2i(225,339); glVertex2i(225,300); glEnd(); }
void drawSlide7()  { setColor(0.851f,0.063f,0.063f); glBegin(GL_POLYGON); glVertex2i(165,285); glVertex2i(150,300); glVertex2i(225,300); glVertex2i(255,285); glEnd(); }
void drawSlide8()  { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(165,225); glVertex2i(165,285); glVertex2i(174,285); glVertex2i(174,225); glEnd(); }
void drawSlide9()
{
    setColor(0.282f,0.486f,1); glBegin(GL_POLYGON); glVertex2i(200,201); glVertex2i(165,285); glVertex2i(174,285); glVertex2i(209,201); glEnd();
    glBegin(GL_LINE_LOOP); glVertex2i(200,201); glVertex2i(165,285); glVertex2i(174,285); glVertex2i(209,201); glEnd();
}
void drawSlide10()
{
    setColor(0.282f,0.486f,1); glBegin(GL_POLYGON); glVertex2i(270,219); glVertex2i(246,285); glVertex2i(255,285); glVertex2i(279,222); glEnd();
    glBegin(GL_LINE_LOOP); glVertex2i(270,219); glVertex2i(246,285); glVertex2i(255,285); glVertex2i(279,222); glEnd();
}
void drawSlide11()
{
    setColor(0.129f,0.38f,1); glBegin(GL_POLYGON); glVertex2i(200,201); glVertex2i(165,285); glVertex2i(255,285); glVertex2i(279,222); glEnd();
    glBegin(GL_LINE_LOOP); glVertex2i(200,201); glVertex2i(165,285); glVertex2i(255,285); glVertex2i(279,222); glEnd();
}
void drawSlide12() { setColor(0,0,1); glBegin(GL_POLYGON); glVertex2i(150,240); glVertex2i(150,300); glVertex2i(159,300); glVertex2i(159,240); glEnd(); }
void drawSlide13() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(129,231); glVertex2i(150,300); glVertex2i(154,295); glVertex2i(132,228); glEnd(); }
void drawSlide14() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(141,225); glVertex2i(162,291); glVertex2i(165,285); glVertex2i(147,225); glEnd(); }
void drawSlide15() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(132,234); glVertex2i(135,240); glVertex2i(147,237); glVertex2i(144,231); glEnd(); }
void drawSlide16() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(138,249); glVertex2i(141,255); glVertex2i(153,252); glVertex2i(150,246); glEnd(); }
void drawSlide17() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(144,264); glVertex2i(144,270); glVertex2i(156,267); glVertex2i(156,261); glEnd(); }
void drawSlide18() { setColor(0.878f,0.525f,0.251f); glBegin(GL_POLYGON); glVertex2i(147,279); glVertex2i(150,285); glVertex2i(162,279); glVertex2i(159,273); glEnd(); }

void drawBikeRearWheel()
{
    setColor(0.15f,0.15f,0.15f); glLineWidth(2.0f); circle(24,24,375,222);
    setColor(0.639f,0.478f,0.396f); circle(18,18,375,222);
    setColor(0.15f,0.15f,0.15f); glLineWidth(1.0f);
    glBegin(GL_LINES);
    for(int i=0;i<8;i++){float angle=i*3.1416f/8,x=18*cos(angle),y=18*sin(angle);glVertex2f(375+x,222+y);glVertex2f(375-x,222-y);}
    glEnd();
}
void drawBikeFrontWheel()
{
    setColor(0.15f,0.15f,0.15f); glLineWidth(2.0f); circle(18,21,456,231);
    setColor(0.639f,0.478f,0.396f); circle(12,15,456,231);
    setColor(0.15f,0.15f,0.15f); glLineWidth(1.0f);
    glBegin(GL_LINES);
    for(int i=0;i<8;i++){float angle=i*3.1416f/8,x=12*cos(angle),y=15*sin(angle);glVertex2f(456+x,231+y);glVertex2f(456-x,231-y);}
    glEnd();
}
void drawBikePaddle() { setColor(0.773f,0.82f,0.82f); glLineWidth(1.0f); circle(9,9,420,225); setColor(0.639f,0.478f,0.396f); circle(6,6,420,225); }
void drawBikeFrame1() { setColor(0,0,1); glLineWidth(2.5f); glBegin(GL_LINE_LOOP); glVertex2i(375,222); glVertex2i(420,225); glVertex2i(399,258); glEnd(); }
void drawBikeFrame2() { setColor(0,0,1); glLineWidth(2.5f); glBegin(GL_LINE_LOOP); glVertex2i(450,264); glVertex2i(399,258); glVertex2i(420,225); glEnd(); }
void drawBikeHandlebar1() { setColor(0.15f,0.15f,0.15f); glLineWidth(2.5f); glBegin(GL_LINE_LOOP); glVertex2i(456,221); glVertex2i(447,288); glEnd(); }
void drawBikeHandlebar2() { setColor(0.15f,0.15f,0.15f); glLineWidth(2.5f); glBegin(GL_LINE_LOOP); glVertex2i(447,288); glVertex2i(432,282); glEnd(); }
void drawBikeSeat()
{
    setColor(0.15f,0.15f,0.15f); glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP); glVertex2i(399,258); glVertex2i(393,270); glEnd();
    glLineWidth(3.5f);
    glBegin(GL_LINE_LOOP); glVertex2i(405,273); glVertex2i(384,267); glEnd();
}

void drawSwing1() { setColor(0.859f,0.424f,0.09f); glBegin(GL_POLYGON); glVertex2i(210,450); glVertex2i(210,459); glVertex2i(345,459); glVertex2i(345,450); glEnd(); }
void drawSwing2() { setColor(0.871f,0.922f,0.094f); glBegin(GL_POLYGON); glVertex2i(186,396); glVertex2i(219,450); glVertex2i(228,450); glVertex2i(194,393); glEnd(); }
void drawSwing3() { setColor(0.871f,0.922f,0.094f); glBegin(GL_POLYGON); glVertex2i(237,408); glVertex2i(219,450); glVertex2i(228,450); glVertex2i(243,414); glEnd(); }
void drawSwing4() { setColor(0.871f,0.922f,0.094f); glBegin(GL_POLYGON); glVertex2i(300,399); glVertex2i(327,450); glVertex2i(336,450); glVertex2i(309,396); glEnd(); }
void drawSwing5() { setColor(0.871f,0.922f,0.094f); glBegin(GL_POLYGON); glVertex2i(342,411); glVertex2i(327,450); glVertex2i(336,450); glVertex2i(351,412); glEnd(); }

void drawAnimatedSwings()
{
    float ropeLenA=39.0f, ropeLenB=39.0f, barY=454.0f;
    float pivots[2]={252.0f,285.0f};
    float angleA=swingAngle, angleB=-swingAngle*0.85f;

    float pxA=pivots[0], sxA=pxA+ropeLenA*sin(angleA), syA=barY-ropeLenA*cos(angleA);
    setColor(1,1,1); glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(pxA-5,barY); glVertex2f(sxA-5,syA);
    glVertex2f(pxA+5,barY); glVertex2f(sxA+5,syA);
    glEnd();
    glPushMatrix();
    glTranslatef(sxA,syA,0.0f);
    glRotatef(angleA*180.0f/3.1416f,0,0,1);
    setColor(0.62f,0.298f,0.851f);
    glBegin(GL_POLYGON); glVertex2f(0,0);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(10.5f*cos(t),18.0f*sin(t));}
    glEnd();
    if(isDay)          glColor3f(0.3f,  0.65f, 0.2f);
    else if(isEvening) glColor3f(0.42f, 0.48f, 0.18f);
    else               glColor3f(0.105f,0.228f,0.07f);
    glBegin(GL_POLYGON); glVertex2f(0,0);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(6.0f*cos(t),10.5f*sin(t));}
    glEnd();
    glPopMatrix();

    float pxB=pivots[1], sxB=pxB+ropeLenB*sin(angleB), syB=barY-ropeLenB*cos(angleB);
    setColor(1,1,1); glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(pxB-5,barY); glVertex2f(sxB-5,syB);
    glVertex2f(pxB+5,barY); glVertex2f(sxB+5,syB);
    glEnd();
    glPushMatrix();
    glTranslatef(sxB,syB,0.0f);
    glRotatef(angleB*180.0f/3.1416f,0,0,1);
    setColor(0.62f,0.298f,0.851f);
    glBegin(GL_POLYGON); glVertex2f(0,0);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(10.5f*cos(t),18.0f*sin(t));}
    glEnd();
    if(isDay)          glColor3f(0.3f,  0.65f, 0.2f);
    else if(isEvening) glColor3f(0.42f, 0.48f, 0.18f);
    else               glColor3f(0.105f,0.228f,0.07f);
    glBegin(GL_POLYGON); glVertex2f(0,0);
    for(int i=180;i<=360;i++){float t=i*3.1416f/180.0f;glVertex2f(6.0f*cos(t),10.5f*sin(t));}
    glEnd();
    glPopMatrix();
}

void drawJunglegym1()
{
    setColor(0.859f,0.424f,0.09f); half_circle(42,60,342,294);
    if(isDay)          glColor3f(0.3f,  0.65f, 0.2f);
    else if(isEvening) glColor3f(0.42f, 0.48f, 0.18f);
    else               glColor3f(0.105f,0.228f,0.07f);
    half_circle(36,54,342,294);
}
void drawJunglegym2()
{
    setColor(0.859f,0.424f,0.09f); half_circle(36,60,354,285);
    if(isDay)          glColor3f(0.3f,  0.65f, 0.2f);
    else if(isEvening) glColor3f(0.42f, 0.48f, 0.18f);
    else               glColor3f(0.105f,0.228f,0.07f);
    half_circle(30,54,354,285);
}
void drawJunglegym3() { setColor(0.859f,0.424f,0.09f); glBegin(GL_POLYGON); glVertex2i(303,309); glVertex2i(306,315); glVertex2i(328,312); glVertex2i(327,306); glEnd(); }
void drawJunglegym4() { setColor(0.859f,0.424f,0.09f); glBegin(GL_POLYGON); glVertex2i(312,333); glVertex2i(318,336); glVertex2i(332,327); glVertex2i(329,321); glEnd(); }
void drawJunglegym5() { setColor(0.859f,0.424f,0.09f); glBegin(GL_POLYGON); glVertex2i(327,348); glVertex2i(333,351); glVertex2i(348,342); glVertex2i(342,338); glEnd(); }

void drawBall()
{
    setColor(1,0,0); circle(18,18,ballX,ballY);
    setColor(0,0,1);
    glBegin(GL_POLYGON);
    glVertex2f(ballX+2,ballY+3);  glVertex2f(ballX-18,ballY-6); glVertex2f(ballX-18,ballY);
    glVertex2f(ballX+2,ballY+9);  glVertex2f(ballX+18,ballY+3); glVertex2f(ballX+18,ballY-3);
    glEnd();
}

void drawbush12()
{
    setColor(0.404f,0.678f,0.302f);
    circle(9,12,450,363);  circle(14,14,465,369); circle(12,12,480,375);
    circle(10,10,495,380); circle(10,10,510,380); circle(10,10,475,385);
    glBegin(GL_POLYGON);
    glVertex2i(455,352); glVertex2i(445,375); glVertex2i(475,385); glVertex2i(525,375);
    glEnd();
}

void drawFallingLeaves()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<MAX_LEAVES;i++){
        float s=leaves[i].size;
        float wobbleOffset=sin(leaves[i].wobble)*0.3f;
        if(isDay)
            glColor4f(0.15f,0.65f+wobbleOffset*0.1f,0.1f,leaves[i].alpha);
        else if(isEvening)
            glColor4f(0.55f,0.28f+wobbleOffset*0.05f,0.05f,leaves[i].alpha*0.85f);
        else
            glColor4f(0.05f,0.3f,0.05f,leaves[i].alpha*0.7f);

        glBegin(GL_POLYGON);
        for(int j=0;j<=360;j++){
            float t=j*3.1416f/180.0f;
            glVertex2f(leaves[i].x+s*cos(t), leaves[i].y+s*0.5f*sin(t));
        }
        glEnd();

        if(isDay)        glColor4f(0.05f,0.4f,0.05f,leaves[i].alpha);
        else if(isEvening) glColor4f(0.3f,0.12f,0.02f,leaves[i].alpha*0.85f);
        else             glColor4f(0.02f,0.2f,0.02f,leaves[i].alpha*0.7f);
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        glVertex2f(leaves[i].x-s*0.7f,leaves[i].y);
        glVertex2f(leaves[i].x+s*0.7f,leaves[i].y);
        glEnd();
    }
    glDisable(GL_BLEND);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    drawSky();
    drawStars();
    drawSunMoon();
    drawClouds();
    drawBirds();
    drawBuildings();
    drawHotAirBalloon();
    drawGrassPath();
    drawRiver();
    drawBoat();
    drawDucks();
    drawFence();
    drawbush2();
    drawbush1();
    drawbush3();
    drawbush4();
    drawbush5();
    drawLamp10();
    drawbush6();
    drawbush7();
    drawWell3();
    drawbush8();

    drawFlowerStem1(450,0);  drawFlower(453,30,9);
    drawFlowerStem6(490,0);  drawFlower(530,75,12);
    drawFlowerStem2(500,0);  drawFlower(503,30,9);
    drawFlowerStem5(530,0);  drawFlower(570,75,12);
    drawFlowerStem3(550,0);  drawFlower(570,47,9);
    drawFlowerStem2(570,0);  drawFlower(573,30,9);
    drawFlowerStem1(600,0);  drawFlower(603,30,9);
    drawFlowerStem6(630,0);  drawFlower(670,75,12);
    drawFlowerStem4(650,0);  drawFlower(670,47,12);
    drawFlowerStem3(690,0);  drawFlower(710,47,12);
    drawFlowerStem2(710,0);  drawFlower(713,30,9);
    drawFlowerStem4(730,0);  drawFlower(750,47,12);
    drawFlowerStem5(750,0);  drawFlower(790,75,12);

    drawTreeLeaves1();
    drawTreeBark1(); drawTreeBark2(); drawTreeBark3(); drawTreeBark4();
    drawTreeShade1(); drawTreeShade2(); drawTreeShade3(); drawTreeShade4();
    drawTreeShade5(); drawTreeShade6();
    drawTreeShade7(710,600,15);
    drawTreeShade8(); drawTreeShade9();

    drawbush9();
    drawFlowerStem1(710,270); drawFlower(713,300,9);
    drawFlowerStem3(740,270); drawFlower(760,317,9);
    drawFlowerStem5(750,270); drawFlower(790,345,9);
    drawFlowerStem2(780,270); drawFlower(783,300,9);

    drawLamp1();
    drawgrass(730,330,15);

    drawWell1(); drawWell2(); drawWell4(); drawWell5(); drawWell6(); drawWell7();
    drawbush10();
    drawTreeLeaves2();
    drawbush11();
    drawgrass(45,350,15);
    drawgrass(30,290,15);
    drawTree1(); drawTree2(); drawTree3(); drawTree4(); drawTree5();
    drawTreeShade10(); drawTreeShade11();
    drawTreeShade12(185,600,15);
    drawTree6(); drawTree7(); drawTree8();
    drawTreeLeaves3();
    drawStall1(); drawStall6(); drawStall2(); drawStall3(); drawStall4(); drawStall5();
    drawLamp2(); drawLamp3(); drawLamp4(); drawLamp5();
    drawLamp6(); drawLamp7();
    drawbush12();
    drawLamp8(); drawLamp9();
    drawLamp11(); drawLamp12(); drawLamp13();
    drawSlide5(); drawSlide1(); drawSlide2(); drawSlide6(); drawSlide12();
    drawSlide7(); drawSlide3(); drawSlide4(); drawSlide11();
    drawSlide8(); drawSlide9(); drawSlide10();
    drawSlide13(); drawSlide14(); drawSlide15(); drawSlide16(); drawSlide17(); drawSlide18();
    drawbench2(); drawbench3(); drawbench1(); drawbench4();
    drawbench7(); drawbench8(); drawbench9(); drawbench5(); drawbench6();
    drawBikeRearWheel(); drawBikeFrontWheel(); drawBikePaddle();
    drawBikeFrame1(); drawBikeFrame2();
    drawBikeHandlebar1(); drawBikeHandlebar2(); drawBikeSeat();

    drawSwing1();
    drawSwing2(); drawSwing3();
    drawSwing4(); drawSwing5();
    drawAnimatedSwings();

    drawgrass(400,345,15); drawgrass(417,405,15); drawgrass(320,380,15);
    drawgrass(105,310,15); drawgrass(315,255,15);
    drawBall();
    drawJunglegym1(); drawJunglegym2();
    drawJunglegym3(); drawJunglegym4(); drawJunglegym5();




    drawFallingLeaves();

    glFlush();
}

void update(int v)
{
    cloudX += 0.2f;
    if(cloudX > 800) cloudX = -800;

    waterFlow += 0.1f;

    swingAngle += swingDir * 0.018f;
    if(swingAngle >  0.35f) { swingAngle =  0.35f; swingDir = -1.0f; }
    if(swingAngle < -0.35f) { swingAngle = -0.35f; swingDir =  1.0f; }

    for(int i=0;i<MAX_LEAVES;i++){
        leaves[i].y      -= leaves[i].speed;
        leaves[i].wobble += leaves[i].wobbleSpeed;
        leaves[i].x      += sin(leaves[i].wobble) * 0.6f;
        bool leftTree = (i < MAX_LEAVES / 2);
        float stopY = leftTree ? 0.0f : 345.0f;
        if(leaves[i].y < stopY){
            if(leftTree){leaves[i].x=10.0f+(rand()%180);leaves[i].y=580.0f+(rand()%20);}
            else        {leaves[i].x=620.0f+(rand()%180);leaves[i].y=600.0f+(rand()%20);}
            leaves[i].speed=0.3f+(rand()%10)*0.1f;
        }
    }

    if(ballBouncing && ballX < 450.0f){
        ballX += ballSpeedX;
        ballSpeedY += ballGravity;
        ballY += ballSpeedY;
        if(ballY <= 357.0f){
            ballY = 357.0f;
            ballSpeedY = ballSpeedY * -0.6f;
            if(ballSpeedY > -0.5f && ballSpeedY < 0.5f) ballSpeedY = 0.0f;
        }
        if(ballSpeedY == 0.0f && ballY == 357.0f) ballSpeedY = 2.5f;
    } else if(ballX >= 450.0f){
        ballBouncing = false;
    }

    balloonY += balloonDir * 0.15f;
    if(balloonY > 553.0f) balloonDir = -1.0f;
    if(balloonY < 535.0f) balloonDir =  1.0f;

    // ── Animate ducks (day only) ───────────────────────────────────────────
    if(isDay)
    {
        for(int i = 0; i < 3; i++){
            ducks[i].x         += ducks[i].speed;
            ducks[i].bobPhase  += 0.04f;
            ducks[i].wingPhase += 0.09f;
            // Bounce off river edges
            if(ducks[i].x > 790.0f) { ducks[i].x = 790.0f; ducks[i].speed = -ducks[i].speed; }
            if(ducks[i].x <  10.0f) { ducks[i].x =  10.0f; ducks[i].speed = -ducks[i].speed; }
        }
    }
    // ──────────────────────────────────────────────────────────────────────

    if(isDay)
    {
        for(int i = 0; i < 3; i++){
            ducks[i].x         += ducks[i].speed;
            ducks[i].bobPhase  += 0.04f;
            ducks[i].wingPhase += 0.09f;
            // Bounce off river edges
            if(ducks[i].x > 790.0f) { ducks[i].x = 790.0f; ducks[i].speed = -ducks[i].speed; }
            if(ducks[i].x <  10.0f) { ducks[i].x =  10.0f; ducks[i].speed = -ducks[i].speed; }
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ── KEYBOARD ───────────────────────────────────────────────────────────────
void keyboard(unsigned char key, int x, int y)
{
    if(key == 'd' || key == 'D') { isDay = 1; isEvening = 0; }
    if(key == 'n' || key == 'N') { isDay = 0; isEvening = 0; }
    if(key == 'e' || key == 'E') { isDay = 0; isEvening = 1; }   // NEW
    glutPostRedisplay();
}
// ───────────────────────────────────────────────────────────────────────────

void specialKeys(int key, int x, int y)
{
    if(key == GLUT_KEY_LEFT)  boatX -= 10;
    if(key == GLUT_KEY_RIGHT) boatX += 10;
    if(boatX < 0)   boatX = 0;
    if(boatX > 750) boatX = 750;
    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    srand(time(NULL));
    initLeaves();
    initDucks();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Park Scene - Day / Evening / Night");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(0, update, 0);
    glutMainLoop();
}
