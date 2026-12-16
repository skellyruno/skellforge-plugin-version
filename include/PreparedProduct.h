#pragma once
// Host-facing bridge to the original generated Forge product ABI. Preparation,
// publication and reclamation: one control thread. process(): one audio thread.
// A structural change or rate/block/latency change requires a stopped host.
#include "PreparedGraphSlot.h"
#include "ForgeUnifiedProduct.h"
#include "AudioBufferContract.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <vector>
extern "C" {
unsigned forge_product_state_size(void*) noexcept;
int forge_product_get_state(void*,unsigned char*,std::size_t) noexcept;
}
namespace skellforge {
struct ProductContract {
    std::array<unsigned char,32> fingerprint{};
    std::array<std::uint32_t,40> ids{};
    std::vector<unsigned char> graph;
    double rate{};
    unsigned count{},capacity{},latency{};
    bool same(const ProductContract& o)const noexcept {
        return fingerprint==o.fingerprint&&ids==o.ids&&graph==o.graph&&rate==o.rate&&count==o.count&&capacity==o.capacity&&latency==o.latency;
    }
};
class PreparedProduct final {
    struct Deleter { void operator()(void* p)const noexcept{forge_product_destroy(p);} };
    std::unique_ptr<void,Deleter> handle_;
    ProductContract contract_;
    std::uint64_t revision_;
    static std::uint32_t u32(const unsigned char* p)noexcept{return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
    PreparedProduct(std::unique_ptr<void,Deleter> h,ProductContract c,std::uint64_t r):handle_(std::move(h)),contract_(std::move(c)),revision_(r){}
public:
    static std::unique_ptr<PreparedProduct> prepare(const unsigned char* bytes,std::size_t size,double rate,unsigned capacity,std::uint64_t revision){
        if(!revision||!bytes||size<124||size>20000||std::memcmp(bytes,"SKFUP001",8)||!std::isfinite(rate))throw std::invalid_argument("Invalid product envelope");
        const auto count=u32(bytes+12),length=u32(bytes+8);
        if(!count||count>40||count%5||length<16||std::size_t(length)+48+12*count+4!=size)throw std::invalid_argument("Invalid product extent");
        std::unique_ptr<void,Deleter> h(forge_product_create(rate,capacity,bytes,size));
        if(!h)throw std::invalid_argument("Original Forge runtime refused product");
        ProductContract c{};c.rate=rate;c.capacity=capacity;c.count=count;c.latency=forge_product_latency(h.get());
        std::copy_n(bytes+16,32,c.fingerprint.begin());
        for(unsigned i=0;i<count;++i)c.ids[i]=u32(bytes+48+12*i);
        c.graph.assign(bytes+48+12*count,bytes+size-4);
        std::array<unsigned char,352> state{};
        if(forge_product_state_size(h.get())!=32+8*count||!forge_product_get_state(h.get(),state.data(),32+8*count)||!std::equal(c.fingerprint.begin(),c.fingerprint.end(),state.begin()))throw std::invalid_argument("Prepared state contract differs");
        return std::unique_ptr<PreparedProduct>(new PreparedProduct(std::move(h),std::move(c),revision));
    }
    const ProductContract& contract()const noexcept{return contract_;}
    std::uint64_t revision()const noexcept{return revision_;}
    template<class T> bool process(const T*const* in,T*const* out,std::size_t n,const ForgeProductEvent* events,unsigned count)noexcept{
        static_assert(std::is_same_v<T,float>||std::is_same_v<T,double>);
        if constexpr(std::is_same_v<T,float>)return forge_product_process32(handle_.get(),in,out,n,events,count)!=0;
        else return forge_product_process64(handle_.get(),in,out,n,events,count)!=0;
    }
};
class PreparedProductSlot final {
    const ProductContract contract_;
    std::uint64_t published_;
    PreparedGraphSlot<PreparedProduct> slot_;
    static const PreparedProduct& checked(const std::unique_ptr<PreparedProduct>& p){if(!p)throw std::invalid_argument("Initial prepared product required");return *p;}
public:
    explicit PreparedProductSlot(std::unique_ptr<PreparedProduct> initial):contract_(checked(initial).contract()),published_(checked(initial).revision()),slot_(std::move(initial),1,contract_.latency){}
    const ProductContract& contract()const noexcept{return contract_;}
    // Exact byte and parameter contract match. Do not trust a caller-supplied token
    // or merely the fingerprint embedded in a capsule. All comparison is off RT.
    bool publish(std::unique_ptr<PreparedProduct>& candidate)noexcept{
        if(!candidate||candidate->revision()<=published_||!contract_.same(candidate->contract()))return false;
        const auto r=candidate->revision();if(!slot_.publish(candidate,1,contract_.latency))return false;published_=r;return true;
    }
    bool reclaim()noexcept{return slot_.reclaim();}
    template<class T> bool process(const T*const* in,T*const* out,std::size_t n,const ForgeProductEvent* events,unsigned count,std::uint64_t& revision)noexcept{
        // Preflight before consuming a pending revision. No allocation or lock.
        if(n>contract_.capacity||count>4096||(!events&&count)||!forgehost::stereoBuffers(in,out,n))return false;
        unsigned last=0;
        for(unsigned i=0;i<count;++i){const auto& e=events[i];if(e.offset<last||e.offset>n||!std::isfinite(e.value)||e.value<0||e.value>1||std::find(contract_.ids.begin(),contract_.ids.begin()+contract_.count,e.id)==contract_.ids.begin()+contract_.count)return false;last=e.offset;}
        auto* p=slot_.beginBlock();if(!p||!p->process(in,out,n,events,count))return false;
        revision=p->revision();return true;
    }
};
}
