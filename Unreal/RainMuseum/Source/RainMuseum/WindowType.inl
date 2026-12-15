namespace Archive {
static UTexture2D* Lettering(){
    const int32 W=1280,H=1472;
    TArray<uint8> data;
    TArray<uint8> bitmap;bitmap.SetNumUninitialized(W*H*4);
    FString path=FPaths::ProjectContentDir()/TEXT("Archive/Recall/inscriptions.type");
    if(!FFileHelper::LoadFileToArray(data,*path)||
       !FCompression::UncompressMemory(NAME_Zlib,bitmap.GetData(),bitmap.Num(),data.GetData(),data.Num()))return nullptr;
    auto* tex=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(bitmap.GetData(),bitmap.Num()));
    if(tex){tex->SRGB=true;tex->NeverStream=true;tex->Filter=TF_Bilinear;tex->UpdateResource();}
    return tex;
}
static void ChapterTitle(ARainHUD* hud,UTexture2D* tex,int line,float x,float y,float height,float opacity){
    if(!tex)return;
    // The same hand-set inscription has its own compact levels for smaller
    // monitors. Choose a source close to the final pixel density.
    float scale=height<119?0.5f:1.f;
    float v=scale==1?0:960.f;
    float w=(line==0?994.f:1240.f);
    hud->DrawTexture(tex,x-8.f*height/240.f,y-height*.5f,w*height/240.f,height,
                     0.f,(v+line*240.f*scale)/1472.f,w*scale/1280.f,240.f*scale/1472.f,
                     FLinearColor(1,1,1,opacity),EBlendMode::BLEND_Translucent);
}
}
