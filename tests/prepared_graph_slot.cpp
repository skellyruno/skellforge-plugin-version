#include "PreparedGraphSlot.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <memory>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d\n",__LINE__);std::abort();}}while(false)
thread_local bool callback=false;
std::atomic<unsigned> made{0},gone{0},rt_destroy{0};
struct Graph {
    unsigned revision;
    explicit Graph(unsigned r):revision(r){++made;}
    ~Graph(){if(callback)++rt_destroy;++gone;}
    float process(float v)noexcept{return v*static_cast<float>(revision);}
};
int main(){
    using Slot=skellforge::PreparedGraphSlot<Graph>;
    {
        Slot s(std::make_unique<Graph>(1),42,0);
        auto invalid=std::make_unique<Graph>(2);
        CHECK(!s.publish(invalid,43,0)&&invalid);CHECK(!s.publish(invalid,42,1)&&invalid);
        CHECK(s.publish(invalid,42,0)&&!invalid);
        auto later=std::make_unique<Graph>(3);CHECK(!s.publish(later,42,0)&&later);
        callback=true;CHECK(s.beginBlock()->revision==2);callback=false;
        CHECK(s.publish(later,42,0));callback=true;CHECK(s.beginBlock()->revision==2);callback=false;
        CHECK(s.reclaim());callback=true;CHECK(s.beginBlock()->revision==3);callback=false;CHECK(s.reclaim());
    }
    constexpr unsigned count=20000;
    {
        Slot s(std::make_unique<Graph>(1),42,0);std::atomic<unsigned> observed{1};
        std::thread audio([&]{callback=true;unsigned old=1;while(old<count){auto* g=s.beginBlock();CHECK(g&&g->revision>=old&&g->revision<=count);old=g->revision;CHECK(g->process(.5f)==old*.5f);observed.store(old,std::memory_order_release);}callback=false;});
        for(unsigned i=2;i<=count;++i){auto g=std::make_unique<Graph>(i);while(!s.publish(g,42,0)){s.reclaim();std::this_thread::yield();}s.reclaim();}
        while(observed.load(std::memory_order_acquire)<count){s.reclaim();std::this_thread::yield();}audio.join();s.reclaim();
    }
    CHECK(rt_destroy==0&&made==gone);std::printf("PASS: %u created and reclaimed, %u callback destructions; 20000 sequential revisions across two threads\n",made.load(),rt_destroy.load());
}
