#pragma once
#include <stdint.h>
#include <stddef.h>

namespace blekey {
enum class State:uint8_t { Off, Init, Scan, Connecting, Ready, Failed };
struct Snapshot { State state; int32_t pin; };
enum class Key:uint8_t { None, N0, N1, N2, N3, N4, N5, N6, N7, N8, N9, Enter, Tab, Night, Day, Map };
inline Key usage(uint8_t u) {
    if(u>=0x59 && u<=0x61) return Key(int(Key::N1)+u-0x59);
    if(u>=0x1e && u<=0x26) return Key(int(Key::N1)+u - 0x1e);
    if(u==0x62 || u==0x27) return Key::N0;
    if(u==0x58 || u==0x28) return Key::Enter;
    if(u==0x2b) return Key::Tab;
    if(u==0x54 || u==0x38) return Key::Night;
    if(u==0x55) return Key::Day;
    if(u==0x63 || u==0x37) return Key::Map; // keypad decimal / period
    return Key::None;
}
// Physical 1=Rain, 2=-H. Logical screen keys intentionally unchanged.
inline int logical(Key k) {
    if(k==Key::N1)return 2;
    if(k==Key::N2)return 1;
    if(k>=Key::N3&&k<=Key::N9)return int(k)-int(Key::N0);
    return 0;
}
inline const char* label(Key k) {
    switch(k){
        case Key::N0:return "Full screen";
        case Key::N1:return "Rain";
        case Key::N2:return "-H";
        case Key::N3:return "SHP";
        case Key::N4:return "S";
        case Key::N5:return "W";
        case Key::N6:return "D";
        case Key::N7:return "Aset";
        case Key::N8:return "Bset";
        case Key::N9:return "Zero";
        case Key::Enter:return "Close";
        case Key::Tab:return "Next screen";
        case Key::Night:return "NightMode";
        case Key::Day:return "DayMode";
        case Key::Map:return "Work Map";
        default:return "-";
    }
}
// Only the real device's demonstrated keyboard report: 8 bytes, no report ID
// prefix. Require a full release between actions; chords and modifiers ignored.
struct Decoder {
    bool held=false;
    Key feed(const uint8_t* p,size_t n){
        if(!p||n!=8||p[1]!=0)return Key::None;
        unsigned count=0;uint8_t u=0;
        for(size_t i=2;i<8;i++)if(p[i]){++count;u=p[i];}
        if(!count&&!p[0]){held=false;return Key::None;}
        if(held)return Key::None;
        held=true;
        if(p[0]||count!=1)return Key::None;
        return usage(u);
    }
};
struct Event { Key key; uint32_t stamp,generation; };
inline bool fresh(const Event& e,uint32_t now,uint32_t generation){
    return e.key!=Key::None && e.generation==generation && uint32_t(now-e.stamp)<=500;
}
}
