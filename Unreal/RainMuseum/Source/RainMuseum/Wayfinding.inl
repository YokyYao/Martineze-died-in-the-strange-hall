// Small engraved marks. All contact prompts draw straight onto the view.
// Alpha artwork at 4x resolution keeps fine rings smooth on Retina and low-res windows.
namespace Wayfinding {
// Smooth, resolution-independent field stop. Clamp the outermost texels
// so a single pass covers both wide and standard displays.
static UTexture2D* Eyecup(){
    constexpr int N=512;
    TArray<FColor> pixels;
    pixels.SetNumUninitialized(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        const float u=2.f*(x+.5f)/N-1.f,v=2.f*(y+.5f)/N-1.f;
        const float r=FMath::Sqrt(u*u+v*v);
        const float a=.09f*RainWalk::fade((r-.31f)/.68f)+.231f*RainWalk::fade((r-.835f)/.151f)
                     +.679f*RainWalk::fade((r-.953f)/.036f);
        pixels[y*N+x]=FColor(255,255,255,uint8(FMath::Min(a,1.f)*255.f+.5f));
    }
    auto* tex=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(pixels.GetData()),pixels.Num()*sizeof(FColor)));
    if(tex){
        tex->NeverStream=true;tex->Filter=TF_Bilinear;
        tex->AddressX=TA_Clamp;tex->AddressY=TA_Clamp;
        tex->UpdateResource();
    }
    return tex;
}
static UTexture2D* Sheet(){
    constexpr int N=128,W=N*4,H=N*2;
    TArray<FColor> pixels;
    pixels.SetNumUninitialized(W*H);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        const float u=(x+.5f)/N,v=(y+.5f)/N;
        const float a=2*u-1.f,b=2*v-1.f;
        const float rho=FMath::Sqrt(a*a+b*b);
        const float r=FMath::Abs(rho-.737f);
        const float gap=FMath::Abs(a-.471f)+FMath::Abs(b+.568f);
        const float edge=RainWalk::fade((.055f-r)/.043f);
        const float cut=RainWalk::fade((gap-.116f)/.046f);
        auto put=[&](int i,float alpha){
            pixels[(i/4*N+y)*W+(i%4*N+x)]=FColor(255,255,255,uint8(RainWalk::sat(alpha)*255.f+.5f));
        };
        put(0,edge*cut);
        put(1,(.74f*FMath::Exp(-206*r*r)+.22f*FMath::Exp(-3*rho*rho))*cut);
        put(2,RainWalk::fade((.127f-gap)/.053f));
        put(3,RainWalk::fade((.64f-rho)/.21f));
        put(4,1.f-RainWalk::fade(rho));
        put(5,RainWalk::fade(u*1.28f));
        put(6,RainWalk::fade(v));
        put(7,RainWalk::fade((.8f-FMath::Abs(a)-FMath::Abs(b))/.19f));
    }
    auto* atlas=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(pixels.GetData()),pixels.Num()*4));
    if(atlas){
        atlas->SRGB=true;atlas->NeverStream=true;atlas->Filter=TF_Bilinear;
        atlas->UpdateResource();
    }
    return atlas;
}
}
void ARainHUD::Glyph(int Index,float X,float Y,float W,float H,FLinearColor Tint){
    if(Tint.A<.002f||W<=0||H<=0)return;
    if(!Marks)Marks=Wayfinding::Sheet();
    if(!Marks)return;
    DrawTexture(Marks,X,Y,W,H,(Index%4+.004f)*.25f,(Index/4+.004f)*.5f,.992f*.25f,.992f*.5f,Tint,EBlendMode::BLEND_Translucent);
}
void ARainHUD::Etch(const FString& Word,float X,float Y,float Scale,FLinearColor Color,float Align,float Width){
    if(Color.A<.005f||Word.IsEmpty())return;
    UFont* face=GEngine->GetMediumFont();float w,h;
    GetTextSize(Word,w,h,face,Scale);
    if(Width>0&&w>Width){Scale*=Width/w;GetTextSize(Word,w,h,face,Scale);}
    X=FMath::RoundToFloat(X-w*Align);Y=FMath::RoundToFloat(Y-.5f*h);
    float d=FMath::Max(.94f,.65f*Scale);
    auto shadow=FLinearColor(.0012,.0022,.0035,.58f*Color.A);
    DrawText(Word,shadow,X-d,Y,face,Scale);DrawText(Word,shadow,X+d,Y,face,Scale);
    DrawText(Word,shadow,X,Y-d,face,Scale);
    DrawText(Word,FLinearColor(.0012,.0022,.0035,.91f*Color.A),X,Y+d,face,Scale);
    DrawText(Word,Color,X,Y,face,Scale);
}
void ARainHUD::Keycap(const FString& Key,float X,float Y,float Radius,FLinearColor Tint,bool Chosen){
    const float a=Radius/.737f;
    Glyph(1,X-a,Y-a+.05f*Radius,2*a,2*a,FLinearColor(.001,.003,.003,.98f*Tint.A));
    FLinearColor rim=Tint;rim.A*=Chosen?.97f:.52f;
    Glyph(0,X-a,Y-a,2*a,2*a,rim);
    Glyph(2,X-a,Y-a,2*a,2*a,Chosen?FLinearColor(1.f,.681f,.256f,Tint.A):rim);
    Etch(Key,X,Y,Radius*.075f,Tint,.5f,1.39f*Radius);
}
void ARainHUD::ChoiceMark(int N,float X,float Y,float Scale,FLinearColor Color,bool Lit){
    if(Lit)Keycap(FString::FromInt(N),X,Y,14.6f*Scale,Color,true);
    else Etch(FString::FromInt(N),X,Y,1.066f*Scale,Color,.5f);
}
void ARainHUD::Pinpoint(float X,float Y,float Scale){
    const float r=5.f*Scale;
    Glyph(3,X-r,Y-r,r*2,r*2,FLinearColor(.01,.01,.01,.56f));
    Glyph(3,X-r*.62f,Y-r*.62f,r*1.24f,r*1.24f,FLinearColor(.971,.924,.79,.91f));
}
bool ARainHUD::PromptAt(const FVector& At,int Id,const FString& Action,bool Talk,FVector2D* Reserve){
    if(!Canvas||!PlayerOwner)return false;
    const float W=Canvas->SizeX,H=Canvas->SizeY,k=FMath::Min(W/1440.f,H/810.f);
    FVector2D p,above;
    if(!PlayerOwner->ProjectWorldLocationToScreen(At,p)||p.X<0||p.X>W||p.Y< -24*k||p.Y>H+62*k)return false;
    float w=0,h=0;
    const float scale=1.259f*k;
    GetTextSize(Action,w,h,GEngine->GetMediumFont(),scale);
    const float span=w+52.f*k;
    const float margin=42*k;
    // Shoulder clearance is derived from the perspective at the subject's depth.
    float space=Talk?145*k:53*k;
    if(Talk&&PlayerOwner->ProjectWorldLocationToScreen(At+FVector(0,0,42),above))
        space=FMath::Clamp(float(FMath::Abs(above.Y-p.Y)),94*k,258*k);
    if(Id==200&&Talk)space=FMath::Clamp(space*.68f,103.f*k,156.f*k);
    if(!Talk&&(Id==0||Id==104))space=156*k;
    else if(!Talk&&Id>0&&Id<=4)space=108*k;
    auto& motion=LastMarks[Talk?0:1];
    const double t=GetWorld()->GetTimeSeconds();
    const bool fresh=motion.Id!=Id||t-motion.Last>.103||t<motion.Last;
    if(fresh){
        motion.Id=Id;motion.Start=t;
        motion.Left=p.X>W*.67f;
    }
    if(!motion.Left&&p.X+space+span+margin>W)motion.Left=true;
    if(motion.Left&&p.X-space-span-margin<0)motion.Left=false;
    const bool left=motion.Left;
    const float sign=left?-1:1;
    float x=p.X+space*sign;
    x=FMath::Clamp(x,margin+(left?span:0.f),W-margin-(left?0.f:span));
    float y=FMath::Clamp(float(p.Y)+(Talk?6.f:23.f)*k,82*k,H-90*k);
    if(Reserve&&Reserve->X>=0&&FMath::Abs(Reserve->X-x)<span+67*k&&FMath::Abs(Reserve->Y-y)<67*k)
        y=FMath::Clamp(float(Reserve->Y)+(Reserve->Y>H*.55f?-72:72)*k,82*k,H-90*k);
    FVector2D target(x,y);
    if(fresh||FVector2D::Distance(target,motion.Point)>154*k)motion.Point=target;
    else motion.Point+=(target-motion.Point)*(1.-FMath::Exp(-38.*FMath::Max(.001,t-motion.Last)));
    motion.Last=t;
    const float f=RainWalk::fade(float(t-motion.Start+.032)/.206f);
    x=motion.Point.X;y=motion.Point.Y;
    if(Reserve)*Reserve=motion.Point;
    const FLinearColor text(.984f,.955f,.856f,f);
    Keycap(Talk?TEXT("T"):TEXT("E"),x,y,k*(15.5f+2.4f*f),text);
    Etch(Action,x+sign*k*(29+4*(1.f-f)),y,scale,text,left?1.f:0.f);
    return true;
}
