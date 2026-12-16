// Vector drawings and handwritten English field notes for the curved book mesh in EastIsland.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <random>
using namespace std;
static CGContextRef c;
static const CGFloat tau=2*M_PI;
static mt19937 rng(1143);
static float range(float a,float b){return a+(b-a)*float(rng())/float(rng.max());}
static const unsigned black=0x2a2926,blue=0x173443,red=0x882c2a;
void pen(unsigned color=black,float width=3,float density=.89){
    CGFloat r=(color>>16)/255.,g=((color>>8)&255)/255.,b=(color&255)/255.;
    CGContextSetRGBStrokeColor(c,r,g,b,density);CGContextSetRGBFillColor(c,r,g,b,density);CGContextSetLineWidth(c,width);
}
void segment(float x,float y,float X,float Y){
    CGContextBeginPath(c);CGContextMoveToPoint(c,x,y);CGContextAddLineToPoint(c,X,Y);CGContextStrokePath(c);
}
void trace(float x,float y,float X,float Y,int n=3){
    for(int j=0;j<n;j++){
        pen(blue,range(1.1,3.1),range(.46,.8));
        CGContextBeginPath(c);CGContextMoveToPoint(c,x+range(-4,4),y+range(-3,3));
        for(int k=1;k<=19;k++){
            float u=k/19.f;
            CGContextAddLineToPoint(c,x+(X-x)*u+range(-1.6,1.6),y+(Y-y)*u+range(-1.6,1.6));
        }
        CGContextStrokePath(c);
    }
}
void ellipse(float x,float y,float r,float s=-1){
    if(s<0)s=r;CGContextStrokeEllipseInRect(c,CGRectMake(x-r,y-s,2*r,2*s));
}
void rough(float x,float y,float r){
    for(int k=0;k<4;k++){
        pen(blue,range(1.4,2.3),range(.46,.8));ellipse(x+range(-2,2),y+range(-2,2),r+range(-1.3,1.3),r+range(-1.5,1.5));
    }
}
void stroke(float x,float y,float w,float h){
    trace(x,y,x+w,y);trace(x,y+h,x+w,y+h);trace(x,y,x,y+h);trace(x+w,y,x+w,y+h);
}
void label(NSString* s,float x,float y,float size,NSString* face=@"Baskerville",unsigned color=black,int align=0,float tilt=0,float k=0){
    NSFont *font=[NSFont fontWithName:face size:size]?:[NSFont systemFontOfSize:size];
    NSDictionary* style=@{NSFontAttributeName:font,NSKernAttributeName:@(k),NSForegroundColorAttributeName:[NSColor colorWithRed:(color>>16)/255. green:((color>>8)&255)/255. blue:(color&255)/255. alpha:.92]};
    NSAttributedString* a=[[NSAttributedString alloc]initWithString:s attributes:style];
    CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
    double w=CTLineGetTypographicBounds(line,nullptr,nullptr,nullptr);
    if([face hasPrefix:@"Caveat"] || [face hasPrefix:@"OoohBaby"]){
        const float available=align==1?1260.f:2900.f-x;
        if(w>available){
            CFRelease(line);
            float smaller=size*available/w*.998;
            if(smaller<67)fprintf(stderr,"Narrow line %.1f pt    %s\n",smaller,s.UTF8String);
            label(s,x,y,smaller,face,color,align,tilt,k);
            return;
        }
    }
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,x,y);CGContextRotateCTM(c,tilt);CGContextScaleCTM(c,1,-1);
    CGContextSetTextMatrix(c,CGAffineTransformIdentity);CGContextSetTextPosition(c,align==0?0:align==1?-w/2.:-w,0);
    CTLineDraw(line,c);CFRelease(line);CGContextRestoreGState(c);
}
void measure(float y,float x1,float x2,NSString* note){
    pen(red,2,.83);segment(x1,y,x2,y);
    for(float x:{x1,x2}){segment(x,y-26,x,y+26);segment(x-9,y+10,x+9,y-10);}
    label(note,(x1+x2)*.5,y-19,49,@"Baskerville-Italic",red,1);
}
void dial(float x,float y,float r,int n,float needle){
    rough(x,y,r);rough(x,y,r*.89);
    pen(blue,2.47);
    for(int k=0;k<n;k++){
        float a=k*tau/n;
        float t=k%5==0?.642:.747;
        segment(x+.844*r*cos(a),y+.844*r*sin(a),x+t*r*cos(a),y+t*r*sin(a));
    }
    pen(red,6);segment(x,y,x+r*.79*cos(needle),y+r*.79*sin(needle));rough(x,y,r*.071);
}
void draw(int i){
    CGContextSaveGState(c);CGContextTranslateCTM(c,762,1016);
    CGContextRotateCTM(c,-.054);
    if(i==0){
        rough(0,0,394);rough(0,0,376);rough(0,0,322);rough(0,0,142);
        for(int j=0;j<120;j++){
            float a=j*tau/120;
            float t=j%5==0?332:352;
            pen(blue,j%5==0?5:2,.75);segment(367*cos(a),367*sin(a),t*cos(a),t*sin(a));
        }
        for(int j=0;j<16;j++){
            float a=j*tau/16,r=j%4==0?311:j%2==0?259:185;
            for(int k:{-1,1})trace(65*cos(a+k*.31),65*sin(a+k*.31),r*cos(a),r*sin(a),3);
            trace(0,0,r*cos(a),r*sin(a),2);
        }
        rough(0,0,29);
        label(@"N",0,-419,74,@"Baskerville",red,1);
        label(@"S",0,478,67,@"Baskerville",blue,1);
        label(@"W",-456,20,67,@"Baskerville",blue,1);
        label(@"E",456,20,67,@"Baskerville",blue,1);
    }else if(i==1){
        stroke(-340,-450,680,900);stroke(-323,-430,646,864);trace(0,-423,0,427);
        for(int k:{-1,1}){
            for(int j=0;j<6;j++)trace(k*(76+j*38),-363,k*(76+j*38),-73,2);
            for(int j=0;j<6;j++)trace(k*(76+j*38),72,k*(76+j*38),362,2);
            stroke(k*53-18,-52,36,104);rough(k*53,0,13);
            trace(k*56,0,k*210,0,6);trace(k*56,13,k*210,13,5);
            for(int m:{-1,1})for(int j=0;j<3;j++)trace(k*348,m*262+j*8,k*379,m*262+j*8,3);
        }
        pen(red,2);segment(-390,0,441,0);
        CGContextSaveGState(c);CGContextRotateCTM(c,-M_PI*.5);measure(-402,-449,449,@"4 m");measure(424,-448,0,@"2 m");CGContextRestoreGState(c);
    }else if(i==2){
        stroke(-485,-276,970,552);stroke(-469,-257,938,514);
        for(int j=0;j<8;j++){
            float x=-336+224*(j%4),y=-131+251*(j/4);
            dial(x,y,85.4,30,-2.2+j*.631);
            label([NSString stringWithFormat:@"%02d",j+1],x,y+120,36,@"Baskerville",blue,1);
        }
        pen(red,4);ellipse(336,-131,103,104);ellipse(337,-129,108,104);
        label(@"IV",384,-339,73,@"Baskerville-Italic",red,1,-.063);
        pen(red,3);segment(381,-306,337,-234);
    }else if(i==3){
        stroke(-392,-458,784,916);stroke(-366,-426,732,852);
        stroke(-324,-374,648,748);stroke(-303,-350,606,700);
        for(int n=0;n<89;n++){
            float y=-333+n*7.53;
            pen(blue,1.01,.463);segment(-299,y+12,304,y-10);
        }
        for(int k:{-1,1})for(int j:{-1,1}){rough(343*k,400*j,14);rough(343*k,400*j,6);}
        for(int n=0;n<170;n++){
            int k=n%2==0?-1:1;float x=range(-65,65)+k*103,y=range(-149,149)+k*37;
            if(pow((x-k*103)/65,2)+pow((y-k*37)/158,2)<1.){
                pen(blue,range(2,12),.73);ellipse(x,y,range(1,8),range(3,15));
            }
        }
        pen(red,4);for(int j=0;j<5;j++)segment(-402+j*3,-219,-412+j*3,-157);
        label(@"?",-463,-183,81,@"Baskerville-Italic",red,1);
    }else if(i==4){
        dial(-47,-84,321,60,-1.843);
        pen(red,9);segment(-47,-84,-279,-84);
        rough(-47,-84,51);
        for(int k:{-1,1}){trace(k*174-47,-352,k*146-47,-465);trace(k*174-47,181,k*146-47,309);}
        pen(blue,3);segment(-413,416,419,416);for(int i=0;i<11;i++)segment(-410+82*i,404,-410+82*i,428);
        label(@"21.45",-389,383,50,@"Baskerville-Italic",red);
        label(@"23.00",410,383,50,@"Baskerville-Italic",red,2);
    }else{
        // The three intended crossings all start at Central Island. Dashed
        // lines indicate the assignments, never a route confirmed by a ticket.
        for(int i=0;i<38;i++){
            float y=-361+i*20;
            for(int j=0;j<11;j++){
                float x=-413+j*72;
                pen(blue,1.4,.45);segment(x,y+range(-4,4),x+range(20,61),y+range(-3,3));
            }
        }
        for(int i=0;i<4;i++){
            float x=(i==0?0:i==1?-290:i==2?87:297),y=(i==0?0:i==1?-191:i==2?259:-246);
            float r=100+i*5;
            for(int n=0;n<4;n++)for(int j=0;j<96;j++){
                auto end=[i,x,y,r,n](float a){float u=r+6*n+14*cos(a*3+i)+8*sin(a*7);return CGPointMake(x+u*cos(a),y+u*sin(a)*.73);};
                CGPoint p=end(j*tau/96),q=end((j+1)*tau/96);pen(blue,2.29,.741);segment(p.x,p.y,q.x,q.y);
            }
        }
        auto crossing=[](float x,float y,float u,float v,unsigned ink){
            int steps=ceil(hypot(u-x,v-y)/19.);
            for(int j=0;j<steps;j++){
                float a=float(j)/steps,b=(j+.66f)/steps;
                pen(ink,3.5,.91);
                segment(x+a*(u-x),y+a*(v-y),x+b*(u-x),y+b*(v-y));
            }
            for(float t:{0.f,1.f}){
                pen(ink,4.1,.97);ellipse(x+t*(u-x),y+t*(v-y),7);
            }
        };
        crossing(-97,-58,-210,-133,blue);
        crossing(19,84,59,171,blue);
        crossing(106,-47,226,-179,red);
        label(@"West",-307,-310,63,@"Caveat-Regular",blue,1,-.076);
        label(@"South",71,420,68,@"Caveat-Regular",blue,1,-.059);
        label(@"East",342,-365,71,@"Caveat-Regular",red,1,-.088);
        label(@"Central",-191,130,64,@"Caveat-Regular",blue,1,-.053);
    }
    CGContextRestoreGState(c);
}
#ifndef HANDDRAWN_MARKS_ONLY
int main(){@autoreleasepool{
    // Process-local registration. The bundled OFL faces remain with the project.
    for(NSString *file in @[@"Caveat.ttf",@"OoohBaby-Regular.ttf"]){
        NSURL *url=[NSURL fileURLWithPath:[@"assets/inspection/pen" stringByAppendingPathComponent:file]];
        if(!CTFontManagerRegisterFontsForURL((__bridge CFURLRef)url,kCTFontManagerScopeProcess,nullptr))return 4;
    }
    if(![NSFont fontWithName:@"Caveat-Regular" size:86]||![NSFont fontWithName:@"OoohBaby-Regular" size:108])return 5;
    NSArray* titles=@[@"East Island",@"The front doors",@"The fourth dial",@"Room B",@"On the sill",@"Who goes where"];
    NSArray* english=@[@"EAST ISLAND",@"ENTRANCE",@"DIAL IV",@"THE FLOOR",@"THE REPORT",@"FROM CENTRAL ISLAND"];
    NSArray* questions=@[@"Find Temperance.",@"Who reached out first?",@"Why just this one?",@"What could I see from outside?",@"Where did he fall from?",@"One hour each way."];
    NSArray* lines=@[
        @[@"Ever since we came ashore",@"I’ve had the strangest feeling",@"I’ve met her before.",@"",@"She calls me Tower.",@"I call her the Lovers.",@"",@"First, where did Temperance",@"go last night?"],
        @[@"Four metres high. The handles",@"are exactly halfway up.",@"",@"I pressed down last night.",@"She put her hand on the",@"handle too.",@"",@"We tried both sides.",@"Neither would budge."],
        @[@"Eight dials, side by side.",@"Only the fourth still turns.",@"",@"The butler said the fourth",@"house is the only one left",@"on East Island.",@"",@"At 6.20 he brought us",@"back here."],
        @[@"Black absorbent panels.",@"Wipe marks on all four edges.",@"",@"A lamp set into the middle",@"of the bookcase. The floor",@"as black as the ceiling.",@"",@"I looked in last night.",@"I could swear it was empty."],
        @[@"We were back at the Octagon",@"by the time the doctor",@"examined the body.",@"",@"He wrote “a fall from height”.",@"Between 9.45 and 11 p.m.",@"",@"But this place only has",@"one floor."],
        @[@"We change at Central Island.",@"They assigned us to three",@"boats before we sailed.",@"",@"South — The World,",@"Wheel of Fortune,",@"The Devil, Judgement.",@"West — The Hanged Man, The Fool.",@"East — The Tower, The Lovers,",@"Temperance."]
    ];
    int W=3072,H=2048;
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    vector<unsigned char> pixels(W*H*4);
    for(int idx=0;idx<6;idx++){@autoreleasepool{
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            float u=float(x)/W,v=float(y)/H;
            float z=211.f+range(-8.4,8.4)+3*cos(.006*x+.001*y)*sin(.0111*y)+2.2*cos(1.9*x+.0027*y);
            z-=26*exp(-pow((u-.5)*70,2))+14*exp(-min(u,1-u)*96)+15*exp(-min(v,1-v)*42);
            z+=3.3*sin(.01711*x-.03*y)+1.4*cos(.216*y+sin(x*.002));
            int j=4*(x+y*W);pixels[j]=clamp(z+26.f,0.f,255.f);pixels[j+1]=z;pixels[j+2]=z-42;pixels[j+3]=255;
        }
        c=CGBitmapContextCreate(pixels.data(),W,H,8,4*W,cs,uint32_t(kCGImageAlphaPremultipliedLast)|uint32_t(kCGBitmapByteOrder32Big));
        CGContextTranslateCTM(c,0,H);CGContextScaleCTM(c,1,-1);CGContextSetLineCap(c,kCGLineCapRound);
        for(int j=0;j<21592;j++){
            float x=range(0,W),y=range(0,H);
            pen(rng()%2?0x764327:0xffffe6,range(.35,1.75),range(.042,.193));
            segment(x,y,x+range(-11,11),y+range(-12,12));
        }
        for(int k=0;k<=1;k++){
            int x=1536*k;
            pen(blue,2,.61);segment(155+x,278,1378+x,278);segment(155+x,1772,1378+x,1772);
            pen(blue,1,.56);segment(155+x,286,1378+x,286);
            label(k?@"NOTES   /   TOWER":@"EAST ISLAND",166+x,226,37,@"Baskerville-SemiBold",blue,0,0,6.2);
            label([NSString stringWithFormat:@"Nº  %02d",idx],1364+x,226,48,@"Baskerville-Italic",red,2);
            label([NSString stringWithFormat:@"%d",idx*2+1+k],768+x,1857,45,@"Baskerville-Italic",blue,1);
        }
        label(english[idx],767,424,46,@"Baskerville",red,1,0,4);
        draw(idx);
        label(questions[idx],767,1652,83,@"Caveat-Regular",red,1,-.021);
        label(titles[idx],1711,503,134,@"OoohBaby-Regular",blue,0,-.024);
        pen(red,3.1,.69);
        CGContextBeginPath(c);CGContextMoveToPoint(c,1707.,546.);
        CGContextAddCurveToPoint(c,1884.,539.,2164.,519.,2384.,529.);CGContextStrokePath(c);
        float y=idx==5?650:682;
        for(NSString *entry in lines[idx]){
            if([entry length]==0){y+=64.f;continue;}
            pen(blue,1.48,.124);segment(1706,y+29,2918,y+26);
            // Indent the long names under their route, not the next heading.
            const bool continuation=idx==5&&([entry hasPrefix:@"Wheel"]||[entry hasPrefix:@"The Devil"]||[entry hasPrefix:@"Temperance"]);
            label(entry,(continuation?2005:1715)+range(-6,7),y,96+range(-1.2,1.2),@"Caveat-Regular",blue,0,range(-.018,.004));
            y+=idx==5?121:139;
        }
        if(y>1835)return 6;
        CGImageRef cg=CGBitmapContextCreateImage(c);
        NSBitmapImageRep* rep=[[NSBitmapImageRep alloc]initWithCGImage:cg];
        NSData* png=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        NSString* dst=[NSString stringWithFormat:@"Unreal/RainMuseum/SourceArt/ArchiveSheet_%d.png",idx];
        if(![png writeToFile:dst atomically:YES])return 3;
        printf("Leaf %d · %lu bytes\n",idx,(unsigned long)png.length);fflush(stdout);
        CGImageRelease(cg);CGContextRelease(c);
    }}
    CGColorSpaceRelease(cs);
}}
#endif
