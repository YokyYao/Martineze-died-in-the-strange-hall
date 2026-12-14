#include "../Unreal/RainMuseum/Source/RainMuseum/StoryThreads.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using Talk=RainWalk::Conversation;
int main(){
    int tests=0;
    uint64_t unlocked=0,all=0;
    for(int q=0;q<52;q++){
        if((q>=12&&q<20)||(q>=40&&q<44))assert(!Talk::question(q)&&!Talk::answer(q));
        const char* topic=Talk::topic(q);
        assert((topic[0]!=0)==Talk::question(q));
        if(Talk::question(q)){
            for(auto word:{"？","书签","时间","铜环","男孩","报告","船","脚印","颜色","钟","窗","门","画","声音"})assert(!std::strstr(topic,word));
            for(int j=0;j<q;j++)assert(std::strcmp(Talk::topic(j),topic));
            all|=Talk::flag(q);assert(Talk::answer(q+1));}
    }
    for(int g=0;g<4;++g)for(int seen=0;seen<32;seen++)for(int offset=0;offset<3;++offset){
        uint64_t memory=0;
        for(int i=0;i<45;++i){
            auto q=Talk::next((i+offset)%3,seen,memory,g);
            if(q>=44)assert(q==44+2*g && !(memory&Talk::flag(q)));
            assert(Talk::question(q));
            if(q==6||q==28)assert(seen&1);
            if(q==30||q==32)assert(seen&4);
            if(q==10||q==38||q==8)assert(seen&8);
            if(q==34||q==36)assert(seen&16);
            int key=q==20?0:q==22?2:q==24?4:q==26?24:q==28?6:q==32?30:q==36?34:q==38?10:-1;
            if(key>=0)assert(memory&Talk::flag(key));
            memory|=Talk::flag(q);++tests;
        }
        unlocked|=memory;
    }
    assert(unlocked==all&&__builtin_popcountll(all)==20);
    printf("All 20 spoken exchanges accessible, no premature follow-ups in %d transitions.\n",tests);
}
