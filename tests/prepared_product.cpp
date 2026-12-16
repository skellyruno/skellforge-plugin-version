#include "PreparedProduct.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <thread>
#include <new>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d\n",__LINE__);std::abort();}}while(false)
thread_local bool callback=false;
std::atomic<unsigned> allocs{0},frees{0};
void* operator new(std::size_t n){if(callback)++allocs;if(auto* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{if(callback&&p)++frees;std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p)noexcept{::operator delete(p);}
void operator delete(void* p,std::size_t)noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t)noexcept{::operator delete(p);}
using namespace skellforge;
using Bytes=std::vector<unsigned char>;
Bytes read(const std::string& name){std::ifstream f(name,std::ios::binary);CHECK(bool(f));return Bytes{std::istreambuf_iterator<char>(f),{}};}
constexpr unsigned frames=1024;
template<class T> void run(const Bytes& a,const Bytes& b,const Bytes& foreign,const Bytes& forged){
    const Bytes* profiles[]={&a,&b};
    auto prepare=[&](const Bytes& bytes,std::uint64_t revision){return PreparedProduct::prepare(bytes.data(),bytes.size(),48000,frames,revision);};
    std::array<T,frames> l{},r{};for(unsigned i=0;i<frames;++i){l[i]=T(.15*std::sin(.017*i));r[i]=T(.71*l[i]);}
    const T* in[]={l.data(),r.data()};
    std::array<std::array<T,frames>,2> refsL{},refsR{};
    for(unsigned i=0;i<2;++i){auto h=prepare(*profiles[i],1);T* out[]={refsL[i].data(),refsR[i].data()};CHECK(h->process(in,out,frames,nullptr,0));}
    CHECK(std::any_of(refsL[0].begin(),refsL[0].end(),[](T v){return v!=T(0);})&&refsL[0]!=refsL[1]);
    PreparedProductSlot s(prepare(a,1));CHECK(s.contract().latency==512);
    auto corrupt=a;CHECK(!corrupt.empty());corrupt.at(corrupt.size()-1)^=1;bool rejected=false;try{auto bad=prepare(corrupt,2);(void)bad;}catch(const std::invalid_argument&){rejected=true;}CHECK(rejected);
    for(const auto* data:{&foreign,&forged}){auto bad=prepare(*data,2);CHECK(!s.publish(bad)&&bad);}
    auto wrongRate=PreparedProduct::prepare(a.data(),a.size(),96000,frames,2);CHECK(!s.publish(wrongRate)&&wrongRate);
    auto stale=prepare(a,1);CHECK(!s.publish(stale)&&stale);
    std::array<T,frames> x{},y{};T* out[]={x.data(),y.data()};std::uint64_t rev=0;
    auto candidate=prepare(b,2);CHECK(s.publish(candidate)&&!candidate);
    T* alias[]={x.data(),x.data()+1};CHECK(!s.process(in,alias,frames,nullptr,0,rev)&&rev==0);
    ForgeProductEvent bad{0,0,0.5};CHECK(!s.process(in,out,frames,&bad,1,rev)&&rev==0);
    callback=true;const auto ok=s.process(in,out,frames,nullptr,0,rev);callback=false;
    CHECK(ok&&rev==2&&x==refsL[1]&&y==refsR[1]);CHECK(s.reclaim());
    constexpr unsigned last=128;
    std::atomic<unsigned> seen{2};
    std::thread audio([&]{unsigned old=2;while(old<last){std::uint64_t rnum=0;callback=true;const bool success=s.process(in,out,frames,nullptr,0,rnum);callback=false;CHECK(success&&rnum>=old&&rnum<=old+1);if(rnum!=old){const auto i=unsigned(rnum)%2;CHECK(x==refsL[i]&&y==refsR[i]);old=unsigned(rnum);seen.store(old,std::memory_order_release);}}});
    for(unsigned i=3;i<=last;++i){auto next=prepare(*profiles[i%2],i);while(!s.publish(next)){s.reclaim();std::this_thread::yield();}while(seen.load(std::memory_order_acquire)<i){s.reclaim();std::this_thread::yield();}s.reclaim();}
    audio.join();s.reclaim();
}
int main(int argc,char** argv){CHECK(argc==2);callback=true;auto* probe=::operator new(17);::operator delete(probe);callback=false;CHECK(allocs==1&&frees==1);allocs=0;frees=0;const std::string root=argv[1];auto a=read(root+"/profile0.bin"),b=read(root+"/profile1.bin"),foreign=read(root+"/foreign.bin"),forged=read(root+"/forged.bin");run<float>(a,b,foreign,forged);run<double>(a,b,foreign,forged);CHECK(allocs==0&&frees==0);std::puts("PASS: original Unified runtime, 254 published revisions across float/double, bit-exact first blocks, full contract and buffer rejection, zero observed C++ new/delete in callbacks");}
