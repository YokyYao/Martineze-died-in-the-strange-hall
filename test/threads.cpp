#include "../Unreal/RainMuseum/Source/RainMuseum/StoryThreads.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using Talk=RainWalk::Conversation;
namespace Archive {
using TCHAR=char;
#define TEXT(x) x
#include "../Unreal/RainMuseum/Source/RainMuseum/RecallBank.inl"
#undef TEXT
bool hasQuestion(const char* zh){
    for(const auto& q:Questions)if(!std::strcmp(q.Zh,zh))return *q.File&&*q.En;
    return false;
}
void hasReply(const char* id,int required){
    for(const auto& reply:Replies)if(!std::strcmp(reply.Id,id)){
        assert(reply.Required==required&&*reply.Zh&&*reply.En&&*reply.File);return;
    }
    assert(!"Missing recorded reply");
}
}
int main(){
    uint64_t all=0;
    for(int q=0;q<52;q++){
        if((q>=12&&q<20)||(q>=40&&q<44))assert(!Talk::question(q)&&!Talk::answer(q));
        const char* topic=Talk::topic(q);
        assert((topic[0]!=0)==Talk::question(q));
        if(Talk::question(q)){
            for(auto word:{"？","书签","时间","铜环","男孩","报告","船","脚印","颜色","钟","窗","门","画","声音"})assert(!std::strstr(topic,word));
            for(int j=0;j<q;j++)assert(std::strcmp(Talk::topic(j),topic));
            all|=Talk::flag(q);assert(Talk::answer(q+1));}
    }
    assert(__builtin_popcountll(all)==20);
    uint64_t saved=Talk::flag(38)|Talk::flag(30); // previous builds used these for evidence
    for(int seat=0;seat<3;++seat){
        assert(!Talk::asked(saved,seat)&&Talk::unasked(saved)==seat);
        int id=Talk::next(seat,0,0);
        for(int seen:{0,1,137,255})for(int gesture:{0,1,2,3})
            assert(id==Talk::next(seat,seen,all,gesture));
        const auto& line=Talk::Openers[seat];
        assert(Archive::hasQuestion(line.ask));
        Archive::hasReply(line.first,0);Archive::hasReply(line.second,0);
        saved|=Talk::flag(id);
        assert(Talk::asked(saved,seat)&&Talk::next(seat,255,saved)==id);
    }
    assert(Talk::unasked(saved)==3&&!Talk::canPresent(255,0)&&!Talk::canPresent(255,9));
    for(int n=1;n<=Talk::Count;n++){
        const int bit=1<<(n-1);
        assert(!Talk::canPresent(255^bit,n)&&Talk::canPresent(bit,n));
        const auto& item=Talk::Items[n-1];
        assert(*item.prompt&&Archive::hasQuestion(item.ask));
        Archive::hasReply(item.first,bit);Archive::hasReply(item.answer,bit);
    }
    puts("PASS · 3 fixed two-line exchanges, legacy flags, 8 independent exhibit follow-ups and recorded cue IDs");
}
