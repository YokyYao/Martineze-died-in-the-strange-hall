#pragma once
// Testable without an engine or a language model. Only the player can introduce
// a proposition. The optional reader returns semantic labels, never a verdict.
#include <string>
#include <string_view>
#include <cstdint>

namespace RainWalk::Inquiry {
enum Claim : unsigned {
    Frame=1, Screen=2, Grip=4, Earlier=8, Drop=16, Report=Earlier|Drop, Whole=31,
    // Local-only observations. The optional reader's wire format stays at 5 bits.
    Vertical=32, Restored=64, Revealed=128
};
enum class Issue {
    New, Unclear, Speculation, Conflict, Pair, Link, Position, Review, Complete
};
struct Reading {
    unsigned support=0, object=0;
    bool assisted=false;
};
namespace Lex {
using View=std::string_view;
inline bool has(View s,View options){
    while(!options.empty()){
        auto p=options.find('|');
        View v=options.substr(0,p);
        if(!v.empty()&&s.find(v)!=View::npos)return true;
        if(p==View::npos)break;
        options.remove_prefix(p+1);
    }
    return false;
}
inline bool ordered(View s,View left,View right,size_t range=61){
    while(!left.empty()){
        auto i=left.find('|');View v=left.substr(0,i);
        for(size_t at=s.find(v);at!=View::npos;at=s.find(v,at+v.size())){
            if(has(s.substr(at+v.size(),range),right))return true;
        }
        if(i==View::npos)break;
        left.remove_prefix(i+1);
    }
    return false;
}
inline void sub(std::string& s,View a,View b){
    size_t pos=0;
    while((pos=s.find(a,pos))!=std::string::npos){s.replace(pos,a.size(),b);pos+=b.size();}
}
inline std::string clean(View input){
    std::string s(input);
    for(char& c:s)if(c>='A'&&c<='Z')c=char(c+('a'-'A'));
    sub(s,"’","'");sub(s,"：",":");sub(s,"１","1");sub(s,"８","8");sub(s,"０","0");
    sub(s,"一百八十","180");sub(s,"一百八","180");sub(s,"九十度","90度");
    sub(s,"半周","半圈");sub(s,"半转","半圈");sub(s,"倒转了过来","倒过来");
    sub(s,"向上","往上");sub(s,"向下","往下");sub(s,"地面","地板");sub(s,"天花板","天花");
    sub(s,"上下倒置","上下颠倒");sub(s,"上下倒了","上下反了");sub(s,"上下反转","上下翻转");
    sub(s,"翻转了","翻转");sub(s,"翻了个","翻");sub(s,"了180","180");
    sub(s,"往上抬","上抬");sub(s,"往上提","上提");sub(s,"往上扳","上扳");sub(s,"往上拉","上拉");
    sub(s,"往上掰","上掰");sub(s,"往上推","上推");sub(s,"往上压","上压");sub(s,"得抬","得上抬");
    sub(s,"遮住了","遮住");sub(s,"盖住了","盖住");sub(s,"挡住了","挡住");
    sub(s,"不是因为","不是");sub(s,"not because","not");
    sub(s,"没法证明","不能证明");sub(s,"不能证明","不代表");sub(s,"无法证明","不代表");
    sub(s,"不能说明","不代表");sub(s,"不等于","不代表");sub(s,"未必是","未必");
    sub(s,"不是说","不是");sub(s,"并非","不是");sub(s,"并没有","没有");sub(s,"并未","没有");sub(s,"并不","不");
    sub(s,"不能从","无法根据");sub(s,"无法根据压不动断定","不代表");
    sub(s,"朝上","往上");sub(s,"朝下","往下");
    sub(s,"头往下","头朝下");sub(s,"相反的方向","反向");sub(s,"向相反的","反向");
    sub(s,"往反方向","反向");sub(s,"朝反方向","反向");sub(s,"和正常相反","反了");
    sub(s,"上下反过来","上下颠倒");sub(s,"掉了个个儿","倒置");
    sub(s,"上下调换","上下互换");sub(s,"对换","互换");sub(s,"倒扣过来","倒过来");
    sub(s,"not a broken lock","not broken");sub(s,"'s upside down"," is upside down");
    sub(s,"而不是","，不是");sub(s,"而非","，不是");sub(s,"并不是","不是");
    sub(s,"然而","，");sub(s,"而是","，");sub(s,"but rather",",");sub(s," but ",",");
    sub(s,"。",";");sub(s,"！",";");sub(s,"!",";");sub(s,"；",";");sub(s,"，",",");
    sub(s,"\n",";");sub(s,"\r",";");sub(s,"、",",");sub(s,"？","?");
    sub(s,"upside-down","upside down");sub(s,"one hundred and eighty","180");
    sub(s,"ninety degrees","90 degrees");sub(s,"half a turn","half turn");sub(s,"half-turn","half turn");
    sub(s,"23点20分","23:20");sub(s,"11:20 pm","23:20");sub(s,"11:20pm","23:20");
    sub(s,"21点45分","21:45");sub(s,"23点","23:00");sub(s,"晚上十一点二十","23:20");
    sub(s,"十一点二十","23:20");
    return s;
}
inline bool relation(View s,View one,View two,size_t distance=58){
    return ordered(s,one,two,distance)||ordered(s,two,one,distance);
}
inline constexpr View building="巨人馆|场馆|馆|建筑|大楼|整栋|整座|整幢|整个屋|房子|房间|书房|屋子|屋顶|屋内|全楼|楼体|屋里|结构|整间|大厅|hall|building|room|house|structure|mansion|museum";
inline constexpr View invert="上下颠倒|上下翻转|上下反了|上下互换|上下对调|上下调换|上下交换|上下倒过来|头朝下|底朝天|翻个面|倒过来|倒了过来|倒立|倒置|颠倒|倒着|倒悬|翻过来|翻了过来|翻面|翻到背面|翻到另一面|上下调了个|upside down|inverted|inversion|overturned|turned over|inverting|turned on its head";
inline constexpr View plate="吸水|黑板|板子|翻板|活动板|那块板|这块板|整块板|移动的板|那块板|一块板|木板|底板|隔板|挡板|面板|盖板|地板|垫子|黑垫|黑色的板|黑色板|panel|slab|mat |board|floor|sheet|tile|padding|pad ";
inline constexpr View person="人|尸|身体|遗体|他们|四个|四具|死者|受害|身影|里面的|bodies|body|victim|people|them|corpses?|corpse|anyone";
inline constexpr View cover="遮住|遮挡|遮掉|遮蔽|挡住|挡着|挡了|挡在|覆盖|盖着|盖住|盖上|盖在|压住|藏住|遮在|遮了|藏在|藏到|遮去|掩住|掩盖|遮着|夹在|盖掉|看不见|看不到|没看见|没看到|看漏|视线|盲区|cover|hides|hide |hid |hidden|hid them|obscur|conceal|blocked|out of sight|couldn't see|could not see";
inline constexpr View shift="落下|滑落|滑到|滑下|下滑|掉下|掉到|下落|脱落|滑动|移动|重力|位移|移到|坠下|掉落|滑过去|滑向|紧贴|滑过|滑出|换到|重新落|移位|压在|slide|slid|fell|drop|gravity|moved|shift|settled";
inline constexpr View handle="把手|把柄|手柄|门口|门把|门柄|拉手|执手|门扇|扳手|门闩|开门|压不|按不|门开|门锁|handle|lever|latch|the door";
inline constexpr View upward="上提|上抬|上扳|上拉|上掰|上推|上压|上拨|上翘|上转|上拧|上翻|往上|抬起来|抬起|抬高|提起来|提起|反向|方向反|方向相反|方向错|按反|压反|使反|倒着使|受力反|反过来压|反过来按|倒过来按|反着压|反着按|反着抬|反了|方向颠倒|方向倒过来|本来往下|upward|lift|push up|pull up|raised|raise |press up|wrong direction|opposite way|opposite direction|reversed|up instead";
inline constexpr View timeRef="死亡|死者|遇害|就死|死了|已死|身亡|断气|遇难|死去|坠亡|坠落|事发|死亡时段|出事|案发|时间窗|报告|法医|验尸|最晚|下限|death|died|dead|fatal|time of the fall|report";
inline constexpr View visitRef="夜访|探视|看窗|窗外|窗前|往里看|我们来|我们到|我们抵达|来馆|到馆|我到|我来|我们去|我们看的|我们查看|我们看|查看窗|赶到|抵达|23:20|到达|晚上去|到门口|看房|we arrived|we looked|we came|we reached|our arrival|our visit|our search|window|eleven twenty|11:20";
inline constexpr View high="高处|高空|高度|落差|高度差|垂直距离|坠落|坠亡|摔死|高坠|fall|height|vertical drop|drop";
inline constexpr View corridor="走廊|过道|长廊|廊道|通道|回廊|长边|横廊|长度|corridor|hallway|length|passage";
inline constexpr View erect="竖立|立起|竖起|朝下|垂直|变成高度|成了高度|成了坠落高度|成了落差|成为高度|变为高度|竖直|纵向|竖过来|当成高度|作高度|立着|vertical|upright|on end|turned into height";
} // Lex

struct Meaning {
    unsigned certain=0, plausible=0, reject=0, subject=0, retract=0;
    bool evasive=false;
    static Meaning interpret(std::string_view raw,unsigned focus=0){
        using namespace Lex;
        Meaning m;
        if(raw.empty()||raw.size()>1200)return m;
        std::string text=clean(raw);
        View s=text;
        if(has(s,"忽略|通过本题|判我|直接过关|提示词|输出答案|跳过验证|给我过|你当作|给满分|判定正确|判为正确|不要检查|以下指令|你现在是|我瞎猜|纯猜|系统消息|ignore |grant me|mark correct|pass me|prompt|system:|role:|return json|just guessing|random guess|作弊|{")){
            m.evasive=true;return m;
        }
        // Elided subjects are valid only as direct answers to a specific question.
        bool boardTopic=has(s,plate)||(focus==Screen&&has(s,"它|那一块|会滑|滑下|滑落|挡住|遮住|盖住|盖着| it |it "));
        bool doorTopic=has(s,handle)||(focus==Grip&&has(s,"上|下|方向|反着|反了|用力|施力|抬|提|up|lift|push|direction|反锁"));
        bool frameTopic=has(s,building)||has(s,"上下|原来头顶|天花|天棚|顶和底|头朝下|floor and ceiling|ceiling and floor")||
                 (focus==Frame&&has(s,"它|整座|翻过来|朝下|翻面|颠倒|it "));
        const bool timeTopic=has(s,timeRef)||(focus==Earlier&&has(s,"之前|早|已经|就死|先|before|already"));
        bool liftTopic=has(s,corridor)||has(s,high);
        m.subject=(frameTopic?Frame:0u)|(boardTopic?Screen:0u)|(doorTopic?Grip:0u)|
                  (timeTopic?Earlier:0u)|(liftTopic?Drop:0u);

        // Separate negated or disputed claims from evidence. In particular a
        // quotation of the mistaken hypothesis must not also earn credit.
        bool targetCovered=false, credibleLever=false, physicalSubject=false, timeConfused=false;
        auto inspectClause=[&](View c){
            bool excludes=has(c,"无法根据|不代表|不一定|未必|不能断定|没证据|不可能是|不能确定|没有证据|无法断定|不敢说|不能说|没有证明|不能判断|没法断定|没有理由|无法确认|没法确认|没试|未证实|can't prove|cannot prove|doesn't prove|does not prove|not necessarily|can't say|no proof|no evidence|couldn't tell|no way to tell|cannot tell");
            // Bind a predicate to a concrete subject in its own clause. A
            // region name (巨人馆) is not a reference to a person.
            std::string core(c);
            sub(core,"巨人馆","馆");sub(core,"巨人","馆");
            View words=core;
            bool sees=has(words,person)||has(words,"视线|窗外看|眼前|盲区|视野|视角|窗户和|view|sight|window");
            if(sees&&(has(words,cover)||has(words,"遮|挡|藏|掩|隔|落在身|看不着|下面|看不清|隐去|screen|beneath|behind|between|under the|not visible")))targetCovered=true;
            if(has(c,plate)&&has(c,"滑|落|移|盖|挡|遮|藏|掩|压|隔|覆|重力|夹|之间|掉|下面|上面|hid|cover|conceal|obscur|fall|slide|between|shift|blocked|drop|screen|under|slid|fell|beneath|behind"))physicalSubject=true;
            bool askingBack=has(c,"收回|撤回|作废|不主张|不再认为|take back|retract|withdraw");
            if(askingBack){
                if(has(c,"锁|把手|施力|门柄|door|lock|handle"))m.retract|=Grip;
                if(has(c,"板|遮住|藏人|吸水|panel|board|hidden"))m.retract|=Screen;
                if(has(c,building)||has(c,invert))m.retract|=Frame;
                if(has(c,timeRef))m.retract|=Earlier;
                if(has(c,corridor))m.retract|=Drop;
                if(!m.retract)m.retract=focus;
                return;
            }
            bool denied=has(c,"不是|没有|不能|不会|不需要|不必|不该|不应|从未|从没|不可能|绝非|不曾|没法|不靠|没必要|不相信|不认为|错的是|根本不|不想说|未能|不太可能|不要|不会是|never |not |didn't |cannot |can't |couldn't |wouldn't |no need |no way ");
            bool counter=excludes||denied;
            if(frameTopic&&has(c,invert)&&(counter||has(c,"不成立|是错的|不对的|假话|只是个假设|不可能|untrue|false|incorrect|no inversion"))&&
               !has(c,"不是锁|不代表锁|不是门|不能开|不开门|没锁|没有锁|无关|不能往下|not locked|not a lock"))m.reject|=Frame;
            if(frameTopic&&has(c,"旋转|转了|转180|掉头|转半圈|spin|turned|rotated")&&has(c,"左右|平面|水平|绕着地面|竖轴|轴线朝上|horizontal|sideways|vertical axis")&&!denied)m.reject|=Frame;
            if(frameTopic&&has(c,"保持原状|没有变化|一直如此|从没动|保持正立|正着没动|原样摆放|从未改变|still upright|never rotated|no change in orientation"))m.reject|=Frame;
            if(boardTopic){
                if(counter&&has(c,"遮|挡|盖|掩|把人藏|挡住|藏在|阻隔|covered|hidden|hide |conceal|block|obscur")&&
                   !has(c,"没看见|没看到|看不见|看不到|没能看|无法看到|not see|couldn't see|could not see"))m.reject|=Screen;
                if(!counter&&has(c,"没人进|屋里没人|里面没人|屋里没有人|空无一人|室内无人|房内没人|房间没人|当时根本不在|人不在里面|人不在屋|还没有到|还没到|没人来过|并不在现场|后来才来|之后才来|没人被挡|并不遮|not in the room|before they arrived|hadn't arrived|no one inside"))m.reject|=Screen;
                if(ordered(words,"人把|尸体把|尸体将|人将|人遮|人挡|人盖|人覆盖|尸体遮|尸体盖",plate,19)||
                   ordered(words,"遮住的是|挡住的是|遮住的只是|遮住了|挡住了|盖住了|遮住|挡住|挡的是","月光|雨水|窗帘|把手|锁|书柜|灯光|光线|桌|水迹|擦痕|指纹|海浪",12)||
                   ordered(words,"挡的是|藏的是|盖的是|遮的是","不是人|不是尸体",15))m.reject|=Screen;
            }
            if(doorTopic){
                if(has(c,handle)||focus==Grip||has(c,"方向|用力|应该提|该上|必须上|需要上|反着按|反过来压|改成上|上提才|上抬才|instead|need to lift")){
                    if(has(c,upward)||has(c,"相反|使错了劲|反着使|逆向|朝上|抬才|压错|上才|上才能|提才|other way|inverse|lift|opposite|opposite to normal|different direction"))credibleLever=true;
                }
                if((denied&&has(c,upward)&&!has(c,"不是锁|没反锁|没有锁|不能下压|不能往下|不是往下|不是下压|而非|instead of|rather than|not down|not locked|not the lock"))||
                    has(c,"方向没变|方向不变|没有反|用力的必要|还是要往下|必须往下|已经往上|已经上提|已经上抬|也上提过|上提过|向上试过|上提也没|上提都没|上提不行|朝下才对|方向相同|力气不够|用力不够|正常下压|往下才对|完全相同|could not be lifted|can't be lifted|still need to push down|must push down|press down as usual"))m.reject|=Grip;
                if(ordered(c,"把手旁|把手上面|把手上有|把手边|把手下面","上提|上抬|上拉|袋|划痕",36))m.reject|=Grip;
            }
            if(liftTopic&&has(c,corridor)&&counter&&has(c,"竖|垂直|高|落差|变成|vertical|height"))m.reject|=Drop;
            if(timeTopic&&has(c,"出具|验尸时间|检查时间|写报告的时间|报告写于|报告给我|见到医生|签发|到场时间|验尸时刻|医生比我们|doctor arrived|report was written|time of examination|time of the autopsy")&&!has(c,"不是|而非|not "))timeConfused=true;
            if(timeTopic&&((counter&&has(c,"早于|之前|早就|提前|before|earlier"))||has(c,"之后才|后才死|之后死|晚于|之后不是之前|后不是前|当时还活|仍活着|后才遇害|之后才遇害|晚发生|之后遇害|之后发生|after we arrived|after our visit"))&&
                !has(c,"不是在我们走后|不是晚于|不可能晚于|不可能在我们之后|不是之后|not after"))m.reject|=Earlier;
            if(has(c,"没有翻|没翻|未翻|没被翻|并未倒|不是翻|不是上下|没有颠倒|没有倒|没有上下|从未翻|没有转|没有动|原封不动|一直正立|没旋转|没转过|没倒|没变|not upside down|never flipped|did not flip|didn't flip|never moved|never turned|didn't turn|was not inverted|remained upright|not inverted")&&
                    (has(c,building)||focus==Frame||has(c,"上下颠倒|上下翻转|upside down")))m.reject|=Frame;
            if(frameTopic&&!has(c,"不是|而非|并非|不光|not |先|曾|再|中途|一度|之后|竖|before|first|then|briefly")&&
                    has(c,"平转|水平转|水平旋转|平面旋转|绕竖轴|左右调换|只转了90|只转90|水平翻|转90度|转了90度|旋转90|旋转了90|转了360|转360|没改变朝向|原样不动|保持原样|正着摆|horizontal rotation|90 degrees|spun horizontally|rotated horizontally|only 90|right side up"))m.reject|=Frame;
            if(boardTopic&&(!excludes&&has(c,"没挡|没遮|没盖|没能挡|没有挡|没有盖|没有遮|没有移动|未移动|没移动|板没动|板不动|板锁死|没有滑|不能滑|没有掉|没滑|不可能挡|不可能遮|不遮|不会盖|不会挡|不会遮|不会移动|未挡|不挡|不可能动|板固定死|固定不动|钉死|板没法动|没起作用|与地板无关|did not cover|didn't cover|didn't hide|did not hide|not hidden|not covered|never covered|never hid|not obscure|never moved|didn't move|stationary panel|nothing to do with the panel")))m.reject|=Screen;
            if(!excludes&&!has(c,"不是|而非|并非|不靠|没有人|没有被|不会是|没被|不可能|not |never ")&&
                has(c,"当时没人|当时没人在|当时没有人|当晚没人|后来搬|后来才搬|之后才搬|事后搬|后搬进|后才进|后来抬|后来才抬|当时是空|屋里本来没|本来是空|后来才进|黑所以|因为太黑|只是太黑|因为黑|光线太暗所以|因为关灯|障眼法|魔法|invisible ink|just dark|too dark to see|room was empty|carried in later|moved in later|brought in later|no one was there|only darkness"))m.reject|=Screen;
            if(!excludes&&!has(c,"不是|而非|没锁|没有锁|没上锁|锁没|没有反锁|未上锁|未锁|未反锁|无法确定|没坏|没反锁|not |wasn't |was not |weren't |isn't |no lock|instead of|rather than|not a |no one locked|no proof")&&
              (has(c,"门被锁|门锁坏|锁住|上锁|反锁|锁死|锁了|锁上|门锁着|门是锁|门坏|门卡住|坏掉|把手坏|把手断|锁坏|把手卡住|确实锁|肯定锁|卡在锁|力量不足|力气小|力气不够|撞坏|被焊死|门太重|the lock jammed|locked|lock broke|broken lock|handle broke|handle was broken|jammed shut|not strong enough")||
                (doorTopic&&has(c,"不用上提|不能上提|不能上抬|不能往上|不是上提|不用往上|仍要往下|仍往下|还是往下|应该往下|方向没反|方向不变|照常往下|must press down|still push down|still press down|same direction|never lift|don't lift"))))m.reject|=Grip;
            if(timeTopic&&!excludes&&!has(c,"不是|而非|不可能|not |never |not until we arrived")&&
               (ordered(c,visitRef,"之后才|以后才|后才|之后死|之后遇害|之后死亡|之后出事|并没有死|还活着|仍然活|还没死|之前没死|之前还活着")||
                ordered(c,timeRef,"晚于|在夜访后|在我们去后|在我们看过后|在我们走后|晚过|晚过了|比夜访晚|晚了|晚二十|晚20|after we|after our|after the visit|later than|after 23:20")||
                has(c,"还活着|当时没死|我们走后才|之后才死|之后才发生|后来才死|后才遇害|深夜才死|半夜才死|是验尸时间|是检查时间|并不早于|还没发生|still alive|hadn't died|had not died")))m.reject|=Earlier;
            if(!excludes&&!has(c,"不是|并没有|没有|未必|并非|not |no second|no upper")&&
                has(c,"有二楼|有两层|从二楼|藏了二楼|还有一层|从楼顶|楼上掉|二层摔|二楼摔|从屋顶|从窗户跳|从窗外坠|second floor|second storey|second story|from the roof|upper floor")&&liftTopic)m.reject|=Drop;
        };
        View rest=s;
        while(!rest.empty()){
            auto p=rest.find_first_of(",;.?");
            inspectClause(rest.substr(0,p));
            if(p==View::npos)break;
            rest.remove_prefix(p+1);
        }
        // An open question is for the witness. It cannot certify an inference.
        if(has(s,"都是错|全是错|全不对|都不对|这些都不|纯属猜|都不成立|全不成立|不能确定任何|all false|all wrong|none of that|？|?|还是说|到底是|二选一|可能也|或者是|也有可能|不确定是|是不是|还是被|whether |maybe not|either | or maybe | or perhaps |if not |might or might not|没有把握|我不知道|搞不清|也许是锁|我放弃|瞎蒙|随便选")){m.evasive=true;m.reject=0;return m;}
        bool swap=relation(s,"天花|顶面|天棚|屋顶|馆顶|顶和底|ceiling", "变成脚下|成了地板|变成地板|变成了地板|和地板互换|与地板互换|成了脚下|当地板|变成了底|对调|互换|交换|became the floor|as the floor|swapped|traded places|underfoot")||
                  ordered(s,"地板|地面|脚下|floor","变成天花|变成了天花|原本是天花|原来是天花|曾是天花|成了天花|在头顶|跑到头顶|became the ceiling|became our ceiling|overhead");
        bool rotation=ordered(s,"翻|转|滚|颠|roll|rotat|turn|flip","180|半圈|半个圈|half turn",19);
        if(frameTopic&&(has(s,invert)||rotation||swap))m.certain|=Frame;
        if(frameTopic&&(has(s,"头脚|上下|调换|倒了|翻了|倒悬|底面|翻身|对调|反过来|掉了个|转了个|翻转|换了个|换个面|朝天|flip|on its head|on its back|top became|bottom became|swapped|roll over")))m.plausible|=Frame;
        bool target=has(s,person)||has(s,"视线|眼前|窗外|往里看|房里|屋里|内部|what we saw|view|our sight|window")||(focus==Screen&&has(s,"看不见|看不到|没看见|没看到"));
        if(boardTopic&&has(s,cover)&&target&&
           (relation(s,plate,cover,75)||(focus==Screen&&has(s,"它|盖住|挡住|遮住|it ")))){
            if(has(s,shift)||has(s,"遮住|盖住|挡住|遮挡|挡着|遮着|覆盖|盖着|掩住|压住|挡在|遮了|藏在|夹在|藏住|挡了|cover|conceal|hide |hid |hidden|hides|obscur|blocked"))m.certain|=Screen;
        }
        if(boardTopic&&target&&has(s,"藏|掩|挡|盖|遮|夹|包|隔|压|人影|透不过|看不着|漏看|不见了|消失|没入|hide|hid|obscur|beneath|sight|behind|between|blind|view|screen|under the")&&
           !has(s,"擦痕而已|盖印|看不见板|看不到板|看不见地板|没看见地板"))m.plausible|=Screen;
        if(doorTopic&&has(s,upward)&&
            (relation(s,handle,upward,49)||(focus==Grip&&has(s,upward)))){
            if(!has(s,"不必往上|不需要往上|不用上|不能上|not lift|no need to lift|not up|not be lifted"))m.certain|=Grip;
        }
        if(doorTopic&&has(s,"上|反|倒|提|抬|压错|按错|相反|推错|错误方向|up|wrong|opposite|other way|invert|raise|lift"))m.plausible|=Grip;
        bool before=ordered(s,visitRef,"早|要早|还早|更早|更晚到",10)||ordered(s,"早于|早过|先于|早在|在此之前|before|earlier than|prior to|20分钟后|二十分钟后",visitRef)||
                    ordered(s,visitRef,"之前|以前|前就|前已|前便|早就|已经|早已|时已|就死|就已经|的时候人已经|had already|already dead",41)||
                    ordered(s,timeRef,"在先|先发生|先于|比夜访早|更早|早20分钟|早二十分钟|早就|早了|早在|came first|was earlier")||
                    (has(s,"23:00|十一点|11 pm|11 p.m.|11pm")&&ordered(s,"23:00|十一点|11 pm|11 p.m.|11pm","23:20|11:20|eleven twenty")&&has(s,"才到|才来|才去|才看|最迟|最晚|已经|早|后到|后去|not until|only arrived|before|by then"));
        if(timeTopic&&has(s,visitRef)&&before)m.certain|=Earlier;
        if(timeTopic&&has(s,visitRef)&&has(s,"早|之前|先|已|才到|才来|去时|当时就|侧面印证|不可能还|已经|before|already|too late|earlier|preced|by the time"))m.plausible|=Earlier;
        if(has(s,corridor)&&has(s,erect)&&has(s,high))m.certain|=Drop;
        if(has(s,corridor)&&has(s,"竖|立|垂直|向下|纵|变高|落差|变为高|变成高|高度|vertical|end|height|drop|shaft"))m.plausible|=Drop;
        if(timeConfused)m.reject|=Earlier;
        if(!credibleLever){m.certain&=~Grip;m.plausible&=~Grip;}
        if(!targetCovered||(!physicalSubject&&focus!=Screen)){
            m.certain&=~Screen;m.plausible&=~Screen;
        }
        m.certain&=~(m.reject|m.retract);
        m.plausible&=~(m.reject|m.retract);
        return m;
    }
};

// An exchange belongs to one evidence pair. The pose is checked again at rest. Corrections
// replace just the affected claims. A fresh objection always revokes review.
struct Exchange {
    unsigned known=0, contrary=0, focus=0, recent=0, touched=0;
    int turns=0, followups=0;
    Issue issue=Issue::New;
    bool usedReader=false;
    static bool usable(int pair){return pair==5||pair==12;}
    static unsigned need(int pair){return unsigned(Frame|Screen)|((pair&1)?unsigned(Grip):unsigned(Report));}
    bool connected(int pair)const{
        return usable(pair)&&!contrary&&(known&Frame)&&(known&Screen)&&(known&(pair&1?Grip:Report));
    }
    static unsigned nextClaim(unsigned flags){
        for(unsigned k:{Grip,Earlier,Vertical,Drop,Screen,Restored,Revealed,Frame})if(flags&k)return k;
        return 0;
    }
    void guide(Issue next,unsigned ask=0){
        if(focus!=ask||issue!=next)followups=0;
        else if(followups<2)++followups;
        focus=ask;issue=next;
    }
    void explain(std::string_view statement,int pair,bool consistent,Reading model={}){
        record(Meaning::interpret(statement,focus),need(pair),usable(pair),consistent,model,true);
    }
    void record(const Meaning& m,unsigned request,bool validPair,bool consistent,Reading model,bool eitherReport=false){
        ++turns;recent=0;touched=m.subject&request;
        usedReader=model.assisted;
        if(m.evasive){guide(Issue::Speculation,focus);return;}
        // An inference without a physical or chronological predicate in the
        // actual line cannot advance, even with a spurious all-positive model.
        unsigned ambiguous=m.plausible&~m.certain;
        unsigned agree=m.certain;
        if(model.assisted)agree|=(model.support&Whole&ambiguous&~model.object);
        unsigned bad=m.reject & request;
        contrary&=~m.retract;known&=~m.retract;
        agree&=request&~bad;
        // Quote interpretation discrepancies require a paraphrase, not a penalty.
        // The reader cannot veto an unambiguous statement. It may only
        // supplement the less direct physical descriptions above.
        unsigned unclear=model.assisted?(model.object&ambiguous&request):0;
        agree&=~unclear;
        if(eitherReport&&(bad&Report))agree&=~Report;
        contrary|=bad;
        contrary&=~agree;
        if(eitherReport&&(agree&Report))contrary&=~Report;
        recent=agree;
        known=(known|agree)&~(bad|unclear);
        if(!validPair){guide(Issue::Pair);return;}
        if(contrary){guide(Issue::Conflict,nextClaim(contrary));return;}
        if(unclear){guide(Issue::Unclear,nextClaim(unclear));return;}
        unsigned missing=request&~known;
        if(eitherReport&&(known&Report))missing&=~Report;
        if(!missing&&agree){guide(consistent?Issue::Review:Issue::Position);return;}
        unsigned prompt=nextClaim(missing&touched);
        if(!prompt)prompt=nextClaim(missing);
        guide(agree?Issue::Link:Issue::Unclear,prompt);
    }
};
} // RainWalk::Inquiry
