// The paper and a sparse, timed pigment layer share the book's original UV layout.
// Build with clang++ -std=c++20 -fobjc-arc -framework Cocoa -framework CoreText -lz
#define HANDDRAWN_MARKS_ONLY
#include "leaves.mm"
#include <zlib.h>
static constexpr int W=2160,H=1440;
static constexpr float scale=W/3072.f;
using buffer=vector<uint8_t>;
static NSString *writing=@"Caveat-Regular",*titleHand=@"OoohBaby-Regular";
static NSString *directory=@"Unreal/RainMuseum/Content/Archive/Recall";
static void save(NSString *name,const buffer& data){
    uLongf n=compressBound(data.size());
    buffer packed(n);
    if(compress2(packed.data(),&n,data.data(),data.size(),7)!=Z_OK)exit(7);
    if(![[NSData dataWithBytes:packed.data() length:n] writeToFile:[directory stringByAppendingPathComponent:name] atomically:YES])exit(3);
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

int main(){@autoreleasepool{
    for(NSString* name in @[@"Caveat.ttf",@"OoohBaby-Regular.ttf"]){
        NSURL *url=[NSURL fileURLWithPath:[@"assets/inspection/pen" stringByAppendingPathComponent:name]];
        if(!CTFontManagerRegisterFontsForURL((__bridge CFURLRef)url,kCTFontManagerScopeProcess,nullptr))return 4;
    }
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    buffer sheet(W*H*4),over(W*H*4);
    c=CGBitmapContextCreate(sheet.data(),W,H,8,W*4,space,uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    CGContextTranslateCTM(c,0,H);CGContextScaleCTM(c,scale,-scale);CGContextSetLineCap(c,kCGLineCapRound);
    stock(sheet);
    const buffer base=sheet;
    save(@"stock.leaf",base);
    NSArray* headings=@[@"The same door",@"Behind the panel",@"Daybreak",@"Saturday"];
    NSArray* left=@[@"THE HANDLE",@"A SECTION",@"ONE WINDOW",@"A LOOSE PAGE"];
    NSArray* posts=@[@"Did we ever try the lock?",@"What did I miss?",@"The view had changed.",@"Keep the pencil for Nora."];
    NSArray* body=@[
      @[@[@"At 11.20, the whole hall",@"was upside down."],@[@"The handles were still",@"halfway up the door."],@[@"We pressed down.",@"We should have lifted them."]],
      @[@[@"The black panel was loose.",@"It fell as the hall turned."],@[@"All four were fastened to it.",@"They were now underneath."],@[@"From the window, I saw",@"only a dark floor."]],
      @[@[@"After we left, the hall",@"turned back."],@[@"The panel slid back with it.",@"All four were in plain sight."],@[@"At 6.20, we looked through",@"the very same window."]],
      @[@[@"I sharpened the blue pencil",@"again."],@[@"It is too short for my",@"hand now."],@[@"Nora drew a ship on my cuff.",@"I let her finish the sails."]]
    ];
    for(int i=0;i<4;i++){@autoreleasepool{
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
    CGColorSpaceRelease(space);CGContextRelease(c);
}}
