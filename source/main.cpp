#include "audio/player.hpp"
#include "library/library.hpp"
#include <citro2d.h>
#include <algorithm>
#include <cstdio>
#include <cmath>

namespace {
u32 rgb(unsigned hex) { return C2D_Color32(hex >> 16, hex >> 8, hex, 255); }
const u32 bg = rgb(0x080a10), panel = rgb(0x131827), accent = rgb(0xb7a6ef),
          white = rgb(0xf4f5ff), muted = rgb(0x929db6), dusk = rgb(0x302a45);
C2D_TextBuf buffer;
void rect(float x, float y, float w, float h, u32 color) {
    C2D_DrawRectSolid(x,y,0,w,h,color);
}
void label(const std::string& value,float x,float y,float scale,u32 color,float width=380) {
    C2D_Text t;
    std::string line = value;
    C2D_TextParse(&t,buffer,line.c_str());
    float pixels = t.width * scale;
    if (pixels > width) {
        size_t end = std::max<size_t>(1, line.size() * width / pixels);
        do {
            while (end > 0 && (static_cast<unsigned char>(line[end]) & 0xc0) == 0x80) --end;
            auto shortened = line.substr(0,end) + "...";
            C2D_TextParse(&t,buffer,shortened.c_str());
            if (t.width * scale <= width || !end) break;
            --end;
        } while (true);
    }
    C2D_DrawText(&t,C2D_WithColor,x,y,0,scale,scale,color);
}
std::string clockText(float value) {
    int seconds = std::max(0,(int)value);
    char out[24];
    snprintf(out,sizeof out,"%d:%02d",seconds/60,seconds%60);
    return out;
}
const char* statusName(Status s) {
    switch(s) {
    case Status::Ready: return "Listo";
    case Status::Playing: return "Reproduciendo";
    case Status::Paused: return "En pausa";
    case Status::Ended: return "Fin de la cola";
    case Status::Invalid: return "MP3 ilegible";
    case Status::NoDSP: return "Revisa tu DSP";
    case Status::NoMemory: return "Audio no disponible";
    }
    return "";
}
void cover(float x,float y,float size) {
    float k=size/128;
    C2D_DrawRectangle(x,y,0,size,size,rgb(0x242037),rgb(0x242037),rgb(0x82739b),rgb(0x82739b));
    C2D_DrawCircleSolid(x+76*k,y+54*k,0,31*k,rgb(0xe6d3be));
    for (int i=0;i<7;++i) rect(x+(12+i*17)*k,y+(8+(i*13)%31)*k,k,k,white);
    C2D_DrawTriangle(x,y+99*k,dusk,x+50*k,y+65*k,dusk,x+128*k,y+110*k,dusk,0);
    C2D_DrawTriangle(x,y+110*k,panel,x+91*k,y+75*k,panel,x+128*k,y+110*k,panel,0);
    rect(x,y+109*k,size,19*k,panel);
}
void top(const Playback& s,const std::string& name,bool large) {
    label("RetroMusic",16,8,.53f,white);
    label("MIDNIGHT",310,14,.32f,accent);
    if (!large) {
        cover(16,49,135);
        label(statusName(s.status),171,56,.42f,accent);
        label(name,171,82,.62f,white,212);
        label("Biblioteca SD",171,115,.41f,muted);
    } else label(name,16,49,.59f,white);
    float x=large?16:171, y=large?130:160, step=large?11.5f:6.5f;
    for(unsigned i=0;i<s.envelope.size();++i) {
        float h=1+std::min(1.f,s.envelope[i]*3)*(large?88:34);
        rect(x+i*step,y-h/2,step*.62f,h,accent);
    }
    float ratio=s.duration?std::clamp(s.seconds/s.duration,0.f,1.f):0;
    rect(16,201,368,3,dusk);
    rect(16,201,368*ratio,3,accent);
    label(clockText(s.seconds),16,211,.38f,muted);
    label(clockText(s.duration),347,211,.38f,muted);
}
}

int main() {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) { gfxExit(); return 1; }
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) { C3D_Fini(); gfxExit(); return 1; }
    C2D_Prepare();
    auto* upper = C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    auto* lower = C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    buffer=C2D_TextBufNew(8192);
    if (upper && lower && buffer) {
        auto tracks = scanMusic("sdmc:/Music");
        Player player(tracks);
        int selected=0;
        bool large=false;
        while (aptMainLoop()) {
            hidScanInput();
            u32 keys=hidKeysDown();
            if (keys&KEY_START) break;
            auto s=player.state();
            int last=std::max(0,(int)tracks.size()-1);
            if (keys&KEY_UP) selected=std::max(0,selected-1);
            if (keys&KEY_DOWN) selected=std::min(last,selected+1);
            if (keys&KEY_L) player.send(Action::Previous);
            if (keys&KEY_R) player.send(Action::Next);
            if (keys&KEY_LEFT) player.send(Action::Seek,-5);
            if (keys&KEY_RIGHT) player.send(Action::Seek,5);
            if (keys&KEY_X) large=!large;
            if (keys&KEY_B) player.send(Action::Stop);
            bool activate=keys&KEY_A;
            int first=(selected/4)*4;
            if (keys&KEY_TOUCH) {
                touchPosition p; hidTouchRead(&p);
                if (p.py>=45 && p.py<157) {
                    int row=first+(p.py-45)/28;
                    if (row<(int)tracks.size()) { selected=row; activate=true; }
                } else if (p.py>=163 && p.py<205) player.send(Action::Toggle);
                else if (p.py>=209) {
                    if (p.px<80) selected=std::max(0,selected-4);
                    else if(p.px<160) selected=std::min(last,selected+4);
                    else player.send(Action::Volume,p.px<240?-10:10);
                }
            }
            if (activate && !tracks.empty())
                player.send(s.track==selected?Action::Toggle:Action::Play,selected);
            std::string current=s.track>=0?trackTitle(tracks[s.track]):"Elige una pista";
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TextBufClear(buffer);
            C2D_TargetClear(upper,bg);
            C2D_SceneBegin(upper);
            top(s,current,large);
            C2D_TargetClear(lower,bg);
            C2D_SceneBegin(lower);
            label("Biblioteca",12,6,.66f,white);
            label(std::to_string(tracks.size())+" MP3",239,15,.40f,muted);
            if (tracks.empty()) label("Pon tus MP3 en /Music de la SD",12,70,.45f,muted);
            for(int i=first;i<std::min((int)tracks.size(),first+4);++i) {
                float y=45+28*(i-first);
                if (selected==i) {rect(5,y,310,27,panel);rect(5,y+4,2,18,accent);}
                label(std::to_string(i+1),13,y+4,.39f,muted);
                label(trackTitle(tracks[i]),40,y+2,.49f,i==s.track?accent:white,260);
            }
            rect(6,163,308,42,dusk);
            cover(10,168,32);
            label(current,49,164,.44f,white,194);
            label(statusName(s.status),49,183,.35f,accent);
            label(s.status==Status::Playing?"II":">",280,167,.65f,white);
            label("Pág. -",13,214,.4f,muted);label("Pág. +",91,214,.4f,muted);
            label("Vol. -",171,214,.4f,muted);label("Vol. +",250,214,.4f,muted);
            C3D_FrameEnd(0);
        }
    }
    if (buffer) C2D_TextBufDelete(buffer);
    C2D_Fini(); C3D_Fini(); gfxExit();
    return 0;
}

