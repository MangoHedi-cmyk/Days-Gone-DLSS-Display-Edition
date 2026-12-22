// Game-thread widget fixture for the Steam Display panel. No game assets are loaded.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "native_display.hpp"
#include <cassert>
#include <map>
#include <vector>
#include <memory>
#include <iostream>
namespace days_gone_dlss::upscaler {
Settings mocked{};
Settings currentSettings(){return mocked;}
void applySettings(const Settings& s){mocked=s;}
void log(std::string_view s){ std::cout << s << std::endl; }
}
namespace dg::native_display::detail {
Address intern(const wchar_t* s) {
    static std::map<std::wstring,Address> m;
    auto& x = m[s]; if (!x) x=m.size()+3; return x;
}
struct Obj {alignas(16) char d[2048]{};};
Obj root, box, rows[stock + Count], stepper, slider, scroll, button, vt;
void* rowptrs[stock + Count]{};
int allocated{}, created{}, failAt=-1;
int start{};
void init() {
  at<Address>(&stepper,0x18)=intern(L"OptionStepper_C");
  at<Address>(&slider,0x18)=intern(L"OptionSlider_C");
  at<void*>(&rows[3],0x10)=&slider;
  at<Address>(&scroll,0x18)=intern(L"ScrollBox");
  at<Address>(&button,0x18)=intern(L"OptionButton_C");
  at<void*>(&box,0x10)=&scroll; at<int>(&box,0x120)=stock;
  at<void*>(&root,0x248)=&box;
  at<Array<void*>>(&root,0x250)={rowptrs,stock,stock + Count};
  at<void*>(&rows[0],0x10)=&stepper;
  at<void*>(&rows[0],0)=&vt;
  at<Address>(&vt,0x470)=base()+0x7DEAD0;
  at<Address>(&rows[0],0x18)=intern(L"WindowMode"); at<void*>(&rows[stock-1],0x10)=&button;
  for(int n=0;n<stock;++n)rowptrs[n]=&rows[n];
}
std::map<void*,std::vector<FText>> arrays;
std::vector<std::unique_ptr<std::wstring>> storage;
void* owner(void*) { return &root; }
void* create(void* p, void* type, void*) {
 assert(p==&root);assert(type == (created==Sharpness ? &slider : &stepper));
 auto w=&rows[stock+created++];at<void*>(w,0x10)=type;return w;
}
FText* alloc(void*,size_t len,unsigned) { ++allocated; return static_cast<FText*>(calloc(len,1)); }
void dispose(Array<FText>* a) {assert(a->size==a->capacity);free(a->data);--allocated;}
FText* convert(FText* output, const Array<const wchar_t>* input) {
 assert(input->size==int(wcslen(input->data))+1);
 storage.push_back(std::make_unique<std::wstring>(input->data));
 output->data=reinterpret_cast<Address>(storage.back().get()); return output;
}
FText* moveText(FText* a,FText* b){std::swap(*a,*b);return a;}
Array<FText>* copyText(Array<FText>* dst,const Array<FText>* src) {
 auto& vec=arrays[dst];vec.assign(src->data,src->data+src->size);
 *dst={vec.data(),src->size,src->size};return dst;
}
void range(void* w,float min,float max,float step) {
 assert(step==1);
 at<float>(w,0x2F4)=min;
 at<int>(w,0x308)=int(max-min+1);
 at<float>(w,0x30C)=std::clamp(at<float>(w,0x30C),min,max);
}
void set(void* w,int item){ at<float>(w,0x30C)=static_cast<float>(item); }
int get(void* w) { return static_cast<int>(at<float>(w,0x30C));}
void* add(void* b, void* w) {
 if (at<int>(b,0x120)==failAt) return nullptr;
 at<int>(b,0x120)++; return w;
}
bool remove(void* b, void*) { at<int>(b,0x120)--; return true; }
void hook(void* p, void* w) {
 auto& t=at<Array<void*>>(p,0x250);
 t.data[t.size++]=w;
}
Address mock(Address r) {
#define MAP(x,name) case x: return reinterpret_cast<Address>(&name)
 switch (r) {
 MAP(0x2277380,owner);
 MAP(0x226AA20,create);
 MAP(0x19740C0,alloc);
 MAP(0x2935EB0,convert);
 MAP(0x1981720,moveText);
 MAP(0x51AAD0,copyText);
 MAP(0x434C00,dispose);
 MAP(0x7E8BD0,range);
 MAP(0x22602C0,add);
 MAP(0x22A0950,remove);
 MAP(0x7E6B00,hook);
 MAP(0x7DEEB0,get);
 MAP(0x7E7C10,set);
 default:std::abort();
 }
}
std::wstring text(FText t) { return *reinterpret_cast<std::wstring*>(t.data); }
std::wstring valueShown(int i) {
 auto w=rowptrs[stock+i];
 return text(at<Array<FText>>(w,0x2D0).data[get(w)-int(at<float>(w,0x2F4))]);
}
void exercise() {
 assert(run(&root));
 assert(allocated==0&&created==Count);
 assert(at<int>(&box,0x120)==stock + Count);
 assert(at<int>(&root,0x258)==stock + Count);
 static_assert(lengths[Latency] == 3);
 assert(run(&root));
 for(int i=0;i<Count;++i) {
   auto w=rowptrs[stock+i];
   assert(text(at<FText>(w,0x280))==names[i]);assert(text(at<FText>(w,0x298))==help[i]);
   std::wcout<<names[i]<<L"  "<<valueShown(i)<<std::endl;
 }
 auto modify=[](int row,int index) {
   set(rowptrs[stock+row],index); assert(run(&root));dg::native_display::sync();assert(run(&root));
   assert(allocated==0);assert(created==Count);
 };
 modify(Generation,5);assert(valueShown(Generation)==L"6x");assert(valueShown(Mode)==L"DLAA");assert(valueShown(Latency)==L"ON");
 assert(at<float>(rowptrs[stock+Latency],0x2F4)==1);
 modify(Generation,0);assert(valueShown(Latency)==L"OFF");assert(at<float>(rowptrs[stock+Latency],0x2F4)==0);
 modify(Latency,2);modify(Generation,6);assert(valueShown(Latency)==L"ON + BOOST");modify(Mode,0);
 assert(valueShown(Generation)==L"1x (OFF)");assert(valueShown(Latency)==L"ON + BOOST");
 modify(Pacing,paceIndex(120));assert(mocked.pacingFps==120 && valueShown(Pacing)==L"120 FPS");
 for(int i=1;i<=6;++i) {
   modify(Generation,i);
   assert(mocked.pacingFps==120 && valueShown(Latency)==L"ON + BOOST");
   assert(at<int>(rowptrs[stock+Latency],0x2D8)==2);
 }
 modify(Generation,0);assert(valueShown(Pacing)==L"120 FPS");
 assert(at<int>(rowptrs[stock+Latency],0x2D8)==3);
 modify(Pacing,0);assert(valueShown(Pacing)==L"OFF");
 for (int n=0; n<=100; ++n) {
   modify(Sharpness,n);
   assert(valueShown(Sharpness)==std::to_wstring(n)+L"%");
   assert(std::abs(mocked.sharpness - n/100.f) < .000001f);
 }
 modify(Scale,0);modify(Sharpness,100);modify(Bias,0);modify(Model,4);
 assert(valueShown(Scale)==L"33%");assert(valueShown(Sharpness)==L"100%");assert(valueShown(Bias)==L"-2.00");assert(valueShown(Model)==L"M");
}
}
int main(int argc,char** argv){
 using namespace dg::native_display::detail;
 init(); if(argc==1) exercise(); else if(std::string_view(argv[1])=="missing") {
   at<void*>(&rows[3],0x10)=&stepper;
   assert(!run(&root)); assert(created==0); assert(allocated==0);
 } else {
   failAt=std::atoi(argv[1]);assert(!run(&root));
   assert(at<int>(&box,0x120)==9);assert(at<int>(&root,0x258)==9);
   assert(allocated==0);
 }
}
