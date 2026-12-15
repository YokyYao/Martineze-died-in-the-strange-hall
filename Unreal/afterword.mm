// The paper and a sparse, timed pigment layer share the book's original UV layout.
// Build with clang++ -std=c++20 -fobjc-arc -framework Cocoa -framework CoreText -lz
#define HANDDRAWN_MARKS_ONLY
#include "leaves.mm"
#include <zlib.h>
#include "RainMuseum/Source/RainMuseum/TraceList.h"
static constexpr int W=2160,H=1440;
static constexpr float scale=W/3072.f;
using buffer=vector<uint8_t>;
static NSString *writing=@"Caveat-Regular",*titleHand=@"OoohBaby-Regular";
static NSString *directory=@"Unreal/RainMuseum/Content/Archive/Recall";
static void save(NSString *name,const buffer& data){
    uLongf n=compressBound(data.size());
    buffer packed(n);
    if(compress2(packed.data(),&n,data.data(),data.size(),7)!=Z_OK)exit(7);
    NSString* path=[directory stringByAppendingPathComponent:name];
    NSData* payload=[NSData dataWithBytes:packed.data() length:n];
    if([payload isEqualToData:[NSData dataWithContentsOfFile:path]])return;
    if(![payload writeToFile:path atomically:YES])exit(3);
    printf("%s  %.1f KiB\n",name.UTF8String,double(n)/1024);
}
static void note(NSString* words,float x,float y,float size=63,float tilt=-.027,unsigned colour=blue){
    label(words,x,y,size,writing,colour,1,tilt);
}
static void pointer(float x,float y,float u,float v){
    pen(red,6,.81);segment(x,y,u,v);float d=atan2(v-y,u-x);
    for(float t:{-.48f,.48f})segment(u,v,u-33*cos(d+t),v-33*sin(d+t));
}
static void marks(float x,float y,int sign,bool tucked=false){
    // Four separate marks on the same face. Never on the other side of the panel.
    for(int i=0;i<4;i++){
        float px=x+i*147,py=y+sign*(tucked?23:50);
        pen(red,tucked?2.4:4,.89);
        ellipse(px,py,10,10);
        for(int j=-3;j<=3;j++)segment(px+j*3,py+sign*13,px+j*4,py+sign*(tucked?18:39));
    }
}
static void panel(float x,float y,float width){
    stroke(x,y-14,width,28);
    for(float v=2;v<width-14;v+=6.f){
        pen(blue,range(3.,5.),range(.61,.92));segment(x+v,y+13,x+v+13,y-13);
    }
}
static void eye(float x,float y){
    for(int j=-1;j<=1;j+=2){
        pen(blue,4,.83);
        CGContextBeginPath(c);CGContextMoveToPoint(c,x-66,y);
        CGContextAddCurveToPoint(c,x-12,y+j*53,x+20,y+j*39,x+66,y);
        CGContextStrokePath(c);
    }
    rough(x+10,y,26);
    pen(blue,12,.9);ellipse(x+13,y,9);
    for(float l=82;l<=622;l+=26){
        pen(red,3.4,.77);segment(x+l,y,x+l+12,y);
    }
}
static void sketch(int page){
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,751,1013);
    CGContextRotateCTM(c,-.033);
    if(page==6){
        stroke(-325,-395,650,790);stroke(-307,-375,614,750);
        trace(0,-376,0,376);
        for(int s:{-1,1}){
            float x=s<0?-277:29;
            for(int l:{-1,1}){
                float y=l<0?-338:78;
                stroke(x,y,248,260);stroke(x+18,y+18,212,224);
                for(int j=0;j<5;j++)trace(x+30+45*j,y+25,x+30+45*j,y+237,1);
            }
            rough(s*74,0,30);rough(s*74,0,13);
            pen(blue,13,.82);segment(s*74,0,s*221,0);
        }
        for(int i=0;i<60;i++){pen(red,2.7,.57);segment(i*17-490,2,i*17-481,2);}
        pen(red,3,.71);ellipse(145,-1,113,54);ellipse(144,-3,118,59);
        pointer(172,-6,164,-165);
        pointer(-167,20,-159,170);
        pen(red,7,.75);segment(-213,85,-120,184);segment(-213,184,-116,87);
        note(@"lift",397,-109,82,-.087,red);pointer(361,-108,229,-69);
        note(@"2 m",-425,-175);note(@"2 m",-425,217);
        note(@"11.20 pm",41,485,76);
    }else if(page==7){
        for(int i=0;i<2;i++){
            float cy=i==0?-267:245;
            stroke(-368,cy-165,801,331);
            for(float row:{-1.f,1.f}){
                for(int j=0;j<79;j++){
                    pen(blue,2,.56);float x=-363+10*j;segment(x,cy+166*row,x+14,cy+185*row);
                }
            }
            if(i==0){
                panel(-357,cy-140,780);marks(-184,cy-140,1);
                for(int j=0;j<3;j++)pointer(-116+j*152,cy+6,-112+j*152,cy+125);
                note(@"loose",-477,cy-39,71,-.086,red);
            }else{
                panel(-357,cy+112,780);marks(-184,cy+112,1,true);
                eye(-499,cy+12);
                note(@"blind side",81,cy+282,72,-.047,red);
                pointer(271,cy+251,253,cy+151);
            }
        }
    }else if(page==8){
        for(int i=0;i<2;i++){
            float y=-457+528*i;
            stroke(-381,y,770,364);stroke(-396,y-16,800,396);
            trace(-380,y+60,389,y+60);
            for(int x:{-184,0,184})trace(x,y,x,y+352,2);
            if(i==0){
                panel(-369,y+323,746);marks(-201,y+323,1,true);
                note(@"11.20 pm",-38,y-48,65,-.02);
            }else{
                panel(-369,y+327,746);marks(-201,y+327,-1);
                note(@"6.20 am",10,y-43,72,-.032,red);
                for(int j=0;j<18;j++){
                    pen(red,1.65,.5);segment(-294+25*j,y+110,-246+25*j,y+179);
                }
            }
            for(int j=0;j<3;j++){pen(blue,3,.7);segment(-436,y+371+j*7,448,y+369+j*6);}
        }
        pointer(476,-121,476,57);
    }else{
        trace(0,-385,0,129);trace(-6,-385,-6,129);
        trace(-247,-19,-42,-315);trace(-42,-315,-42,-19);trace(-42,-19,-247,-19);
        trace(35,-293,297,43);trace(297,43,35,37);trace(35,37,35,-293);
        trace(-411,95,374,139);trace(-411,95,-305,212);
        trace(-305,212,241,239);trace(241,239,374,139);
        for(int j=0;j<6;j++){pen(blue,3,.61);ellipse(-188+66*j,164+j*3,14);}
        for(int j=0;j<13;j++){
            float x=-427+(j%5)*203,y=231+49*(j/5);
            pen(blue,3,.56);CGContextBeginPath(c);CGContextMoveToPoint(c,x-71,y);
            CGContextAddCurveToPoint(c,x+40,y+51,x+67,y-39,x+143,y);CGContextStrokePath(c);
        }
        note(@"Nora",-79,491,101,-.127,red);
        for(int i=0;i<13;i++){
            pen(blue,2.8,.64);segment(-29+i*9,-386,106,-370+i*3);
        }
    }
    CGContextRestoreGState(c);
}
static void stock(buffer& sheet){
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float u=float(x)/W,v=float(y)/H;
        float z=211+range(-6,6)+3*cos(.006*x+.001*y)*sin(.011*y)+2.2*cos(1.9*x+.0027*y);
        z-=26*exp(-pow((u-.5)*70,2))+14*exp(-min(u,1-u)*96)+15*exp(-min(v,1-v)*42);
        z+=3.3*sin(.01711*x-.03*y)+1.4*cos(.216*y+sin(x*.002));
        int j=4*(x+y*W);sheet[j]=z-42;sheet[j+1]=z;sheet[j+2]=clamp(z+26.f,0.f,255.f);sheet[j+3]=255;
    }
    for(int j=0;j<18700;j++){
        float x=range(0,3072),y=range(0,2048);
        pen(rng()%2?0x764327:0xffffe6,range(.4,1.8),range(.038,.168));segment(x,y,x+range(-12,12),y+range(-14,14));
    }
    for(float x:{0.f,1536.f}){
        pen(blue,2,.61);segment(155+x,278,1378+x,278);segment(155+x,1772,1378+x,1772);
        pen(blue,1,.56);segment(155+x,286,1378+x,286);
        label(x?@"NOTES   /   TOWER":@"EAST ISLAND",166+x,226,37,@"Baskerville-SemiBold",blue,0,0,6.2);
    }
    for(int n=0;n<8;n++){
        pen(blue,1.5,.118);segment(1706,681+n*139,2918,679+n*139);
    }
}

// Still observations for the investigation, drawn directly onto the same
// paper stock as the timed reconstruction. All lengths are in book UV units.
namespace field {
static constexpr unsigned ochre=0x9d6015;
static void outline(initializer_list<CGPoint> pts,int passes=3){
    auto a=*pts.begin();
    for(auto b:pts){if(a.x!=b.x||a.y!=b.y)trace(a.x,a.y,b.x,b.y,passes);a=b;}
}
static void sweep(float x,float y,float ax,float ay,float bx,float by,float u,float v,unsigned tint=blue,float width=3.4){
    for(int i=0;i<2;i++){
        pen(tint,width*range(.63,1.1),range(.59,.82));
        CGContextBeginPath(c);CGContextMoveToPoint(c,x+range(-2,2),y+range(-2,2));
        CGContextAddCurveToPoint(c,ax+range(-5,5),ay+range(-5,5),bx+range(-5,5),by+range(-5,5),u+range(-2,2),v+range(-2,2));
        CGContextStrokePath(c);
    }
}
static void shadow(float x,float y,int n,float dx=21,float dy=31,float step=9){
    for(int j=0;j<n;j++){
        pen(blue,range(1.4,3.6),range(.28,.6));
        float a=x+step*j,b=y+range(-3,3);
        segment(a,b,a+dx+range(-4,4),b+dy+range(-5,5));
    }
}
static void broken(float x,float y,float u,float v,unsigned tint=blue,float width=3){
    const int n=max(1,int(hypotf(u-x,v-y)/24));
    for(int j=0;j<n;j++){
        const float t=float(j)/n,z=(j+range(.45,.71))/n;
        pen(tint,width,range(.57,.92));segment(x+(u-x)*t,y+(v-y)*t,x+(u-x)*z,y+(v-y)*z);
    }
}
static void ring(float x,float y,float w,float h,unsigned tint=blue,float width=3){
    for(int i=0;i<3;i++){pen(tint,range(.57,.95)*width,.72);ellipse(x+range(-3,3),y+range(-3,3),w+range(-2,2),h+range(-2,2));}
}
static void window(float x,float y,float width,float h){
    stroke(x,y,width,h);stroke(x+14,y+14,width-28,h-28);
    trace(x+width/2,y+13,x+width/2,y+h-11);
    trace(x+13,y+h*.36,x+width-12,y+h*.36);
    for(int j=0;j<3;j++){
        pen(blue,3,.61);segment(x+23+j*12,y+h*.66,x+width*.26+j*12,y+h*.45);
    }
    stroke(x-11,y+h,width+22,13);shadow(x-5,y+h+13,(width-2)/8,11,14,8);
}
static void facade(){
    for(int j=0;j<72;j++){
        float x=range(-502,519),y=range(-498,-302);
        pen(blue,range(1.3,3),.42);segment(x,y,x-21,y+range(39,86));
    }
    // Four study bays flank the central door. The roof and base share the
    // strong horizontal moulding on the actual sea-facing elevation.
    stroke(-534,-203,1068,34);stroke(-509,-169,1018,391);stroke(-534,216,1068,34);
    shadow(-522,-163,115,12,17,9);
    for(int d:{-1,1}){
        stroke(-510,22+d*242,1020,15);
        for(int j:{91,302,496}){
            stroke(d*j-11,-166,22,378);
            for(int v:{-135,-51,58,161})rough(d*j,v,6);
        }
    }
    for(int j=0;j<4;j++){
        float x=-473+201*j+(j>=2?201:0);
        window(x,-106,141,235);shadow(x-8,-136,16,14,22,9.3);
    }
    stroke(-65,-138,130,343);trace(0,-138,0,201);
    for(int d:{-1,1}){
        for(int t:{16,34,49}){trace(d*t,-111,d*t,-12,2);trace(d*t,62,d*t,178,2);}
        rough(14*d,29,8);trace(14*d,29,51*d,29);
    }
    for(int t:{-404,-145,143,402}){stroke(t-8,-262,17,40);ring(t,-270,13,15,ochre,5);}
    for(int i=0;i<3;i++){
        pen(blue,3,.6);segment(-517,292+11*i,511,292+11*i);
    }
    for(int i=0;i<35;i++){
        float x=range(-486,409),y=range(316,432);
        sweep(x,y,x+17,y-10,x+56,y+15,x+89,y+2,blue,1.9);
    }
    note(@"last night",-303,485,69,-.048,red);note(@"at dawn",296,483,69,-.039,red);
    broken(-107,469,120,464,red);
}
static void report(){
    CGContextSaveGState(c);CGContextRotateCTM(c,-.057);
    outline({{-363,-425},{218,-425},{353,-286},{353,378},{-363,378},{-363,-425}});
    outline({{218,-425},{218,-286},{353,-286}});shadow(218,-275,15,12,19);
    shadow(-350,380,80,14,21);
    label(@"EAST  /  II",-306,-311,43,@"Baskerville-Italic",blue,0,0,3);
    trace(-307,-260,182,-260,2);
    note(@"a fall from height",-1,-97,86);
    sweep(-239,-61,-184,-84,42,-49,265,-82,red);
    note(@"9.45 pm",-170,63,65,-.067,red);note(@"11 pm",209,59,65,-.038,red);
    broken(-211,113,214,109,red);for(int x:{-211,214}){pen(red,5);segment(x,96,x,126);}
    note(@"Dr Chris",105,288,89,-.129);sweep(-64,311,87,286,160,319,294,276);
    CGContextRestoreGState(c);
}
static void mask(){
    for(int s:{-1,1}){
        CGContextSaveGState(c);CGContextScaleCTM(c,s,1);
        sweep(0,-321,118,-390,188,-392,311,-357);
        sweep(311,-357,264,-226,176,-163,71,-222);
        sweep(71,-222,30,-239,25,-163,0,-144);
        sweep(66,-288,99,-328,182,-338,221,-315);
        sweep(221,-315,175,-261,121,-255,66,-288);
        sweep(33,-316,82,-358,221,-368,286,-347,ochre,8);
        for(int k=0;k<27;k++){
            float x=72+5.3f*k;
            pen(blue,2.2,.68);segment(x,-274-23*powf(float(k-9)/18,2),x-11,-235-23*powf(float(k-13)/14,2));
        }
        ring(274,-331,9,9);sweep(307,-344,387,-325,445,-396,502,-291);
        sweep(304,-338,385,-303,440,-382,495,-286);
        CGContextRestoreGState(c);
    }
    broken(0,-315,0,-160,ochre,6);
}
static void pocket(){
    mask();
    outline({{-297,26},{-284,321},{-34,412},{263,327},{291,25},{-297,26}});
    outline({{-310,-18},{304,-20},{302,33},{-311,34},{-310,-18}});
    broken(-256,42,-249,292);broken(-248,294,-31,374);broken(-32,374,233,296);broken(232,293,249,38);
    for(int i=0;i<26;i++){
        float x=-281+22*i;
        pen(red,5,.94);segment(x-8,-30,x+5,43);
        pen(red,2.8,.84);ellipse(x-8,-30,4);ellipse(x+5,44,3);
    }
    sweep(-282,-32,-345,-77,-363,5,-419,-38,red);
    CGContextSaveGState(c);CGContextTranslateCTM(c,0,177);CGContextRotateCTM(c,.065);
    broken(-167,-94,167,-94);broken(-167,94,167,94);broken(167,-94,167,94);broken(-167,-94,-167,94);
    note(@"key card",1,26,69,-.083);
    CGContextRestoreGState(c);
    note(@"stitches",397,-107,60,-.08,red);pointer(374,-83,263,-25);
}
static void plan(){
    constexpr float d=40.f;
    measure(-390,-500,500,@"25 m");
    stroke(-500,-310,1000,472);stroke(-482,-293,964,435);
    trace(-483,-163,481,-163);trace(-483,-152,481,-152);
    for(int centre:{-10,-5,5,10}){
        float x=centre*d;
        for(int side:{-1,1})trace(x+side*96,-153,x+side*96,146,2);
        stroke(x-57,-162,114,30);broken(x,-121,x,-31);stroke(x-53,120,106,26);
        shadow(x-59,85,11,10,24,10);
    }
    for(int s:{-1,1})trace(103*s,-150,103*s,144);
    stroke(-76,127,152,32);trace(0,121,0,163);
    broken(-420,-225,422,-225,red,5);
    note(@"W",-438,-204,53);note(@"E",442,-204,53);
    for(int s:{-1,1})broken(s*492,181,s*492,345);
    stroke(-510,345,1020,87);shadow(-501,440,100,14,20,10);
    for(int i=0;i<=100;i++){
        float x=-500+10*i;
        pen(i%20?blue:red,i%4?2.2:3.1,.89);segment(x,346,x,346+(i%4?21:42));
        if(i%20==0)note([NSString stringWithFormat:@"%d",i/4],clamp(x,-484.f,484.f),422,39,-.013);
    }
    note(@"brass",0,287,64,-.03,red);
}
static void compare(){
    for(int pass=0;pass<2;pass++){
        int y=-338+pass*522;
        note(pass?@"6.20 am":@"11.20 pm",-328,y-48,68,-.02,red);
        for(int i=0;i<4;i++){
            int x=-474+i*247;
            window(x,y,184,251);
            if(i==2){
                pen(red,7,.96);segment(x-4,y+99,x+23,y+66);
                ring(x+13,y+84,43,43,red,4);
            }
            if(i==1){
                broken(x+16,y-32,x+175,y-32,red);
                if(pass)for(int j=0;j<4;j++){
                    pen(red,7,.93);segment(x+41+34*j,y+184,x+32+34*j,y+217);
                }
            }
        }
        trace(-505,y+285,485,y+285,2);
        note(pass?@"four":@"empty?",-125,y+358,68,-.09,red);
    }
    note(@"a nick",256,-441,69,-.078,red);pointer(229,-424,73,-296);
}
static void hooks(){
    stroke(-421,-223,842,406);stroke(-406,-204,812,375);shadow(-407,187,90,15,25);
    for(int k:{-1,0,1}){
        float x=261*k;
        ring(x,-86,54,55);ring(x,-86,39,40);rough(x,-86,10);
        for(int d:{-5,5})sweep(x+d,-66,x-3+d,138,x+99+d,143,x+88+d,25);
        rough(x+88,22,14);
        note([NSString stringWithFormat:@"0%d",k+2],x,306,67,-.08,red);
    }
    for(int i=0;i<17;i++){
        float x=range(-390,264),y=range(-195,132);
        pen(blue,1.5,.37);segment(x,y,x+range(40,119),y+range(-2,3));
    }
}
static void wheel(){
    dial(0,-213,181,36,-.32);
    stroke(-389,26,778,345);trace(-389,111,389,111);
    for(int j=0;j<4;j++){
        float x=-291+j*194;
        if(j)trace(x-96,25,x-96,373);
        note(@[@"I",@"II",@"III",@"IV"][j],x,93,59,-.032,red);
    }
    for(int i=1;i<5;i++)broken(-384,111+i*49,385,111+i*49);
    shadow(-367,374,79,12,19);
}
static void sconce(){
    for(int y:{-395,395}){
        trace(-404,y,421,y);shadow(-386,y+3,84,17,22);
    }
    trace(-69,-370,-69,391);trace(-48,-370,-48,389);
    stroke(-31,-125,99,257);stroke(-13,-93,132,193);
    for(int d:{-1,1}){
        stroke(58,93*d-10,93,21);
        outline({{58,119.*d},{76,158.*d},{115,158.*d},{145,119.*d}});
        for(int j=0;j<6;j++){
            pen(ochre,4,.63);segment(149,14*j*d,232,(21+24*j)*d);
        }
    }
    broken(-315,0,383,0,red);
    for(int side:{-1,1}){
        float y=side*184;
        broken(-236,side*28,-236,side*353,red);
        trace(-258,y+14,-216,y-14);trace(-258,y,-216,y-28);
    }
}
static void telescope(){
    for(int i:{-1,0,1}){
        trace(15,-74,15+218*i,301);trace(32,-64,33+218*i,304);
    }
    ring(18,-64,55,58);rough(18,-64,16);
    CGContextSaveGState(c);CGContextTranslateCTM(c,-16,-182);CGContextRotateCTM(c,-.281);
    for(int i=0;i<4;i++){
        float x=-401+180*i,h=34+i*17;
        stroke(x,-h,182,2*h);stroke(x-12,-h-13,21,2*h+26);shadow(x+11,h-19,18,-10,16);
    }
    ring(324,0,33,96);ring(333,0,19,70);
    CGContextRestoreGState(c);
    stroke(-374,358,772,97);
    for(int i=0;i<8;i++){
        float x=-323+95*i;
        note([NSString stringWithFormat:@"%d",i+1],x,433,67,-.081);
        if(i!=3){pen(red,5,.94);segment(x-29,440,x+25,374);segment(x-14,432,x+23,388);}
    }
}
static void books(){
    stroke(-387,-344,782,697);stroke(-361,-317,730,646);
    for(int row=0;row<2;row++){
        float y=298-312*row;
        for(int side:{-1,1})for(int j=0;j<5;j++){
            float x=side*(82+j*56)-24,h=range(168,271);
            stroke(x,y-h,48,h);
            for(float z:{y-h+29,y-h+38,y-17})trace(x+4,z,x+46,z,2);
            if(j%2)shadow(x+5,y-h+84,5,7,52,8);
        }
        trace(-331,y+14,337,y+14);
    }
    stroke(-48,-307,101,619);
    ring(0,-9,71,79);ring(0,-9,57,63);rough(0,-21,13);
    trace(-5,-8,-16,24);trace(5,-8,16,24);trace(-15,24,15,24);
    for(int i=0;i<4;i++)broken(-239+i*25,259,163+i*22,-285,ochre,5);
    for(int s:{-1,1})for(int t:{-1,1})shadow(400*s-47,386*t,13,26,-23);
}
static void routes(){
    rough(0,0,380);rough(0,0,364);rough(0,0,323);
    for(int j=0;j<72;j++){
        float a=j*tau/72,inner=j%3?349:330;
        pen(blue,j%3?2:4,.74);segment(355*cos(a),355*sin(a),inner*cos(a),inner*sin(a));
    }
    for(float angle:{-.91f,.48f,1.97f,3.16f}){
        float x=263*cos(angle),y=263*sin(angle);
        broken(x*.19,y*.19,x*.9,y*.9,red,5);ring(x,y,33,27);
    }
    ring(0,0,58,48,red,5);rough(0,0,8);
    note(@"N",0,-407,69);note(@"E",426,22,69);note(@"W",-433,27,69);
    note(@"Central",127,446,71,-.095,red);pointer(67,380,19,74);
}
static void tea(){
    ring(-37,231,424,107);ring(-37,225,389,91);
    sweep(-459,231,-438,417,368,423,390,231);
    sweep(198,-118,456,-299,455,29,142,124);
    sweep(190,-73,416,-221,367,9,170,81);
    ring(-42,-187,256,70);ring(-42,-187,229,56);
    sweep(-297,-184,-273,125,-202,191,-145,195);
    sweep(214,-189,204,89,149,174,62,196);
    sweep(-146,190,-107,237,46,221,74,190);
    sweep(-144,213,-86,252,42,247,77,213);
    shadow(-232,61,5,49,69,13);
    pen(ochre,8,.98);
    for(auto dz:{-3,3}){
        segment(-69+dz,-123,-22+dz,-47);segment(-22+dz,-47,-65+dz,31);
        segment(-65+dz,31,26+dz,161);segment(-34+dz,-23,74+dz,-5);
        segment(74+dz,-5,136+dz,-57);
    }
    note(@"gold",304,-357,75,-.059,red);pointer(260,-326,119,-94);
}
static void logbook(bool nora){
    for(int s:{-1,1}){
        CGContextSaveGState(c);CGContextScaleCTM(c,s,1);
        for(int k:{0,1,2,3}){
            float y=220+12*k;
            sweep(0,y,119,y-97,247,y-53,436,y-8);
        }
        trace(436,-310,436,249);trace(0,-283,0,261);
        sweep(0,-279,100,-363,275,-359,437,-305);
        for(int j=0;j<5;j++){
            float y=-13+36*j;
            sweep(49,y,147,y-57,212,y-32,378,y-8,blue,1.85);
        }
        CGContextRestoreGState(c);
    }
    if(nora){
        note(@"For Nora",-212,-156,83,-.034,red);
        sweep(-319,-112,-215,-145,-142,-111,-80,-131);
        outline({{251,-304},{307,-288},{309,96},{271,48},{247,89},{251,-304}});
        shadow(263,-288,6,3,255,6);
    }else{
        for(int i=0;i<8;i++){
            float x=-379+94*i+(i>3?60:0);
            stroke(x,-197,48,73);pen(ochre,18,.86);segment(x+23,-179,x+26,-145);
        }
    }
}
static void leather(){
    stroke(-342,-327,684,272);stroke(-321,-302,642,232);
    for(int x:{-199,144})stroke(x,-83,57,66);
    stroke(-348,-37,695,349);
    for(float y:{-9.f,291.f})broken(-329,y,321,y,ochre,4);
    for(float x:{-318.f,317.f})broken(x,8,x,279,ochre,4);
    for(int i=0;i<92;i++){
        pen(blue,2.4,.37);ellipse(range(-300,-59),range(21,262),range(1,5));
    }
    CGContextSaveGState(c);CGContextTranslateCTM(c,140,136);
    rough(0,0,146);rough(0,0,128);
    outline({{-99,-85},{-51,-24},{-57,12},{24,27},{88,95}});
    outline({{-55,-16},{30,-61},{42,-118}});trace(8,31,-44,99,2);
    shadow(45,-78,3,32,48,11);CGContextRestoreGState(c);
}
static void guards(int page){
    if(page==25){
        for(int sign:{-1,1}){
            CGContextSaveGState(c);CGContextScaleCTM(c,sign,1);
            rough(175,-73,133);rough(175,-73,118);
            for(int j=-16;j<=16;j++){
                float x=j*6.55f,d=sqrtf(114*114-x*x);
                pen(blue,5.7,.68);segment(175+x,-73-d,175+x,-73+d);
            }
            trace(302,-119,429,-217);sweep(427,-214,471,-246,508,-198,495,-172);
            CGContextRestoreGState(c);
        }
        sweep(-45,-89,-15,-136,15,-136,45,-89);
        trace(-391,205,385,205);trace(-391,214,385,214);
        for(int i=-1;i<=1;i+=2)trace(76*i,127,76*i,209);
        shadow(-69,132,13,23,69);
    }else if(page==26){
        ring(-112,-132,165,178);ring(-112,-132,94,105);
        sweep(-110,-311,12,-330,174,-281,182,-158);
        sweep(182,-158,201,6,84,58,-110,46);shadow(-88,-307,11,38,37,10);
        outline({{-114,47},{270,81},{326,65},{291,48},{309,13},{162,-5}});
        outline({{-301,204},{56,204},{98,241},{56,276},{-301,276}});
        for(int y:{204,276})broken(114,y,368,y,red);
        pen(red,4);segment(350,181,350,296);
        note(@"=",274,266,94,-.033,red);
    }else{
        stroke(-295,-295,590,590);stroke(-270,-270,540,540);
        for(int j=0;j<4;j++){
            CGContextSaveGState(c);CGContextRotateCTM(c,tau*j/4);
            ring(0,-199,23,23,j==0?red:blue);
            broken(-57,-199,-158,-199,j==0?red:blue,5);
            shadow(40,-216,17,-6,38,8);
            CGContextRestoreGState(c);
        }
        note(@"II",0,39,113);trace(-80,31,73,30,1);
    }
}
static void illustrate(int page){
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,761,1015);CGContextRotateCTM(c,-.033);
    switch(page){
        case 0:facade();break;
        case 4:report();break;
        case 10:pocket();break;
        case 11:plan();break;
        case 12:compare();break;
        case 13:hooks();break;
        case 15:wheel();break;
        case 16:sconce();break;
        case 17:telescope();break;
        case 18:books();break;
        case 19:routes();break;
        case 20:tea();break;
        case 22:logbook(false);break;
        case 23:logbook(true);break;
        case 24:leather();break;
        case 25:case 26:case 27:guards(page);break;
    }
    CGContextRestoreGState(c);
}
// A small locator drawing below the shorter observations is based on the
// item's actual world coordinates. It only marks what Tower has already seen.
static void locator(int page){
    const auto& prop=RainWalk::Traces::Items[page>=25?0:page-13];
    const float x=page>=25?-5.f:prop.x,z=page>=25?0.f:prop.z;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,2276,1469);CGContextRotateCTM(c,-.013);
    stroke(-425,-170,850,340);stroke(-418,-163,836,326);
    trace(-419,-102,419,-102);
    for(int s:{-1,1}){
        trace(85*s,-102,85*s,164);
        trace(255*s,-102,255*s,164);
        for(float xx:{170.f,340.f}){
            stroke(xx*s-30,-111,60,20);trace(xx*s-32,150,xx*s+32,150,2);
        }
    }
    stroke(-46,156,92,22);
    float mx=x*34,my=(z+1)*34;
    if(page<25){
        ring(mx,my,23,22,red,4);pen(red,13,.93);ellipse(mx,my,5);
    }else ring(mx,my,58,91,red,4);
    NSString* place=z< -4?@"the corridor":x< -7.5?@"study I":x< -2.5?@"study II":
        x<2.5?@"the entrance hall":x<7.5?@"study III":@"study IV";
    note(place,269,258,64,-.037,red);
    CGContextRestoreGState(c);
}
static NSArray<NSString*>* observation(int page){
    // Exactly the text read aloud in folio_voice.py, taken from its source.
    auto entry=RainWalk::Traces::Items[page-13];
    NSString* text=[NSString stringWithUTF8String:entry.en];
    NSDictionary* attrs=@{NSFontAttributeName:[NSFont fontWithName:writing size:99]};
    NSMutableArray* lines=[NSMutableArray array];
    NSString* line=@"";
    for(NSString* word in [text componentsSeparatedByString:@" "]){
        NSString* next=line.length?[line stringByAppendingFormat:@" %@",word]:word;
        if(line.length&&([next sizeWithAttributes:attrs].width>1160||[line hasSuffix:@"."])){
            [lines addObject:line];line=word;
        }else line=next;
    }
    if(line.length)[lines addObject:line];
    return lines;
}
static void entries(buffer& sheet,buffer& over,const buffer& base,CGColorSpaceRef space){
    constexpr int thumb=624,tall=416;
    auto proofs=CGBitmapContextCreate(nullptr,thumb*3,tall*6,8,0,space,uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    if(!proofs)exit(8);
    int entry=0;
    auto write=[&](int page,NSString* tab,NSString* heading,NSString* marginal,NSArray<NSString*>* lines=nil){@autoreleasepool{
        // Reproducible even when an earlier page is re-lettered.
        rng.seed(39417+page*317);
        std::copy(base.begin(),base.end(),sheet.begin());
        fill(over.begin(),over.end(),0);
        for(int p=0;p<2;p++){
            label([NSString stringWithFormat:@"Nº  %02d",page],1364+1536*p,226,48,@"Baskerville-Italic",red,2);
            label([NSString stringWithFormat:@"%d",page*2+p+1],768+1536*p,1857,45,@"Baskerville-Italic",blue,1);
        }
        label(tab,767,404,46,@"Baskerville",red,1,0,4);
        illustrate(page);
        label(marginal,767,1678,84,writing,red,1,-.018);
        label(heading,1711,496,133,titleHand,blue,0,-.022);
        sweep(1707,546,1884,539,2164,519,2384,529,red,3);
        if(!lines)lines=observation(page);
        if(lines.count>(page>=13?5:8))exit(9);
        for(NSUInteger n=0;n<lines.count;n++){
            if(!lines[n].length)continue;
            label(lines[n],1717+range(-7,7),651+139*n,98+range(-1.5,1.3),writing,blue,0,range(-.019,.002));
        }
        if(page>=13)locator(page);
        CGContextFlush(c);
        for(size_t j=0;j<sheet.size();j+=4){
            if(!memcmp(sheet.data()+j,base.data()+j,3))continue;
            memcpy(over.data()+j,sheet.data()+j,3);
            over[j+3]=1; // Fully visible from the first frame. Only 6–8 are timed.
        }
        save([NSString stringWithFormat:@"ink%02d.leaf",page],over);
        CGImageRef image=CGBitmapContextCreateImage(c);
        CGContextDrawImage(proofs,CGRectMake((entry%3)*thumb,(5-entry/3)*tall,thumb,tall),image);
        CGImageRelease(image);++entry;
    }};
    write(0,@"GIANT HALL",@"At daybreak",@"How did we miss them?",
        @[@"Ever since we came ashore,",@"I have had the strangest",@"feeling I have met her before.",
          @"She calls me Tower.",@"I call her the Lovers.",@"We saw four bodies at dawn,",
          @"in a room we searched",@"last night."]);
    write(4,@"SECOND STUDY",@"First findings",@"Where did he fall from?",
        @[@"The doctor left his first",@"findings here in the study.",@"",
          @"He wrote, a fall from height.",@"Between nine forty-five",@"and eleven p.m.",@"",
          @"But this place only has one floor."]);
    write(10,@"SECOND STUDY",@"Temperance",@"His own card.",
        @[@"Temperance. I'd know",@"that mask anywhere.",@"",@"His key card is right here",@"in his pocket.",@"",
          @"The pocket's been sewn shut."]);
    write(11,@"THE CORRIDOR",@"End to end",@"Twenty-five metres.",
        @[@"The brass scale runs",@"east to west.",@"",@"Twenty-five metres,",@"end to end.",@"",
          @"I walked it twice,",@"just to be sure."]);
    write(12,@"THE SEAWARD SIDE",@"The same window",@"This time, four bodies.",
        @[@"I know the nick on",@"that third window.",@"",@"We looked through the second",
          @"window at eleven twenty.",@"",@"At six twenty we stood",@"at that very same window."]);
    // The measuring scale and window frame already have full entries 11 and 12.
    write(13,@"BY THE DOOR",@"Night duty",@"Three empty hooks.");
    write(15,@"THE REGISTER",@"A cleaning log",@"Four columns.");
    write(16,@"THE LIGHT",@"A repair drawing",@"Halfway.");
    write(17,@"THE STAND",@"The telescope",@"Only the fourth.");
    write(18,@"UNDER GLASS",@"A locked bookcase",@"Built into the wall.");
    write(19,@"THE ROUTES",@"Central Island",@"Change here.");
    write(20,@"THE CUP",@"A careful repair",@"Gold in the cracks.");
    write(22,@"THE LAMPS",@"An old register",@"Eight lights.");
    write(23,@"THE FLYLEAF",@"A gift",@"For Nora.");
    write(24,@"THE CASE",@"A cracked lens",@"Salt on the leather.");
    write(25,@"NIGHT WATCH   /   I",@"The dark glasses",@"By the door.",
        @[@"Those dark glasses. He was",@"the one on duty by the door.",@"What's holding him down",
          @"runs right up to the edge",@"of the black panel."]);
    write(26,@"NIGHT WATCH   /   II",@"The roll of tape",@"The same width.",
        @[@"There's a roll of tape",@"by his shoulder.",@"",@"The same width as the strips",@"across his coat."]);
    write(27,@"NIGHT WATCH   /   III",@"The third guard",@"One on each side.",
        @[@"The third guard. That's",@"everyone from the night watch.",@"",
          @"Three guards, one guest.",@"One on each side."]);
    CGImageRef strip=CGBitmapContextCreateImage(proofs);
    NSBitmapImageRep* rep=[[NSBitmapImageRep alloc]initWithCGImage:strip];
    [[NSFileManager defaultManager] createDirectoryAtPath:@"tmp/ue/chapter/art" withIntermediateDirectories:YES attributes:nil error:nil];
    [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"tmp/ue/chapter/art/fieldproof.png" atomically:YES];
    CGImageRelease(strip);CGContextRelease(proofs);
}
} // field

int main(int argc,const char* argv[]){@autoreleasepool{
    for(NSString* name in @[@"Caveat.ttf",@"OoohBaby-Regular.ttf"]){
        NSURL *url=[NSURL fileURLWithPath:[@"assets/inspection/pen" stringByAppendingPathComponent:name]];
        if(!CTFontManagerRegisterFontsForURL((__bridge CFURLRef)url,kCTFontManagerScopeProcess,nullptr))return 4;
    }
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    buffer sheet(W*H*4),over(W*H*4);
    c=CGBitmapContextCreate(sheet.data(),W,H,8,W*4,space,uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    CGContextTranslateCTM(c,0,H);CGContextScaleCTM(c,scale,-scale);CGContextSetLineCap(c,kCGLineCapRound);
    const bool fieldOnly=argc==2&&!strcmp(argv[1],"--field-only");
    if(fieldOnly){
        NSData* data=[NSData dataWithContentsOfFile:[directory stringByAppendingPathComponent:@"stock.leaf"]];
        uLongf size=sheet.size();
        if(!data||uncompress(sheet.data(),&size,(const Bytef*)data.bytes,data.length)!=Z_OK||size!=sheet.size())return 6;
    }else stock(sheet);
    const buffer base=sheet;
    if(!fieldOnly)save(@"stock.leaf",base);
    NSArray* headings=@[@"The same door",@"Behind the panel",@"Daybreak",@"Saturday"];
    NSArray* left=@[@"THE HANDLE",@"A SECTION",@"ONE WINDOW",@"A LOOSE PAGE"];
    NSArray* posts=@[@"Did we ever try the lock?",@"What did I miss?",@"The view had changed.",@"Keep the pencil for Nora."];
    NSArray* body=@[
      @[@[@"At 11.20, the whole hall",@"was upside down."],@[@"The handles were still",@"halfway up the door."],@[@"We pressed down.",@"We should have lifted them."]],
      @[@[@"The black panel was loose.",@"It fell as the hall turned."],@[@"All four were fastened to it.",@"They were now underneath."],@[@"From the window, I saw",@"only a dark floor."]],
      @[@[@"After we left, the hall",@"turned back."],@[@"The panel slid back with it.",@"All four were in plain sight."],@[@"At 6.20, we looked through",@"the very same window."]],
      @[@[@"I sharpened the blue pencil",@"again."],@[@"It is too short for my",@"hand now."],@[@"Nora drew a ship on my cuff.",@"I let her finish the sails."]]
    ];
    if(!fieldOnly)for(int i=0;i<4;i++){@autoreleasepool{
        std::copy(base.begin(),base.end(),sheet.begin());
        fill(over.begin(),over.end(),0);
        for(int p=0;p<2;p++){
            label([NSString stringWithFormat:@"Nº  %02d",6+i],1364+1536*p,226,48,@"Baskerville-Italic",red,2);
            label([NSString stringWithFormat:@"%d",(6+i)*2+p+1],768+1536*p,1857,45,@"Baskerville-Italic",blue,1);
        }
        label(left[i],767,404,46,@"Baskerville",red,1,0,4);
        sketch(6+i);
        label(posts[i],767,1678,88,writing,red,1,-.018);
        label(headings[i],1711,496,133,titleHand,blue,0,-.022);
        pen(red,3.1,.69);
        CGContextBeginPath(c);CGContextMoveToPoint(c,1707,546);
        CGContextAddCurveToPoint(c,1884,539,2164,519,2384,529);CGContextStrokePath(c);
        for(int g=0;g<3;g++)for(int n=0;n<2;n++){
            NSString* line=body[i][g][n];
            label(line,1716+range(-7,7),651+139*(3*g+n),98+range(-1.5,1.3),writing,blue,0,range(-.019,.002));
        }
        CGContextFlush(c);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int j=(y*W+x)*4;
            if(!memcmp(sheet.data()+j,base.data()+j,3))continue;
            memcpy(over.data()+j,sheet.data()+j,3);
            float u=x/scale,v=y/scale,progress=0;
            if(i!=3&&v>=303&&v<1756){
                if(u<1536&&v>=1560)progress=3.f+clamp((u-158)/1207,0.f,.96f);
                else if(u>1536){
                    float advance=clamp((u-1711)/1204+.009f*sin(u*.054f)-.00022f*fmodf(v,139),0.f,.985f);
                    if(v<550)progress=.238*advance;
                    else{
                        int row=clamp((int)((v-550)/139),0,7);
                        int group=row/3;
                        float fraction=(row%3+advance)*.494f;
                        progress=group+(group==0?.236f+.762f*fraction:fraction);
                    }
                }
            }
            over[j+3]=clamp(1+int(progress*63),1,254);
        }
        save([NSString stringWithFormat:@"ink%02d.leaf",6+i],over);
        CGImageRef cg=CGBitmapContextCreateImage(c);
        NSBitmapImageRep* rep=[[NSBitmapImageRep alloc]initWithCGImage:cg];
        NSData* png=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        [png writeToFile:[NSString stringWithFormat:@"tmp/ue/chapter/art/ink%d.png",i+6] atomically:YES];
        CGImageRelease(cg);
    }}
    field::entries(sheet,over,base,space);
    CGColorSpaceRelease(space);CGContextRelease(c);
}}
