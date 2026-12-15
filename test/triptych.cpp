#include "../Unreal/RainMuseum/Source/RainMuseum/StudyRig.h"
#include <cassert>
#include <cstdio>

using namespace RainWalk;
using namespace RainWalk::Inquiry;
using Check=Instrument::Check;

struct Table {
    Walk room;
    Instrument desk;
    Table(){desk.beginTriptych();}
    void tick(){for(int i=0;i<120;i++){room.update(1.f/60);desk.tick(room,1.f/60);}}
    void turn(int dir=1){desk.step(room,dir);tick();}
    void pick(int hotkey){desk.mark(room,hotkey-1);}
    void say(const char* line,Reading reader={}){
        desk.explain(room,line,reader);
        assert(!desk.solved&&!desk.offer);
    }
    void confirm(int expected){
        desk.submitCase(room);
        assert(desk.stage==expected&&desk.solved==(expected==3)&&desk.offer==desk.solved);
    }
};

int main(){
    Table t;
    auto& q=t.desk;auto& s=t.room;
    assert(q.needed(s)==Triptych::pair(4,7)&&!q.unlocked(s,6));
    s.seen=8;t.tick();assert(q.index==4&&q.needed(s)==64);
    s.seen|=64;t.tick();assert(q.index==11&&q.unlocked(s,11)&&!q.unlocked(s,10));
    q.scraps=(1u<<11)|(1u<<14);
    q.book(s);q.turnPage(s,1);assert(q.index==24);
    q.turnPage(s,1);assert(q.index==27&&!q.unlocked(s,25)&&!q.unlocked(s,28));
    q.turnPage(s,1);assert(q.index==0);
    q.book(s);s.seen=255;t.tick();assert(q.index==12&&q.unlocked(s,10));
    q.model(s);
    const Reading forged{255,0,true};
    t.pick(4);t.pick(5);t.turn(-1);
    t.say("长廊竖起后，长度变成了高度。");
    assert(q.feedback==Check::Evidence);t.confirm(0);
    t.pick(5);t.pick(7);
    t.say("走廊只是水平旋转，落差来自二楼。",forged);t.confirm(0);
    t.say("长廊竖起来了。");
    assert(q.argument.known==Vertical);t.confirm(0);
    t.say("于是二十五米的长度就成了落差。");
    assert(q.assess(s)==Check::Review);
    t.turn();t.confirm(0);
    t.pick(7);t.pick(5);assert(q.argument.issue==Issue::Pair);
    t.pick(5);t.pick(7);assert(q.argument.issue==Issue::Position);
    q.close(s);q.model(s);t.turn();
    assert(q.assess(s)==Check::Review);t.confirm(1);
    assert(q.accepted[0]==Triptych::pair(4,7)&&!q.picked&&!q.argument.turns);

    t.pick(1);t.pick(6);
    t.say("巨人馆上下颠倒。门被反锁了。",forged);
    assert(q.argument.known==Frame&&q.argument.contrary==Grip);t.confirm(1);
    t.say("压不动不代表反锁。把手要上提。");
    assert(q.assess(s)==Check::Inconsistent);
    t.turn();assert(q.assess(s)==Check::Review);
    t.say("把手坏了。");t.confirm(1);
    t.say("开门应该向上提把手。");t.confirm(2);
    assert(q.accepted[1]==Triptych::pair(1,6)&&q.dial(s)==2);

    t.pick(3);t.pick(8);
    t.say("当晚没人，尸体是后来搬进来的。",forged);t.confirm(2);
    t.say("夜里吸水板滑落，板子挡住了四个人。");
    assert(q.argument.known==Screen);t.confirm(2);
    t.say("清晨馆体转回原位，板子也跟着滑回去。");t.confirm(2);
    t.say("我们又看见了他们。");
    assert(q.assess(s)==Check::Inconsistent);
    t.turn();t.confirm(2);
    q.step(s,1);t.confirm(2);t.tick();
    assert(q.assess(s)==Check::Review&&!q.offer&&!q.unlocked(s,6));
    t.confirm(3);assert(q.accepted[2]==Triptych::pair(3,8));
    q.beginSummary(s);assert(q.index==6&&q.unlocked(s,8));

    Table alternate;
    alternate.room.seen=Triptych::pair(3,6);
    alternate.desk.stage=2;alternate.desk.model(alternate.room);
    alternate.pick(3);alternate.pick(6);
    alternate.say("夜里四个人被压在吸水板下，清晨板子滑回原位，四个人又露出来了。");
    alternate.confirm(2);
    assert(alternate.desk.needed(alternate.room)==128);
    alternate.desk.close(alternate.room);alternate.room.seen|=128;alternate.tick();
    alternate.desk.model(alternate.room);alternate.tick();alternate.confirm(3);

    assert(Triptych::usable(2,Triptych::pair(3,4)));
    assert(Triptych::need(2,Triptych::pair(3,4))&Earlier);
    assert((Triptych::interpret("The vertical corridor provided the height for the fall.",0,0,0).certain&(Vertical|Drop))==(Vertical|Drop));
    assert((Triptych::interpret("The hall was inverted. We should lift the handles.",1,0,0).certain&(Frame|Grip))==(Frame|Grip));
    assert((Triptych::interpret("The panel hid the bodies. It slid back and revealed them.",2,0,0).certain&(Screen|Restored|Revealed))==(Screen|Restored|Revealed));
    puts("PASS · three linked inferences, physical stops, corrections, statements by pair, replay gate and notebook");
}
