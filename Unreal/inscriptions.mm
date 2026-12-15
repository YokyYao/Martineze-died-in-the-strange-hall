// Rasterise text at two optical sizes. The application never ships system fonts.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#include <zlib.h>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <vector>
#include <random>
using namespace std;
static constexpr int W=1280,H=1472;
int main(){@autoreleasepool{
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    vector<uint8_t> b(W*H*4);
    auto c=CGBitmapContextCreate(b.data(),W,H,8,W*4,space,uint32_t(kCGImageAlphaPremultipliedFirst)|uint32_t(kCGBitmapByteOrder32Little));
    auto titles=@[@"巨人馆",@"东岛卷终",@"调查暂停",@"第二扇窗"];
    for(float r:{1.f,.5f})for(int j=0;j<4;j++){
        int top=(r==1.f?0:960)+r*j*240;
        float pt=(j==0?217.f:203.f)*r;
        NSFont* type=[NSFont fontWithName:@"STSongti-SC-Bold" size:pt];
        if(!type)return 5;
        for(int k=0;k<(j==0?3:4);k++){
            auto s=[[NSAttributedString alloc] initWithString:[titles[j] substringWithRange:NSMakeRange(k,1)]
                                  attributes:@{NSFontAttributeName:type,NSForegroundColorAttributeName:[NSColor whiteColor]}];
            auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)s);
            auto rect=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
            float x=r*(121.f+k*(j==0?349.f:318.f));
            float y=H-top-123*r;
            CGContextSetTextPosition(c,x-CGRectGetMidX(rect),y-CGRectGetMidY(rect));
            CTLineDraw(line,c);CFRelease(line);
        }
    }
    CGContextFlush(c);
    std::mt19937 rng(431);
    // Dull gold leaf, very thin bright upper edges, cool lower bevel.
    for(int y=1;y<H-1;y++)for(int x=0;x<W;x++){
        int p=(y*W+x)*4;
        int a=b[p+3];if(!a)continue;
        float h=y<960?float(y%240)/240:float((y-960)%120)/120;
        float noise=float((int)(rng()%17)-8);
        float edge=(b[p+4*W+3]-b[p-4*W+3])*.14;
        double glow=18*cos(8.2*h-.14)+9*cos(.019*x+h*4.2)+edge+noise;
        b[p]=clamp(165.+glow*1.4,0.,255.);
        b[p+1]=clamp(212.+glow,0.,255.);
        b[p+2]=clamp(243.+glow*.66,0.,255.);
    }
    uLongf len=compressBound(b.size());vector<uint8_t> z(len);
    if(compress2(z.data(),&len,b.data(),b.size(),8)!=Z_OK)return 6;
    if(![[NSData dataWithBytes:z.data() length:len] writeToFile:@"Unreal/RainMuseum/Content/Archive/Recall/inscriptions.type" atomically:YES])return 7;
    CGContextRelease(c);CGColorSpaceRelease(space);
    printf("%lu bytes of lettering\n",len);
}}
