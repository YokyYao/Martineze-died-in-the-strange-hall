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
            case 0:  return "回想昨夜的异样";
            case 2:  return "聊聊她过去的爱好";
            case 4:  return "问你们是否见过";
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

    // Fixed slots keep the three original save bits. Let the witness finish
    // one thought without interposing a redundant question or another menu.
    struct Opening {const char *ask,*first,*second;};
    static constexpr Opening Openers[]={
        {"昨晚，你也觉得不对劲吗？","watch#0","watch#1"},
        {"你以前喜欢画什么？","past#0","past#2"},
        {"我们以前见过吗？","familiar#0","familiar#2"}
    };
    // A question like “还有呢？” means something different for each object.
    struct Inquiry {const char *first,*prompt,*ask,*answer;};
    static constexpr Inquiry Items[]={
        {"handles#0","核实她试过的是把手还是锁","你确定门锁着吗？","locked#0"},
        {"dial#0","问她为何留意第四只表盘","还有呢？","dial#1"},
        {"panel#0","核实昨晚能否看清板边","从窗外能看得清吗？","panel#1"},
        {"height#0","核对医生推定的时间","是几点？","estimate#0"},
        {"voyage#0","确认谁和她同船","船舱里还有谁？","passengers#0"},
        {"sealed_card#0","问她可曾见过缝袋口的人","谁缝的？","sealed_card#1"},
        {"corridor#0","核实丈量的起点和终点","从哪儿量到哪儿？","corridor#1"},
        {"night_window#0","比较两次在窗外的所见","两次都看到了什么？","night_window#1"}
    };
    static constexpr int Count=sizeof(Items)/sizeof(Items[0]);
    static constexpr bool canPresent(int seen,int number){
        return number>0&&number<=Count&&(seen&(1<<(number-1)))!=0;
    }
    static constexpr int next(int seat,int,uint64_t,int=0){
        return seat>=0&&seat<3?seat*2:-1;
    }
    static constexpr bool asked(uint64_t heard,int seat){
        return (heard&flag(next(seat,0,heard)))!=0;
    }
    static constexpr int unasked(uint64_t heard,int from=0){
        for(int i=0;i<3;++i)if(!asked(heard,(from+i)%3))return (from+i)%3;
        return 3;
    }
};
}
