#include <cassert>
#include <initializer_list>
#include "BleKeyInput.h"
using namespace blekey;
int main(){
    Decoder d;uint8_t a[]={0,0,0x59,0,0,0,0,0};
    assert(d.feed(a,8)==Key::N1&&logical(Key::N1)==2);
    assert(d.feed(a,8)==Key::None);
    a[2]=0;assert(d.feed(a,8)==Key::None);
    a[2]=0x5a;assert(d.feed(a,8)==Key::N2&&logical(Key::N2)==1);
    for(unsigned i=1;i<=9;i++){
        assert(usage(0x58+i)==Key(int(Key::N0)+i));
        assert(usage(0x1d+i)==Key(int(Key::N0)+i));
    }
    assert(usage(0x62)==Key::N0&&usage(0x58)==Key::Enter);
    assert(usage(0x53)==Key::None);
    a[2]=0;d.feed(a,8);a[2]=0x5f;a[3]=0x60;
    assert(d.feed(a,8)==Key::None);a[3]=0;assert(d.feed(a,8)==Key::None);
    a[2]=0;d.feed(a,8);a[0]=2;a[2]=0x5f;assert(d.feed(a,8)==Key::None);
    a[0]=a[2]=0;d.feed(a,8);a[2]=0x5f;
    assert(d.feed(a,7)==Key::None);assert(d.feed(a,8)==Key::N7);
    // Single-key releases for Tab, keypad divide and multiply.
    for(auto code: {uint8_t(0x2b),uint8_t(0x54),uint8_t(0x55),uint8_t(0x38)}){
        a[2]=0;d.feed(a,8);a[2]=code;
        Key expected = code==0x2b?Key::Tab:code==0x55?Key::Day:Key::Night;
        assert(d.feed(a,8)==expected);assert(d.feed(a,8)==Key::None);
        assert(logical(expected)==0);
    }
    for(auto code:{uint8_t(0x63),uint8_t(0x37)}){
        a[2]=0;d.feed(a,8);a[2]=code;
        assert(d.feed(a,8)==Key::Map);assert(d.feed(a,8)==Key::None);
        assert(logical(Key::Map)==0);
    }
    Event e{Key::N3,100,4};assert(fresh(e,600,4));assert(!fresh(e,601,4));assert(!fresh(e,100,5));
    e.stamp=0xfffffff0;assert(fresh(e,10,4));
}
