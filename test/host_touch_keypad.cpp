#include "TouchKeypad.h"
#include "DisplayTheme.h"
#include "AnalogMeter.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
int main(){
  using namespace touchkeys;
  for(bool full:{false,true}){
    for(int i=0;i<9;i++){
      auto r=button(i,full);
      const int expected[]={7,8,9,4,5,6,2,1,3};int k=expected[i];
      assert(keyAt(r.x+r.w/2,r.y+r.h/2,full)==k);
      assert(keyAt(r.x,r.y,full)==k);
      assert(keyAt(r.x+r.w-1,r.y+r.h-1,full)==k);
      assert(keyAt(r.x+r.w,r.y,full)==0);
      assert(keyAt(r.x,r.y+r.h,full)==0);
      assert(!debugToggle().contains(r.x,r.y));
      assert(!fullReturn().contains(r.x,r.y));
      for(int y=r.y;y<r.y+r.h;y++)for(int x=r.x;x<r.x+r.w;x++){
        assert(full?!fullDial().contains(x,y):!abmeter::meterTap(x,y));
      }
    }
    assert(keyAt(640,360,full)==0);
    assert(keyAt(5,5,full)==0);
  }
  assert(theme::day.brightness>theme::night.brightness);
  assert(theme::day.bg!=theme::night.bg&&theme::day.face!=theme::night.face);
  assert(themeToggle(false).contains(500,25)&&themeToggle(true).contains(100,25));
  puts("Touch keypad centers, boundaries, gaps, and non-overlapping meter: PASS");
}
