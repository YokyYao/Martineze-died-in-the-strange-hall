#pragma once
#include <cstdint>
namespace RainWalk {
// Indices are utterances in IslandLines.inl. Paired even/odd takes are the player and the witness.
// 12 to 19 are reserved for the offline fallback and 40 to 43 belong to the cable car.
struct Conversation {
    static constexpr bool question(int i){return i>=0&&i<52&&(i<12||(i>=20&&i<40)||i>=44)&&(i%2==0);}
    static constexpr bool answer(int i){return i>0&&question(i-1);}
    static constexpr uint64_t flag(int i){return question(i)?(uint64_t(1)<<i):0;}
    // A topic is an invitation. Reveal the actual line only when Tower speaks it.
    static constexpr const char* topic(int q){
        switch(q){
            case 0:  return "顺着她的目光看去";
            case 2:  return "聊聊她对这里的印象";
            case 4:  return "问起她的过去";
            case 6:  return "回想昨晚的情形";
            case 8:  return "和她核对彼此的行踪";
            case 10: return "问问她的判断";
            case 20: return "聊聊她的心事";
            case 22: return "聊聊她的爱好";
            case 24: return "问起她记忆里的人";
            case 26: return "听她把故事讲完";
            case 28: return "再问问当时的细节";
            case 30: return "问起她当时的所见";
            case 32: return "追问她当时的打算";
            case 34: return "谈起初来时的情形";
            case 36: return "问起同行的人";
            case 38: return "请她说说还有哪些疏漏";
            case 44: return "问问她在留意什么";
            case 46: return "提起她刚才的小动作";
            case 48: return "问问她为何不安";
            case 50: return "问问她在想什么";
            default: return "";
        }
    }
    static int next(int seat,int seen,uint64_t heard,int gesture=0){
        auto used=[&](int q){return (heard&flag(q))!=0;};
        if(seat==2){
            if(used(4)&&!used(24))return 24;
            if(used(24)&&!used(26))return 26;
            return 4;
        }
        if(seat==1){
            if((seen&8)&&used(10)&&used(38)&&!used(8))return 8;
            if((seen&16)&&!used(34))return 34;
            if((seen&16)&&used(34)&&!used(36))return 36;
            if(used(2)&&!used(22))return 22;
            return (seen&8)&&used(10)&&!used(8)?8:2;
        }
        if((seen&8)&&!used(10))return 10;
        if((seen&8)&&used(10)&&!used(38))return 38;
        if((seen&4)&&!used(30))return 30;
        if((seen&4)&&used(30)&&!used(32))return 32;
        if((seen&1)&&!used(6))return 6;
        if((seen&1)&&used(6)&&!used(28))return 28;
        if(used(0)&&!used(20))return 20;
        if(gesture>=0&&gesture<4&&!used(44+gesture*2))return 44+gesture*2;
        return 0;
    }
};
}
