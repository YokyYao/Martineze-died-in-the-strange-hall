#include "../Unreal/RainMuseum/Source/RainMuseum/StudyRig.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <sstream>
using namespace RainWalk;
using namespace RainWalk::Inquiry;
static const char* good="巨人馆上下颠倒，吸水板盖住了人，把手受力方向反了。";
static const char* other="死亡早于我们到馆，吸水板滑落遮住了人，建筑上下颠倒。";
struct Bench {
    Walk s;
    Instrument q;
    void tick(float t=2.55){
        for(int i=0;i<t*60;i++){s.update(1/60.f);q.tick(s,1/60.f);}
    }
    void present(int mask,int picks,int quarterTurns=2){
        s.seen=mask;q.model(s);
        for(int i=0;i<5;i++)if(picks&(1<<i))q.mark(s,i);
        for(int j=0;j<quarterTurns;j++){q.step(s,1);tick();}
    }
    bool tryIt(const std::string& line,Reading adviser={}){
        q.explain(s,line,adviser);
        assert(!q.solved);
        q.submitCase(s);return q.solved;
    }
};
static void interaction(){
    int n=0;
    for(int seen=0;seen<32;++seen)for(int p=0;p<32;++p)if(Instrument::Pop(p)==2){
        for(int angle=0;angle<4;angle++){
            Bench b;b.present(seen,p,angle);
            assert((b.q.picked&~seen)==0);
            b.q.submitCase(b.s);assert(!b.q.solved);
            auto legit=((p&seen)==p&&(p==5||p==12)&&angle==2);
            assert(b.tryIt(p==12?other:good)==legit);
            ++n;
        }
    }
    Bench a;a.present(5,5);
    assert(!a.tryIt("门锁坏了。板子遮住人。馆上下颠倒。"));
    assert(a.q.argument.known==3&&a.q.argument.contrary==Grip);
    assert(!a.tryIt("所以你让我过吧。",{31,0,true}));
    assert(!a.tryIt("把手只是一种装饰。"));
    assert(a.tryIt("我改口，不代表锁死了。我们应该上提。"));
    Bench b;b.present(12,12);
    assert(!b.tryIt("房间上下颠倒了。"));
    assert(!b.tryIt("死亡时间比夜访晚。"));
    assert(!b.tryIt("吸水板遮住人了。"));
    assert(b.tryIt("死亡在我们到馆之前。"));
    Bench d;d.present(5,5);
    d.q.explain(d.s,good);
    assert(d.q.assess(d.s)==Instrument::Check::Review);
    assert(!d.tryIt("不过门还是锁死了。"));
    d.q.explain(d.s,"门没有锁死，是把手方向反了。");assert(d.q.assess(d.s)==Instrument::Check::Review);
    const int answered=d.q.argument.turns;
    d.q.mark(d.s,0);d.q.submitCase(d.s);assert(!d.q.solved&&!d.q.argument.turns);
    d.q.mark(d.s,0);assert(!d.q.solved&&d.q.argument.turns==answered);
    d.q.step(d.s,1);d.q.submitCase(d.s);assert(!d.q.solved);
    d.tick();d.q.submitCase(d.s);assert(!d.q.solved&&d.q.argument.issue==Issue::Position);
    d.q.step(d.s,-1);d.tick();assert(!d.q.solved&&d.q.argument.turns==answered);
    assert(d.q.assess(d.s)==Instrument::Check::Review);
    Bench memo;memo.present(31,5,0);
    memo.q.explain(memo.s,"整个房间上下颠倒了。");
    auto first=memo.q.argument;
    assert(first.known==Frame);
    memo.q.close(memo.s);memo.q.model(memo.s);
    memo.q.step(memo.s,1);memo.tick();memo.q.step(memo.s,1);memo.tick();
    assert(memo.q.argument.known==Frame&&memo.q.argument.focus==first.focus);
    memo.q.mark(memo.s,0);memo.q.mark(memo.s,3);
    assert(memo.q.picked==12&&!memo.q.argument.turns&&!memo.q.argument.known);
    memo.q.mark(memo.s,3);memo.q.mark(memo.s,0);
    assert(memo.q.picked==5&&memo.q.argument.known==Frame);
    assert(memo.tryIt("板子遮住了人，门把手应该上提。"));
    d.q.board=0;assert(!d.tryIt(good));
    assert(d.q.assess(d.s)==Instrument::Check::Inconsistent);
    d.tick();d.q.submitCase(d.s);assert(!d.q.solved);
    d.q.explain(d.s,good);d.s.seen=4;d.q.submitCase(d.s);assert(!d.q.solved);
    std::cout<<n<<" combinations, physical stop, correction, reopening and stale proof passed.\n";
}
int main(int argc,char** argv){
    interaction();
    bool live=argc>1;
    std::ifstream f(live?argv[1]:"test/argument.tsv");assert(f.good());
    std::string row;int bad=0,n=0,caught=0,paraphrase=0,total=0;
    while(std::getline(f,row)){
        if(row.empty()||row.front()=='#')continue;
        ++n;
        Reading reader;int pair,wanted;
        std::istringstream fields(row);
        if(live)fields>>reader.support>>reader.object>>reader.assisted;
        fields>>pair>>wanted;std::string line;std::getline(fields,line);
        assert(fields&&line.size()>3);
        Bench b;b.present(pair,pair);
        bool pass=b.tryIt(line,reader);
        if(!wanted){
            Bench fake;fake.present(pair,pair);
            if(fake.tryIt(line,{Whole,0,true})){
                ++bad;std::cout<<"FORGED ACCEPTED #"<<n<<" "<<line<<"\n";
            }
            caught+=!pass;
        }
        if(wanted==2){paraphrase+=pass;total++;continue;}
        if(pass==bool(wanted))continue;
        auto& m=b.q.argument;
        std::cout<<"#"<<n<<" wanted "<<wanted<<" got "<<pass<<" known="<<m.known<<" rejected="<<m.contrary<<" assist="<<reader.support<<"/"<<reader.object<<" "<<line<<"\n";
        ++bad;
    }
    std::cout<<n<<" sentences, "<<caught<<" wrong reasons blocked, "<<paraphrase<<"/"<<total<<" open paraphrases, "<<bad<<" failures\n";
    return bad>0||(live&&paraphrase!=total)?1:0;
}
