#include <time.h>
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/statvfs.h>
#include <cerrno>

static const int SW=1920, SH=1080;
static SDL_Window* gWindow=nullptr;
static SDL_Surface* gSurface=nullptr;
static SDL_Renderer* gRenderer=nullptr;
static SDL_Joystick* gJoystick=nullptr;
static bool running=true, stickUp=false, stickDown=false;
static int selected=0, page=0, listSelected=0, listOffset=0;
static std::string statusLine="WELCOME. USE D-PAD OR LEFT STICK. PRESS X TO OPEN.";
static std::vector<std::string> entries;
static std::vector<std::string> entryLabels;
static bool usbAtRoot=true;
static std::string usbCurrentPath;
static std::string selectedPath;
static std::string gDataPath;
static unsigned long long gDataUsedBytes=0;
static unsigned long long gDataFileCount=0;

static const char* menuItems[]={
 "GAME LIBRARY","DISC BACKUP","INSTALLED GAME BACKUP","FPKG BUILDER",
 "UPDATES AND DLC","SAVE BACKUP","USB MANAGER","SETTINGS"
};
static const int MENU_COUNT=sizeof(menuItems)/sizeof(menuItems[0]);

struct Glyph { char c; unsigned char rows[7]; };
static const Glyph font[]={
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
static const Glyph* glyph(char c) {
 if(c>='a'&&c<='z') c=char(c-'a'+'A');
 for(unsigned i=0;i<sizeof(font)/sizeof(font[0]);++i) if(font[i].c==c) return &font[i];
 for(unsigned i=0;i<sizeof(font)/sizeof(font[0]);++i) if(font[i].c==' ') return &font[i];
 return &font[0];
}
static void rect(int x,int y,int w,int h,SDL_Color c) {
 SDL_SetRenderDrawColor(gRenderer,c.r,c.g,c.b,c.a);
 SDL_Rect r{x,y,w,h}; SDL_RenderFillRect(gRenderer,&r);
}
static void drawLine(int x,int y,const std::string& s,int scale) {
 for(char ch:s) {
  const Glyph* g=glyph(ch);
  for(int row=0;row<7;++row) for(int col=0;col<5;++col)
   if(g->rows[row]&(1<<(4-col))) { SDL_Rect r{x+col*scale,y+row*scale,scale,scale}; SDL_RenderFillRect(gRenderer,&r); }
  x+=6*scale;
 }
}
static void text(int x,int y,const std::string& s,int scale,SDL_Color c,int maxWidth=1000) {
 SDL_SetRenderDrawColor(gRenderer,c.r,c.g,c.b,c.a);
 const size_t maxChars=maxWidth>0?(size_t)(maxWidth/(6*scale)):s.size();
 std::string line,word;
 auto flush=[&](){ if(!line.empty()) drawLine(x,y,line,scale); y+=9*scale; line.clear(); };
 auto add=[&](){
  if(word.empty()) return;
  if(!line.empty()&&line.size()+1+word.size()>maxChars) flush();
  if(!line.empty()) line+=' ';
  for(char ch:word){ if(line.size()>=maxChars) flush(); line+=ch; }
  word.clear();
 };
 for(char ch:s){ if(ch=='\n'){add();flush();} else if(ch==' '||ch=='\t') add(); else word+=ch; }
 add(); if(!line.empty()) drawLine(x,y,line,scale);
}
static std::string cleanName(const char* s) {
 std::string out=s?s:"";
 for(char& c:out) if((unsigned char)c<32 || (unsigned char)c>126) c=' ';
 return out;
}
static void scanDirectories(const char* path,const char* prefix) {
 DIR* d=opendir(path);
 if(!d) return;
 struct dirent* ent;
 while((ent=readdir(d))!=nullptr && entries.size()<80) {
  if(!strcmp(ent->d_name,".")||!strcmp(ent->d_name,"..")) continue;
  std::string full=std::string(path)+"/"+ent->d_name;
  struct stat st;
  if(stat(full.c_str(),&st)==0 && S_ISDIR(st.st_mode))
   entries.push_back(std::string(prefix)+cleanName(ent->d_name));
 }
 closedir(d);
}
static std::string formatBytes(unsigned long long bytes);
static void loadUsbDirectory(const std::string& path) {
 entries.clear(); entryLabels.clear(); listSelected=0; listOffset=0;
 DIR* d=opendir(path.c_str());
 if(!d) { statusLine="USB PATH CANNOT BE OPENED: "+path; return; }
 struct dirent* ent;
 while((ent=readdir(d))!=nullptr && entries.size()<80) {
  if(!strcmp(ent->d_name,".")||!strcmp(ent->d_name,"..")) continue;
  std::string full=path+"/"+ent->d_name;
  struct stat st;
  if(lstat(full.c_str(),&st)!=0) continue;
  entries.push_back(full);
  entryLabels.push_back(std::string(S_ISDIR(st.st_mode)?"[DIR] ":"[FILE] ")+cleanName(ent->d_name));
 }
 closedir(d);
 usbCurrentPath=path; usbAtRoot=false;
 statusLine="BROWSING "+path+" - "+std::to_string(entries.size())+" ITEMS VISIBLE.";
}
static void loadUsbDevices() {
 entries.clear(); entryLabels.clear(); usbAtRoot=true; usbCurrentPath.clear();
 for(int i=0;i<8;++i) {
  std::string path="/mnt/usb"+std::to_string(i);
  DIR* d=opendir(path.c_str());
  if(!d) continue;
  closedir(d);
  struct statvfs fs;
  char label[256];
  if(statvfs(path.c_str(),&fs)==0) {
   unsigned long long total=(unsigned long long)fs.f_blocks*(unsigned long long)fs.f_frsize;
   unsigned long long freeb=(unsigned long long)fs.f_bavail*(unsigned long long)fs.f_frsize;
   std::snprintf(label,sizeof(label),"USB %d  %s FREE / %s TOTAL",i,formatBytes(freeb).c_str(),formatBytes(total).c_str());
  } else std::snprintf(label,sizeof(label),"USB %d  CONNECTED - CAPACITY UNAVAILABLE",i);
  entries.push_back(path); entryLabels.push_back(label);
 }
 if(entries.empty()) statusLine="NO USB MOUNT IS READABLE. CHECK CONNECTION OR PS4 APP SANDBOX PERMISSIONS.";
 else statusLine=std::to_string(entries.size())+" USB DEVICE(S) READABLE. PRESS X TO BROWSE.";
}
static void measureDirectory(const char* path,unsigned depth) {
 if(!path || depth>16 || gDataFileCount>=10000) return;
 DIR* d=opendir(path);
 if(!d) return;
 struct dirent* ent;
 while((ent=readdir(d))!=nullptr && gDataFileCount<10000) {
  if(!strcmp(ent->d_name,".")||!strcmp(ent->d_name,"..")) continue;
  std::string full=std::string(path)+"/"+ent->d_name;
  struct stat st;
  if(lstat(full.c_str(),&st)!=0) continue;
  if(S_ISDIR(st.st_mode)) measureDirectory(full.c_str(),depth+1);
  else if(S_ISREG(st.st_mode)) { gDataUsedBytes+=(unsigned long long)st.st_size; ++gDataFileCount; }
 }
 closedir(d);
}
static void refreshStorageUsage() {
 gDataUsedBytes=0; gDataFileCount=0;
 if(!gDataPath.empty()) measureDirectory(gDataPath.c_str(),0);
}
static std::string formatBytes(unsigned long long bytes) {
 char b[96];
 const double mib=1024.0*1024.0, gib=mib*1024.0;
 if(bytes>=1024ULL*1024ULL*1024ULL) std::snprintf(b,sizeof(b),"%.2f GB",double(bytes)/gib);
 else if(bytes>=1024ULL*1024ULL) std::snprintf(b,sizeof(b),"%.2f MB",double(bytes)/mib);
 else std::snprintf(b,sizeof(b),"%llu BYTES",bytes);
 return b;
}
static void loadPage(int which) {
 page=which; listSelected=0; listOffset=0; entries.clear(); entryLabels.clear(); selectedPath.clear();
 if(page==8) { loadUsbDevices(); return; }
 switch(page) {
  case 1:
   scanDirectories("/user/app","APP ");
   scanDirectories("/system/app","SYSTEM ");
   if(entries.empty()) statusLine="NO VISIBLE APP FOLDERS FOUND. PATH ACCESS MAY VARY.";
   else statusLine="READ ONLY INVENTORY. FOLDER NAMES ONLY; NO GAME DATA OPENED.";
   break;
  case 2:
   scanDirectories("/user/app","INSTALLED ");
   statusLine="READ ONLY INVENTORY. RETAIL GAME COPYING IS NOT IMPLEMENTED.";
   break;
  case 6:
   scanDirectories("/user/patch","PATCH ");
   scanDirectories("/user/addcont","ADDON ");
   statusLine="LOCAL PATCH AND ADDON FOLDER INVENTORY ONLY. NO DOWNLOADS OR INSTALLS.";
   break;
  default: break;
 }
}
static void chooseMenu() {
 switch(selected) {
  case 0: loadPage(1); break;
  case 1: page=3; statusLine="DISC DUMPING IS DISABLED. USE OFFICIAL CONSOLE BACKUP FEATURES."; break;
  case 2: loadPage(2); break;
  case 3: page=4; statusLine="RETAIL FPKG CREATION IS NOT SUPPORTED. NO LICENSES ARE READ OR CREATED."; break;
  case 4: loadPage(6); break;
  case 5: page=7; statusLine="SAVE EXPORT IS NOT IMPLEMENTED. USE PS4 SETTINGS TO EXPORT YOUR SAVES."; break;
  case 6: loadPage(8); break;
  case 7: page=9; statusLine="SETTINGS AND CONTROLLER STATUS."; break;
 }
}
static void back() { if(page==8&&!usbAtRoot) { loadUsbDevices(); return; } page=0; entries.clear(); entryLabels.clear(); selectedPath.clear(); statusLine="MAIN MENU. SELECT A MODULE WITH CROSS."; }
static void move(int delta) {
 if(page==0) { selected=(selected+MENU_COUNT+delta)%MENU_COUNT; }
 else if(!entries.empty()) {
  listSelected+=delta;
  if(listSelected<0) listSelected=0;
  if(listSelected>=(int)entries.size()) listSelected=(int)entries.size()-1;
  if(listSelected<listOffset) listOffset=listSelected;
  if(listSelected>=listOffset+12) listOffset=listSelected-11;
 }
}
static void activate() {
 if(page==0) { chooseMenu(); return; }
 if((page==1||page==2||page==6)&&!entries.empty()) {
  selectedPath=entries[listSelected];
  statusLine="SELECTED "+selectedPath+" - INVENTORY ONLY.";
 } else if(page==8&&!entries.empty()) {
  std::string path=entries[listSelected];
  if(usbAtRoot) loadUsbDirectory(path);
  else { struct stat st; if(lstat(path.c_str(),&st)==0&&S_ISDIR(st.st_mode)) loadUsbDirectory(path); else statusLine="FILE: "+entryLabels[listSelected]+" (VIEW ONLY)."; }
 }
}
static void drawPanelText(const std::string& s,int y=330) { text(810,y,s,3,{215,228,245,255},1000); }
static void draw() {
 SDL_SetRenderDrawColor(gRenderer,8,12,24,255); SDL_RenderClear(gRenderer);
 rect(0,0,SW,112,{13,24,48,255});
 text(72,34,"PS4 GAME VAULT",6,{235,244,255,255});
 text(74,132,"HOMEBREW DASHBOARD / VERSION 0.6",3,{105,190,255,255});
 rect(64,194,1792,2,{38,73,115,255});
 rect(64,226,650,760,{15,25,45,255});
 for(int i=0;i<MENU_COUNT;++i) {
  int y=250+i*77;
  if(i==selected){rect(82,y-10,612,62,{23,91,145,255});rect(82,y-10,7,62,{65,190,255,255});}
  text(112,y,menuItems[i],4,i==selected?SDL_Color{255,255,255,255}:SDL_Color{165,185,210,255});
 }
 rect(752,226,1104,760,{13,23,42,255});
 if(page==0) {
  text(808,270,"SELECTED TOOL",3,{105,190,255,255});
  text(808,330,menuItems[selected],6,{245,248,255,255});
  rect(808,410,990,2,{38,73,115,255});
  text(808,462,"STATUS",3,{105,190,255,255});
  text(808,515,statusLine,3,{210,222,240,255},990);
  text(808,650,"SELECT A MENU ITEM WITH CROSS TO OPEN IT.",3,{255,204,110,255});
 } else {
  const char* titles[]={"","GAME LIBRARY","INSTALLED GAME INVENTORY","DISC BACKUP","FPKG BUILDER","PKG INSTALLER","UPDATES AND DLC","SAVE BACKUP","USB MANAGER","SETTINGS"};
  text(808,258,titles[page],4,{245,248,255,255});
  rect(808,310,990,2,{38,73,115,255});
  if(page==1||page==2||page==6) {
   text(808,330,"FOLDERS FOUND",2,{105,190,255,255});
   int shown=0;
   for(int i=listOffset;i<(int)entries.size()&&shown<12;++i,++shown) {
    int y=370+shown*43;
    if(i==listSelected) rect(798,y-7,1010,36,{23,65,100,255});
    text(820,y,entries[i],3,i==listSelected?SDL_Color{255,255,255,255}:SDL_Color{175,195,220,255});
   }
   if(entries.empty()) drawPanelText("NO FOLDERS FOUND OR ACCESS IS UNAVAILABLE.",390);
   if(!selectedPath.empty()) drawPanelText(selectedPath,900);
  } else if(page==8) {
   drawPanelText(usbAtRoot?"CONNECTED USB DEVICES - LIVE MOUNT CHECK":"USB CONTENTS - "+usbCurrentPath,350);
   int shown=0;
   for(int i=listOffset;i<(int)entries.size()&&shown<12;++i,++shown) {
    int y=410+shown*43;
    if(i==listSelected) rect(798,y-7,1010,36,{23,65,100,255});
    text(820,y,entryLabels[i],3,i==listSelected?SDL_Color{255,255,255,255}:SDL_Color{175,195,220,255});
   }
   if(entries.empty()) drawPanelText(usbAtRoot?"NO READABLE USB DEVICES FOUND.":"THIS FOLDER IS EMPTY OR CANNOT BE READ.",450);
   drawPanelText(usbAtRoot?"PROBES /mnt/usb0 THROUGH /mnt/usb7":"X: OPEN FOLDER    CIRCLE: USB DEVICE LIST",900);
  } else if(page==9) {
   drawPanelText("TITLE ID: GVLT00001",370);
   drawPanelText("VERSION: 0.6",430);
   drawPanelText(gJoystick?cleanName(SDL_JoystickName(gJoystick)):"CONTROLLER: SDL JOYSTICK NOT DETECTED",490);
   drawPanelText("VIDEO MODE: 1920 X 1080",550);
   drawPanelText("D-PAD AND LEFT STICK NAVIGATION ENABLED.",610);
  } else {
   drawPanelText(statusLine,370);
   drawPanelText("THIS MODULE IS INTENTIONALLY NOT ENABLED.",520);
   drawPanelText("PROTECTED RETAIL DATA AND LICENSES ARE NEVER MODIFIED.",590);
  }
  text(808,920,"CROSS: SELECT    CIRCLE: BACK    OPTIONS: REFRESH",2,{150,175,205,255});
 }
 rect(64,1010,1792,2,{38,73,115,255});
 text(74,1035,"D-PAD / LEFT STICK: MOVE    X: OPEN    O: BACK    OPTIONS: REFRESH",2,{150,175,205,255});
 SDL_UpdateWindowSurface(gWindow);
}
int main(int,char**) {
 setvbuf(stdout,NULL,_IONBF,0);
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)!=0) return 1;
 gWindow=SDL_CreateWindow("PS4 Game Vault",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,SW,SH,0);
 if(!gWindow){SDL_Quit();return 2;}
 gSurface=SDL_GetWindowSurface(gWindow);
 if(!gSurface){SDL_DestroyWindow(gWindow);SDL_Quit();return 3;}
 gRenderer=SDL_CreateSoftwareRenderer(gSurface);
 if(!gRenderer){SDL_DestroyWindow(gWindow);SDL_Quit();return 4;}
 char* prefPath=SDL_GetPrefPath("PS4DEV6969","PS4GameVault");
 if(prefPath){gDataPath=prefPath;SDL_free(prefPath);}
 if(SDL_NumJoysticks()>0) gJoystick=SDL_JoystickOpen(0);
 while(running) {
  SDL_Event e;
  while(SDL_PollEvent(&e)) {
   if(e.type==SDL_QUIT) running=false;
   if(e.type==SDL_KEYDOWN) {
    switch(e.key.keysym.sym) {
     case SDLK_UP: case SDLK_w: move(-1); break;
     case SDLK_DOWN: case SDLK_s: move(1); break;
     case SDLK_RETURN: case SDLK_x: activate(); break;
     case SDLK_ESCAPE: case SDLK_BACKSPACE: back(); break;
     case SDLK_F5: case SDLK_F6: statusLine="REFRESHED."; if(page==1||page==2||page==6) loadPage(page); else if(page==8) { if(usbAtRoot) loadUsbDevices(); else loadUsbDirectory(usbCurrentPath); } break;
     default: break;
    }
   }
   if(e.type==SDL_JOYBUTTONDOWN) {
    switch(e.jbutton.button) {
     case 0: activate(); break;
     case 1: back(); break;
     case 9: statusLine="REFRESHED."; if(page==1||page==2||page==6) loadPage(page); else if(page==8) { if(usbAtRoot) loadUsbDevices(); else loadUsbDirectory(usbCurrentPath); } break;
     default: break;
    }
   }
   if(e.type==SDL_JOYHATMOTION) {
    if(e.jhat.value&SDL_HAT_UP) move(-1);
    else if(e.jhat.value&SDL_HAT_DOWN) move(1);
   }
   if(e.type==SDL_JOYAXISMOTION&&e.jaxis.axis==1) {
    bool up=e.jaxis.value < -16000, down=e.jaxis.value > 16000;
    if(up&&!stickUp) move(-1); else if(down&&!stickDown) move(1);
    stickUp=up; stickDown=down;
   }
  }
  draw(); SDL_Delay(16);
 }
 if(gJoystick) SDL_JoystickClose(gJoystick);
 SDL_DestroyRenderer(gRenderer); SDL_DestroyWindow(gWindow); SDL_Quit(); return 0;
}
