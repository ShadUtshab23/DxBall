// DX Ball (Brick Breaker) — BASIC GLUT/OpenGL (No Perks, No Advanced C++)
// Built to match introductory CG lab style: immediate mode, global state,
// simple GLUT callbacks, C-style arrays. No classes, STL, or complex patterns.
// Features: playable game, menu, help, pause, HUD (score/lives/time),
// gradual ball speed-up, keyboard+mouse paddle control.
//
// Build (Linux/macOS):
//   g++ -std=c++11 dx_ball_basic_noperks.cpp -lGL -lGLU -lglut -o dxball
// Windows (MinGW + freeglut):
//   g++ -std=c++11 dx_ball_basic_noperks.cpp -lfreeglut -lopengl32 -lglu32 -o dxball.exe
//
// Controls:
//   A/D or ←/→ : move paddle
//   Mouse move : move paddle (horizontal)
//   SPACE      : launch ball / serve next life
//   P or ESC   : pause/resume (in game)
//   H          : help (from menu)
//   M          : back to menu

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

int winW = 900, winH = 700;
const float W = 900.0f, H = 700.0f;

#define SCR_MENU     0
#define SCR_HELP     1
#define SCR_PLAY     2
#define SCR_PAUSE    3
#define SCR_WIN      4
#define SCR_GAMEOVER 5
int screenId = SCR_MENU;

int lives = 3;
int score = 0;
int bestScore = 0;
int ballStuck = 1;

int tStart = 0;
int tPausedStart = 0;
int tPausedAccum = 0;
int tLast = 0;
int tFreezeMs = 0;

static int nowMs(){ return glutGet(GLUT_ELAPSED_TIME); }
static float elapsedSec(){
    int now = nowMs();
    if(screenId==SCR_PAUSE) now = tPausedStart;
    if(screenId==SCR_WIN || screenId==SCR_GAMEOVER) now = tFreezeMs;
    int ms = now - tStart - tPausedAccum; if(ms<0) ms=0;
    return ms/1000.0f;
}

float padX = W*0.5f;
float padY = 50.0f;
float padHW = 80.0f;
float padHH = 12.0f;
float padSpeed = 650.0f;

float ballX = W*0.5f;
float ballY = 100.0f;
float ballVX = 260.0f;
float ballVY = 360.0f;
float ballR  = 9.0f;
float baseSpeed = 420.0f;
float speedGrow = 6.0f;

#define ROWS 6
#define COLS 12
int brickAlive[ROWS][COLS];
int brickHP[ROWS][COLS];
float bHW, bHH;
float gridTopY;

int keyDown[256];
int spDown[256];

static float clampf(float v, float a, float b){ if(v<a) return a; if(v>b) return b; return v; }
static void drawText(float x,float y,const char* s){ glRasterPos2f(x,y); while(*s){ glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,*s++);} }
static void drawQuad(float cx,float cy,float hw,float hh){
    glBegin(GL_QUADS);
    glVertex2f(cx-hw,cy-hh); glVertex2f(cx+hw,cy-hh);
    glVertex2f(cx+hw,cy+hh); glVertex2f(cx-hw,cy+hh);
    glEnd();
}
static void drawCircle(float cx,float cy,float r){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    int i,seg=24; for(i=0;i<=seg;i++){ float t=(float)i/seg*6.2831853f; glVertex2f(cx+cosf(t)*r, cy+sinf(t)*r);} glEnd();
}

static void serveBall(){ ballX=padX; ballY=padY+padHH+ballR+1.0f; }
static void resetBallPaddle(){ padX=W*0.5f; padY=50.0f; padHW=80.0f; baseSpeed=420.0f; ballVX=260.0f; ballVY=360.0f; ballStuck=1; serveBall(); }

static void buildLevel(){
    int r,c;
    float margin=20.0f; float totalW=W - margin*2.0f; float bw = totalW/COLS - 6.0f; float bh=25.0f;
    bHW=bw*0.5f; bHH=bh*0.5f; gridTopY = H - 120.0f;
    for(r=0;r<ROWS;r++) for(c=0;c<COLS;c++){ brickAlive[r][c]=1; brickHP[r][c]=1; }
}

static void startGame(){
    lives=3; score=0; buildLevel(); resetBallPaddle();
    tPausedAccum=0; tFreezeMs=0; tStart=nowMs(); screenId=SCR_PLAY;
}

static void goMenu(){ screenId=SCR_MENU; }
static void setPaused(int p){ if(p && screenId==SCR_PLAY){ screenId=SCR_PAUSE; tPausedStart=nowMs(); } else if(!p && screenId==SCR_PAUSE){ screenId=SCR_PLAY; tPausedAccum += nowMs()-tPausedStart; } }

static void launchBall(){
    float deg = 80.0f + (rand()%61 - 30);
    float rad = deg*3.1415926f/180.0f; ballVX=cosf(rad)*baseSpeed; ballVY=sinf(rad)*baseSpeed;
}

static void updatePlay(float dt){
    float dir=0.0f; if(keyDown['a']||spDown[GLUT_KEY_LEFT]) dir-=1.0f; if(keyDown['d']||spDown[GLUT_KEY_RIGHT]) dir+=1.0f;
    padX += dir*padSpeed*dt; padX = clampf(padX, 5+padHW, W-5-padHW);

    if(ballStuck){ serveBall(); return; }

    baseSpeed += speedGrow*dt; float mag=sqrtf(ballVX*ballVX+ballVY*ballVY); if(mag>0.001f){ float k=baseSpeed/mag; ballVX*=k; ballVY*=k; }

    ballX += ballVX*dt; ballY += ballVY*dt;

    if(ballX-ballR<8){ ballX=8+ballR; if(ballVX<0) ballVX=-ballVX; }
    if(ballX+ballR>W-8){ ballX=W-8-ballR; if(ballVX>0) ballVX=-ballVX; }
    if(ballY+ballR>H-8){ ballY=H-8-ballR; if(ballVY>0) ballVY=-ballVY; }

    if(ballY<-40){ lives--; if(lives<=0){ if(score>bestScore) bestScore=score; tFreezeMs = nowMs(); screenId=SCR_GAMEOVER; return; } resetBallPaddle(); return; }

    float px = clampf(ballX, padX-padHW, padX+padHW);
    float py = clampf(ballY, padY-padHH, padY+padHH);
    float dx=ballX-px, dy=ballY-py;
    if(dx*dx+dy*dy <= ballR*ballR){
        float rel=(ballX-padX)/padHW; ballVX = rel * (baseSpeed>260?baseSpeed:260); if(ballVY<0) ballVY=-ballVY; ballY=padY+padHH+ballR+0.5f;
    }

    int r,c; int hit=0; float margin=20.0f; float bw=(W - margin*2.0f)/COLS - 6.0f; float bh=25.0f;
    for(r=0;r<ROWS && !hit;r++) for(c=0;c<COLS && !hit;c++) if(brickAlive[r][c]){
        float cx = margin + (c+0.5f)*(bw+6.0f); float cy = gridTopY - r*(bh+8.0f);
        float qx=clampf(ballX,cx-bHW,cx+bHW), qy=clampf(ballY,cy-bHH,cy+bHH);
        float ddx=ballX-qx, ddy=ballY-qy;
        if(ddx*ddx+ddy*ddy <= ballR*ballR){
            if(fabsf(ddx) > fabsf(ddy)) ballVX = (ddx>0? fabsf(ballVX):-fabsf(ballVX));
            else                         ballVY = (ddy>0? fabsf(ballVY):-fabsf(ballVY));
            brickHP[r][c]--; if(brickHP[r][c]<=0){ brickAlive[r][c]=0; score += 10; } else { score += 4; }
            hit=1;
        }
    }

    int any=0; for(r=0;r<ROWS;r++) for(c=0;c<COLS;c++) if(brickAlive[r][c]) { any=1; break; } if(!any){ if(score>bestScore) bestScore=score; tFreezeMs = nowMs(); screenId=SCR_WIN; }
}

static void drawBorder(){ glColor3f(1,1,1); glBegin(GL_LINE_LOOP); glVertex2f(5,5); glVertex2f(W-5,5); glVertex2f(W-5,H-5); glVertex2f(5,H-5); glEnd(); }
static void drawHUD(){ char buf[64]; glColor3f(1,1,1); sprintf(buf,"Score: %d",score); drawText(15,H-25,buf); sprintf(buf,"Lives: %d",lives); drawText(160,H-25,buf); sprintf(buf,"Time: %.1fs",elapsedSec()); drawText(285,H-25,buf); sprintf(buf,"Best: %d",bestScore); drawText(430,H-25,buf); }

static void renderPlayOrPause(){
    glClearColor(0.05f,0.08f,0.11f,1); glClear(GL_COLOR_BUFFER_BIT);
    drawBorder();
    int r,c; float margin=20.0f; float bw=(W - margin*2.0f)/COLS - 6.0f; float bh=25.0f;
    for(r=0;r<ROWS;r++) for(c=0;c<COLS;c++) if(brickAlive[r][c]){
        float cx = margin + (c+0.5f)*(bw+6.0f); float cy = gridTopY - r*(bh+8.0f);
        float cr=0.4f+0.1f*r; if(cr>1)cr=1; float cg=0.4f+0.06f*c; if(cg>1)cg=1; float cb=0.8f-0.1f*r; if(cb<0)cb=0;
        glColor3f(cr,cg,cb); drawQuad(cx,cy,bHW,bHH);
    }
    glColor3f(0.15f,0.75f,0.95f); drawQuad(padX,padY,padHW,padHH);
    glColor3f(1,0.9f,0.2f); drawCircle(ballX,ballY,ballR);
    drawHUD();
    if(screenId==SCR_PAUSE){ glColor3f(1,1,1); drawText(W*0.5f-40,H*0.5f,"PAUSED"); drawText(W*0.5f-160,H*0.5f-30,"Press P to Resume, M for Menu"); }
}

static void renderMenu(){ glClearColor(0.02f,0.02f,0.02f,1); glClear(GL_COLOR_BUFFER_BIT); glColor3f(1,1,1); drawText(W*0.5f-60, H-140, "DX BALL"); drawText(W*0.5f-170,H-180,"Press 1: Start  |  H: Help  |  ESC: Exit"); char buf[64]; sprintf(buf,"Best Score: %d",bestScore); drawText(W*0.5f-60,H-220,buf); }
static void renderHelp(){ glClearColor(0.02f,0.02f,0.02f,1); glClear(GL_COLOR_BUFFER_BIT); glColor3f(1,1,1); drawText(60,H-100,"HELP / HOW TO PLAY"); drawText(60,H-140,"Goal: Break all bricks; don't let ball fall."); drawText(60,H-170,"Move: A/D or ←/→; mouse moves paddle."); drawText(60,H-200,"SPACE: launch ball; P: pause/resume; M: menu."); drawText(60,120,"Press 1 to Start, or M to return to Menu."); }
static void renderEnd(int win){ glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT); glColor3f(1,1,1); drawText(W*0.5f-60,H-150, win?"YOU WIN!":"GAME OVER"); char buf[64]; sprintf(buf,"Final Score: %d",score); drawText(W*0.5f-60,H-190,buf); sprintf(buf,"Time: %.1fs",elapsedSec()); drawText(W*0.5f-60,H-220,buf); drawText(W*0.5f-160,H-260,"Press 1 to Play Again, or M for Menu"); }

static void display(){
    switch(screenId){
        case SCR_MENU: renderMenu(); break;
        case SCR_HELP: renderHelp(); break;
        case SCR_PLAY: case SCR_PAUSE: renderPlayOrPause(); break;
        case SCR_WIN: renderEnd(1); break;
        case SCR_GAMEOVER: renderEnd(0); break;
    }
    glutSwapBuffers();
}

static void reshape(int w,int h){ winW=w; winH=h; glViewport(0,0,w,h); glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0,W,0,H); }

static void keyDownFn(unsigned char k,int x,int y){ unsigned char c=k; if(c>='A'&&c<='Z') c=c-'A'+'a'; keyDown[c]=1;
    if(screenId==SCR_MENU){ if(k=='1') startGame(); else if(k=='h'||k=='H') screenId=SCR_HELP; else if(k==27) exit(0); }
    else if(screenId==SCR_HELP){ if(k=='1') startGame(); else if(k=='m'||k=='M') goMenu(); }
    else if(screenId==SCR_PLAY){ if(k==' '){ if(ballStuck){ launchBall(); ballStuck=0; } } else if(k=='p'||k=='P'||k==27){ setPaused(1); } else if(k=='m'||k=='M'){ goMenu(); } }
    else if(screenId==SCR_PAUSE){ if(k=='p'||k=='P'||k==27){ setPaused(0); } else if(k=='m'||k=='M'){ goMenu(); } }
    else if(screenId==SCR_WIN||screenId==SCR_GAMEOVER){ if(k=='1') startGame(); else if(k=='m'||k=='M') goMenu(); }
}
static void keyUpFn(unsigned char k,int x,int y){ unsigned char c=k; if(c>='A'&&c<='Z') c=c-'A'+'a'; keyDown[c]=0; }
static void spDownFn(int k,int x,int y){ if(k<256) spDown[k]=1; }
static void spUpFn(int k,int x,int y){ if(k<256) spDown[k]=0; }
static void mouseMotion(int x,int y){ float wx=(float)x/(float)winW*W; padX=wx; if(ballStuck) serveBall(); }

static void timerCB(int v){ int now=nowMs(); if(tLast==0) tLast=now; float dt=(now-tLast)/1000.0f; tLast=now; if(screenId==SCR_PLAY) updatePlay(dt); glutPostRedisplay(); glutTimerFunc(16,timerCB,0); }

int main(int argc,char** argv){
    srand((unsigned)time(0));
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(winW,winH); glutInitWindowPosition(100,60);
    glutCreateWindow("DX BALL");

    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0,W,0,H);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDownFn); glutKeyboardUpFunc(keyUpFn);
    glutSpecialFunc(spDownFn); glutSpecialUpFunc(spUpFn);
    glutPassiveMotionFunc(mouseMotion);

    tLast = nowMs();
    glutTimerFunc(16,timerCB,0);
    glutMainLoop();
    return 0;
}
