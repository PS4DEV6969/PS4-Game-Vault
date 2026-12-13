#include <time.h>
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <unistd.h>

// PS4 Game Vault v0.1 — native SDL2 homebrew shell.
// This milestone intentionally does not read protected game/disc data.

static const int SW = 1920, SH = 1080;
static SDL_Window* gWindow = nullptr;
static SDL_Renderer* gRenderer = nullptr;
static int selected = 0;
static bool running = true;
static bool leftStickUp = false;
static bool leftStickDown = false;
static std::string statusLine = "Welcome. Use D-pad to navigate; X to select; O to go back.";
static const char* menuItems[] = {
    "GAME LIBRARY", "DISC BACKUP", "INSTALLED GAME BACKUP", "FPKG BUILDER",
    "PKG INSTALLER", "UPDATES AND DLC", "SAVE BACKUP", "STORAGE MANAGER", "SETTINGS"
};
static const int MENU_COUNT = sizeof(menuItems)/sizeof(menuItems[0]);

// Compact 5x7 bitmap font for reliable rendering without external font assets.
struct Glyph { char c; unsigned char rows[7]; };
static const Glyph font[] = {
{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},
{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},
{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},
{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},
{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},
{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},
{'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},
{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},
{'9',{14,17,17,15,1,1,14}},{'.',{0,0,0,0,0,12,12}},{':',{0,12,12,0,12,12,0}},
{'-',{0,0,0,31,0,0,0}},{'/',{1,2,2,4,8,8,16}},{' ',{0,0,0,0,0,0,0}},
{'(',{2,4,8,8,8,4,2}},{')',{8,4,2,2,2,4,8}},{'+',{0,4,4,31,4,4,0}},
{',',{0,0,0,0,12,4,8}},{'\'',{4,4,8,0,0,0,0}},{';',{0,12,12,0,12,12,8}}
};
static const Glyph* findGlyph(char c) {
    if(c>='a' && c<='z') c = char(c-'a'+'A');
    for(unsigned i=0;i<sizeof(font)/sizeof(font[0]);++i) if(font[i].c==c) return &font[i];
    for(unsigned i=0;i<sizeof(font)/sizeof(font[0]);++i) if(font[i].c==' ') return &font[i];
    return &font[0];
}
static void rect(int x,int y,int w,int h, SDL_Color c) {
    SDL_SetRenderDrawColor(gRenderer,c.r,c.g,c.b,c.a); SDL_Rect r{x,y,w,h}; SDL_RenderFillRect(gRenderer,&r);
}
static void drawTextLine(int x,int y,const std::string& s,int scale) {
    for(char ch:s) {
        const Glyph* g=findGlyph(ch);
        for(int row=0;row<7;++row) for(int col=0;col<5;++col)
            if(g->rows[row] & (1<<(4-col))) { SDL_Rect r{x+col*scale,y+row*scale,scale,scale}; SDL_RenderFillRect(gRenderer,&r); }
        x += 6*scale;
    }
}
static void text(int x,int y,const std::string& s,int scale,SDL_Color c,int maxWidth=1700) {
    SDL_SetRenderDrawColor(gRenderer,c.r,c.g,c.b,c.a);
    const size_t maxChars = maxWidth > 0 ? (size_t)(maxWidth/(6*scale)) : s.size();
    std::string line, word;
    auto flushLine = [&]() {
        if(!line.empty()) drawTextLine(x,y,line,scale);
        y += 9*scale;
        line.clear();
    };
    auto addWord = [&]() {
        if(word.empty()) return;
        if(!line.empty() && line.size()+1+word.size()>maxChars) flushLine();
        if(!line.empty()) line += ' ';
        // Break unusually long words rather than allowing them off-screen.
        for(char ch:word) {
            if(line.size()>=maxChars) flushLine();
            line += ch;
        }
        word.clear();
    };
    for(char ch:s) {
        if(ch=='\n') { addWord(); flushLine(); }
        else if(ch==' ' || ch=='\t') addWord();
        else word += ch;
    }
    addWord();
    if(!line.empty()) drawTextLine(x,y,line,scale);
}
static bool ensureVaultFolder(std::string& out) {
    // SDL_GetPrefPath resolves to the app's writable per-title data area on supported ports.
    char* p = SDL_GetPrefPath("PS4DEV6969", "PS4GameVault");
    if(!p) return false;
    out = p; SDL_free(p);
    return true;
}
static std::string storageSummary() {
    std::string p;
    if(!ensureVaultFolder(p)) return "APP DATA LOCATION NOT AVAILABLE YET";
    struct statvfs v;
    if(statvfs(p.c_str(), &v) != 0) return "INTERNAL STORAGE SPACE WILL BE CHECKED ON CONSOLE";
    unsigned long long freeBytes = (unsigned long long)v.f_bavail * (unsigned long long)v.f_frsize;
    char b[96];
    std::snprintf(b,sizeof(b),"APP DATA FREE: %.1f GB", double(freeBytes)/(1024.0*1024.0*1024.0));
    return b;
}
static void showSelection() {
    switch(selected) {
      case 0: statusLine="LIBRARY VIEW IS PLANNED; GAME METADATA SCAN IS NOT ENABLED IN V0.1."; break;
      case 1: statusLine="DISC DUMPING IS NOT ENABLED IN V0.1; NO DISC DATA WILL BE READ."; break;
      case 2: statusLine="INSTALLED-GAME BACKUP NEEDS VERIFIED GOLDHEN ACCESS INTEGRATION."; break;
      case 3: statusLine="FPKG BUILDING REQUIRES A VERIFIED DUMP AND PACKAGE PIPELINE."; break;
      case 4: statusLine="PKG INSTALLATION IS NOT ENABLED; USE THE CONSOLE'S TRUSTED INSTALLER."; break;
      case 5: statusLine="UPDATE AND DLC CATALOGUE IS A FUTURE MODULE."; break;
      case 6: statusLine="SAVE BACKUP MODULE IS PLANNED; USE PS4 SAVE-DATA TOOLS FOR NOW."; break;
      case 7: statusLine=storageSummary(); break;
      case 8: statusLine="PS4 GAME VAULT V0.1 - INTERNAL STORAGE TARGET - FPKG WORKFLOW PLANNED."; break;
    }
}
static void draw() {
    SDL_SetRenderDrawColor(gRenderer,8,12,24,255); SDL_RenderClear(gRenderer);
    rect(0,0,SW,112,{13,24,48,255});
    text(72,34,"PS4 GAME VAULT",6,{235,244,255,255});
    text(74,132,"HOMEBREW BACKUP MANAGER  /  VERSION 0.1",3,{105,190,255,255});
    rect(64,194,1792,2,{38,73,115,255});
    // left menu
    rect(64,226,650,760,{15,25,45,255});
    for(int i=0;i<MENU_COUNT;++i) {
        int y=250+i*77;
        if(i==selected) { rect(82,y-10,612,62,{23,91,145,255}); rect(82,y-10,7,62,{65,190,255,255}); }
        text(112,y,menuItems[i],4,i==selected?SDL_Color{255,255,255,255}:SDL_Color{165,185,210,255});
    }
    // right panel
    rect(752,226,1104,760,{13,23,42,255});
    text(808,270,"SELECTED TOOL",3,{105,190,255,255});
    text(808,330,menuItems[selected],6,{245,248,255,255});
    rect(808,410,990,2,{38,73,115,255});
    text(808,462,"STATUS",3,{105,190,255,255});
    text(808,515,statusLine,3,{210,222,240,255},990);
    text(808,650,"V0.1 IS A TESTABLE INTERFACE SHELL.",3,{255,204,110,255});
    text(808,700,"NO GAME, DISC, LICENSE OR SAVE DATA IS MODIFIED.",3,{180,195,215,255});
    rect(64,1010,1792,2,{38,73,115,255});
    text(74,1035,"D-PAD / LEFT STICK: MOVE     X: SELECT     O: BACK     OPTIONS: REFRESH",2,{150,175,205,255});
    SDL_RenderPresent(gRenderer);
}
int main(int, char**) {
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK) != 0) return 1;
    gWindow=SDL_CreateWindow("PS4 Game Vault",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,SW,SH,SDL_WINDOW_FULLSCREEN);
    if(!gWindow) { SDL_Quit(); return 2; }
    gRenderer=SDL_CreateRenderer(gWindow,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!gRenderer) { SDL_DestroyWindow(gWindow); SDL_Quit(); return 3; }
    if(SDL_NumJoysticks()>0 && SDL_IsGameController(0)) SDL_GameControllerOpen(0);
    showSelection();
    while(running) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=false;
            if(e.type==SDL_KEYDOWN) {
                switch(e.key.keysym.sym) {
                  case SDLK_UP: case SDLK_w: selected=(selected+MENU_COUNT-1)%MENU_COUNT; showSelection(); break;
                  case SDLK_DOWN: case SDLK_s: selected=(selected+1)%MENU_COUNT; showSelection(); break;
                  case SDLK_RETURN: case SDLK_x: showSelection(); break;
                  case SDLK_ESCAPE: case SDLK_BACKSPACE: statusLine="YOU ARE AT THE MAIN MENU."; break;
                  case SDLK_F5: statusLine=storageSummary(); break;
                  default: break;
                }
            }
            if(e.type==SDL_CONTROLLERBUTTONDOWN) {
                switch(e.cbutton.button) {
                  case SDL_CONTROLLER_BUTTON_DPAD_UP: selected=(selected+MENU_COUNT-1)%MENU_COUNT; showSelection(); break;
                  case SDL_CONTROLLER_BUTTON_DPAD_DOWN: selected=(selected+1)%MENU_COUNT; showSelection(); break;
                  case SDL_CONTROLLER_BUTTON_A: showSelection(); break;
                  case SDL_CONTROLLER_BUTTON_B: statusLine="YOU ARE AT THE MAIN MENU."; break;
                  case SDL_CONTROLLER_BUTTON_START: statusLine=storageSummary(); break;
                  default: break;
                }
            }
            if(e.type==SDL_CONTROLLERAXISMOTION && e.caxis.axis==SDL_CONTROLLER_AXIS_LEFTY) {
                const int value=e.caxis.value;
                const bool nowUp=value < -16000;
                const bool nowDown=value > 16000;
                if(nowUp && !leftStickUp) {
                    selected=(selected+MENU_COUNT-1)%MENU_COUNT;
                    showSelection();
                } else if(nowDown && !leftStickDown) {
                    selected=(selected+1)%MENU_COUNT;
                    showSelection();
                }
                leftStickUp=nowUp;
                leftStickDown=nowDown;
            }
        }
        draw(); SDL_Delay(16);
    }
    SDL_DestroyRenderer(gRenderer); SDL_DestroyWindow(gWindow); SDL_Quit(); return 0;
}
