// Included inside FHelmHand. Only the dry-land uniform owns the leg data.
// The captain's grip, the inside joinery and the exterior leaf all sample
// this one shot clock. The helmsman's wheel state cannot turn him here.
private:
    static constexpr int32 Legs=8,Total=JCount+Legs,Stride=1+Total*7;
    int32 Planted[Legs]={};
    int32 ReleaseIndex=INDEX_NONE;
    TArray<float> Take;
    void LoadCaller(USkeletalMesh* Model){
        static constexpr const TCHAR* Labels[]={
            TEXT("HipL"),TEXT("KneeL"),TEXT("BootL"),TEXT("ToeL"),
            TEXT("HipR"),TEXT("KneeR"),TEXT("BootR"),TEXT("ToeR")
        };
        const auto& Ref=Model->GetRefSkeleton();
        for(int32 i=0;i<Legs;i++){
            Planted[i]=Ref.FindBoneIndex(FName(Labels[i]));
            if(Planted[i]<0)return;
        }
        const auto& Targets=Model->GetMorphTargets();
        for(int32 n=0;n<Targets.Num();n++){
            if(Targets[n]&&Targets[n]->GetName().EndsWith(TEXT("Release")))ReleaseIndex=n;
        }
        TArray<uint8> Bytes;
        constexpr int32 Count=361;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Archive/Recall/pier-call.keys")))||
           Bytes.Num()!=24+Count*Stride*4||FMemory::Memcmp(Bytes.GetData(),"FERR",4)!=0)return;
        uint32 Meta[3];FMemory::Memcpy(Meta,Bytes.GetData()+4,sizeof(Meta));
        if(Meta[0]!=Total||Meta[1]!=Count||Meta[2]!=60)return;
        Take.SetNumUninitialized(Count*Stride);
        FMemory::Memcpy(Take.GetData(),Bytes.GetData()+24,Count*Stride*4);
        for(float sample:Take)if(!FMath::IsFinite(sample)){Take.Reset();return;}
        UE_LOG(LogTemp,Display,TEXT("PIER ACTOR READY %d joints, %d samples"),Total,Count);
    }
public:
    bool OnQuay()const{return !Take.IsEmpty()&&ActorMesh.IsValid();}
    UPoseableMeshComponent* Uniform()const{return OnQuay()?ActorMesh.Get():nullptr;}
    double CallFromQuay(const FVector& Atrium,float Secs,const FRainArticulation& Voice){
        auto* Body=ActorMesh.Get();
        if(!OnQuay()||Reference.Num()!=Body->BoneSpaceTransforms.Num())return 0.;
        auto* Model=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
        if(!Model)return 0.;
        if(!Body->IsVisible()){
            Body->SetWorldLocationAndRotation(Atrium+FVector(1550.,0.,106.8),FQuat::Identity);
            Body->SetVisibility(true);
        }
        const double Phase=FMath::Clamp((double(Secs)+.5)*60.,0.,360.);
        const int32 Key=FMath::Min(359,FMath::FloorToInt(Phase));
        const float* First=Take.GetData()+Key*Stride;
        const float* Last=First+Stride;
        const double Part=Phase-Key;
        TArray<FTransform,TInlineAllocator<32>> Rig(Reference);
        for(int32 j=0;j<Total;++j){
            const int32 k=j<JCount?Joint[j]:Planted[j-JCount];
            const auto* f=First+1+7*j;
            const auto* g=Last+1+7*j;
            auto& Xf=Rig[k];
            auto q=FQuat::Slerp(FQuat(f[3],f[4],f[5],f[6]),FQuat(g[3],g[4],g[5],g[6]),Part);
            Xf.SetLocation(FMath::Lerp(FVector(f[0],f[1],f[2]),FVector(g[0],g[1],g[2]),Part));
            Xf.SetRotation((q*Xf.GetRotation()).GetNormalized());
        }
        const auto& Ref=Model->GetRefSkeleton();
        for(int32 k=0;k<Rig.Num();++k){
            const int32 parent=Ref.GetParentIndex(k);
            auto& Bone=Body->BoneSpaceTransforms[k];
            Bone=parent<0?Rig[k]:Rig[k].GetRelativeTransform(Rig[parent]);
            Bone.NormalizeRotation();
        }
        // The calling voice belongs to the entrance. No steering pose is run.
        Expression(Body,Model,Voice,Secs+6.1,34,Secs+2.604,1.,Shut(Secs,3.19));
        const auto& Targets=Model->GetMorphTargets();
        if(Targets.IsValidIndex(ReleaseIndex)){
            // Stay on the brass pull for the whole line. Open before withdrawing.
            const float openFingers=float(Ease(4.253,4.408,Secs));
            Body->MorphTargetWeights[ReleaseIndex]=openFingers;
            if(openFingers>.001f)Body->ActiveMorphTargets.Add(Targets[ReleaseIndex],ReleaseIndex);
        }
        Body->MarkRefreshTransformDirty();
        return FMath::Lerp(double(*First),double(*Last),Part);
    }
