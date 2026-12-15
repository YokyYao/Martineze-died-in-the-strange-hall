#pragma once
#include "Reasoning.h"

// One physical reconstruction at three different times. Evidence numbers are
// the notebook's 1-based hotkeys, not its (non-contiguous) page indices.
namespace RainWalk::Inquiry {
struct Triptych {
    static constexpr int Height=0, Doorway=1, Window=2, Finished=3;
    static constexpr int pair(int a,int b){return (1<<(a-1))|(1<<(b-1));}
    static constexpr int required(int stage){
        return stage==Height?pair(4,7):stage==Doorway?pair(1,6):stage==Window?pair(3,8):0;
    }
    static bool usable(int stage,int evidence){
        if(stage>=Finished||stage<0)return false;
        if(evidence==required(stage))return true;
        // A different exhibit can corroborate a reconstruction once the site
        // has actually been visited. The report also needs a chronology.
        if(stage==Doorway)return evidence==pair(1,8)||evidence==pair(1,3);
        if(stage==Window)return evidence==pair(3,6)||evidence==pair(3,4);
        return false;
    }
    static unsigned need(int stage,int evidence){
        if(stage==Height)return Vertical|Drop;
        if(stage==Doorway)return Frame|Grip;
        if(stage==Window)return Screen|Restored|Revealed|(evidence==pair(3,4)?Earlier:0u);
        return 0;
    }
    static bool connected(int stage,int evidence,const Exchange& a){
        unsigned ask=need(stage,evidence);
        return usable(stage,evidence)&&!a.contrary&&(a.known&ask)==ask;
    }

    static void height(Meaning& m,Lex::View s,unsigned known){
        using namespace Lex;
        const bool passage=has(s,corridor)||has(s,"走道|甬道|廊长|长轴|二十五米|25米|25 米|gallery|passageway|twenty-five metres|25 metres|25 meters");
        const bool turned=has(s,"竖起|竖了|竖直|竖立|立起|立了起|竖过来|垂直|竖着|直立|立着|90度|90°|270度|270°|四分之一圈|vertical|upright|on end|quarter turn|90 degree|270 degree");
        const bool converts=ordered(s,"长度|长边|长轴|廊长|这段距离|length|long side",
            "变成|就是|变为|作为|成了|变作|形成|变高|相当于|提供|成为|产生|变得|等于|变成了|gave|became|is now|into|provided|turned");
        const bool link=has(s,"造成|形成|产生|于是|给了|导致|足够|足以|提供|来自|来源|就是|成了|变成|变为|变作|换成|相当于|成为|转换|作为|造出|获得|构成|有了|出现|变高|才有|给出|等于|gave|formed|created|provided|became|into|explains|caused|enough|comes from");
        const bool distance=has(s,high)||has(s,"高低差|竖向距离|坠距|下坠|高差|落下的距离|falling distance");
        const bool vertical=passage&&(turned||(converts&&distance)||has(s,"变成高度|成了高度|变为高度|变成落差|成了落差"));
        const bool linked=(vertical||(known&Vertical))&&
            (link||converts||has(s,"后|时|从|就有|就会有|能有|能给|当作|原因|导致|gave|after|when|used as|creates"));
        if(passage||turned)m.subject|=Vertical;
        if(distance)m.subject|=Drop;
        // The legacy reader treats a fall and a length as likely synonyms.
        // Here the missing step is precisely what connects the two.
        m.certain&=~Drop;m.plausible&=~Drop;
        if(vertical)m.certain|=Vertical;
        if(distance&&linked)m.certain|=Drop;
        else if(distance&&vertical&&has(s,"跌|摔|坠|通高|足够长|fell|fall|high enough"))m.plausible|=Drop;
        if(has(s,"没竖|未竖|没立|没有立|没有转动|没转动|并未立|始终水平|一直水平|一直平放|平面转|水平转|绕竖轴|水平旋转|原地平转|没有旋转|没有竖|别竖|不会竖|未曾竖|not vertical|never upright|never stood|stayed horizontal|spun horizontally")||
           (turned&&has(s,"不是竖|不是立|不可能竖|不必竖|不需要竖|不是垂直|没有垂直|未垂直|没垂直")))
            m.reject|=Vertical|Drop;
        if(turned&&has(s,"180度|180°|半圈|180 degrees")&&!has(s,"中途|转到一半|途中|经过|先|再|一度|中间|90度|90°|during|halfway|90 degree"))
            m.reject|=Vertical|Drop;
        if(has(s,"没有落差|不足以|不可能形成|不是高度|没有高度|不能造成|并非来自|不是来自|不是落差|没有高差|无关|no drop|too short|could not cause|not enough"))m.reject|=Drop;
        if(m.retract&Drop)m.retract|=Vertical;
    }

    static void window(Meaning& m,Lex::View s,unsigned known){
        using namespace Lex;
        const bool panel=has(s,plate)||has(s,"板下|板后|板背|板底|板的一面|板的另一面");
        if(panel&&relation(s,"四人|四个|人被|人都|人在|被压|尸体|他们|死者|身体|遗体|people|bodies|victims|they",
                 "板下|板后|板背|板底|板子的下面|板子下面|板的下面|板的另一面|板的背面|板的下方|压在下面|夹在下面|脸朝下|under the panel|beneath the board|behind the panel")&&
                 !has(s,"不在|没在|没有被|不是|不可能|not under|not behind|no one"))m.certain|=Screen;
        const bool reverse=has(s,"复位|翻回|转回|翻了回|转了回|转正|翻正|回正|归位|还原|恢复原|回到原|回原|回复原|落回|滑回|移回|掉回|回落|回转|恢复正常|再次翻|再翻|又翻|翻了回来|roll back|turned back|righted|went back|returned|slid back|upright again|back in place|flipped back");
        constexpr View later="清晨|早上|第二天|白天|早晨|今早|今天|今晨|天亮|后来|离开后|次日|再来|第二次|天明|6:20|六点|morning|dawn|next day|second visit|later";
        const bool morning=has(s,later);
        const bool shiftBack=reverse||
            (morning&&has(s,"滑开|移开|落下去|滑下去|落下来|回到了地板|恢复水平|上下又颠倒|moved away|slid away"));
        constexpr View becameVisible="露出|显露|露了|显出|露面|显现|露在|露着|看到了|看见了|看到人|看见人|看到他|看见他|看到尸|看见尸|看到四|看见四|才看到|才看见|能看到|能看见|看得见|看得到|看清了|可见|朝上了|人又在上|重新出现|重现|不再挡住|不再遮住|不再遮挡|exposed|visible|revealed|came into view|could see|saw them|saw the bodies";
        // Keep the panel, its movement and both observations distinct. A bare
        // "it was morning" is not a mechanical explanation.
        if(shiftBack)m.subject|=Restored;
        if(has(s,becameVisible))m.subject|=Revealed;
        if(shiftBack&&(panel||has(s,building)||(known&Screen)))m.certain|=Restored;
        // A single statement may contain both "没看见" at night and
        // "看见了" at dawn. Attach visibility to the right observation.
        bool afterwards=known&Restored;
        for(View rest=s;!rest.empty();){
            const auto end=rest.find_first_of(",;.?");
            const View clause=rest.substr(0,end);
            if(has(clause,"夜里|昨晚|昨天|昨夜|夜间|当晚|晚上|last night|at night"))afterwards=false;
            if(has(clause,later)||has(clause,"转回|翻回|复位|回正|滑回|归位|转正|翻正|returned|slid back|flipped back|turned back"))afterwards=true;
            if(afterwards&&has(clause,becameVisible)&&!has(clause,"没有看|没看|看不|不可见|不露出|没露出|没有露|不显现|not visible|invisible|couldn't see|could not see"))
                m.certain|=Revealed;
            if(end==View::npos)break;
            rest.remove_prefix(end+1);
        }
        if(has(s,"没有复位|没复位|未复位|不会复位|并未复位|没有翻回|没翻回|没转回|没有转回|没滑回|没有滑回|没再动|没有回到|没有恢复|没有移开|没有移动|没有滑动|始终没动|一直没动|没动过|不会回来|没有变动|never returned|did not return|didn't return|never moved"))m.reject|=Restored;
        if(ordered(s,"早上|清晨|今晨|早晨|第二天|天亮|次日|早上还|复位后|翻回后|morning|dawn",
             "没看见|看不到|看不见|没有看见|没有看到|仍然遮|仍然挡|依旧挡|依旧遮|没露出|被挡|被遮|藏住了|not visible|still hidden|could not see|couldn't see",34))m.reject|=Revealed;
        if((m.reject&Earlier)||has(s,"后来搬进|后来才被搬|事后才被搬|清晨才被搬|早晨才抬|才被带来|才被抬来|后来才放|两扇不同|不是同一扇|换了扇窗|两次位置不同|later brought in|carried in afterwards|different windows"))
            m.reject|=Screen;
        if(m.retract&Screen)m.retract|=Restored|Revealed;
    }

    static Meaning interpret(std::string_view line,int stage,unsigned focus,unsigned known){
        Meaning m=Meaning::interpret(line,focus);
        if(m.evasive||line.empty()||line.size()>1200)return m;
        std::string s=Lex::clean(line);
        if(stage==Height)height(m,s,known);
        if(stage==Window)window(m,s,known);
        if(stage==Doorway){
            if(Lex::has(s,"只是没带卡|只因没卡|缺少门卡|没卡所以|门卡失效|卡失效了|没刷卡所以|只有门卡才能|card was invalid|forgot the keycard"))m.reject|=Grip;
        }
        m.certain&=~(m.reject|m.retract);
        m.plausible&=~(m.reject|m.retract);
        return m;
    }
};
} // RainWalk::Inquiry
