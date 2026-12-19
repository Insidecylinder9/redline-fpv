#pragma once
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Non-colliding, local ground cover. World space metres in the packed plant file.
namespace RedLineVerge {
inline void Install(UWorld* World, const FString& Site)
{
    const FString DataFile=FPaths::ProjectContentDir()/TEXT("FlightData")/(Site+TEXT(".verge"));
    TArray<uint8> Blob;
    if(!FFileHelper::LoadFileToArray(Blob,*DataFile))return;
    int32 Cursor=0;
    auto Take=[&](void* Address,int32 Length){
        if(Length<0||Length>Blob.Num()-Cursor)return false;
        FMemory::Memcpy(Address,Blob.GetData()+Cursor,Length);Cursor+=Length;return true;
    };
    FString Inventory;
    for(int32 Variant=0;Variant<7;++Variant){
        int32 Count=0;float Deck=0.f;
        if(!Take(&Count,4)||!Take(&Deck,4)||Count<=0||Count>350000)return;
        const FString Name=FString::Printf(TEXT("tuft%s%d"),*Site,Variant);
        char Folder[11]={};if(!Take(Folder,10))return;
        const FString Asset=FString(TEXT("/Game/RedLineKit/Meadow/Leaves"))+UTF8_TO_TCHAR(Folder)+TEXT("/")+Name+TEXT(".")+Name;
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
        if(!Mesh){UE_LOG(LogTemp,Error,TEXT("Missing vegetation asset %s"),*Asset);return;}
        TArray<FTransform> Plants; Plants.Reserve(Count);
        for(int32 Index=0;Index<Count;Index++){
            float F[5];
            if(!Take(F,sizeof(F)))return;
            const bool bSalt=Site==TEXT("corvid"),bPrairie=Site==TEXT("meridian");
            const float Seed=FMath::Sin(.082f*F[0]+.14f*F[1]);
            const float Breadth=bSalt?1.15f:(bPrairie?.96f:1.05f);
            const float Height=bSalt?(Variant<4?.69f:.86f):(bPrairie?(Variant<4?1.15f:1.08f):.96f);
            const float Sh=Height*(1.f+.15f*Seed);
            Plants.Emplace(FRotator(0.,90.+F[2],0.),FVector(-F[1]*100.,F[0]*100.,Deck*100.-.28),
                FVector(F[3]*Breadth,F[3]*(bSalt?.84f:1.f),F[4]*Sh));
        }
        auto* Owner=World->SpawnActor<AActor>();
        if(!Owner)return;
        Owner->Tags.Add(TEXT("RailVerge"));
        auto* Bush=NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
        Owner->SetRootComponent(Bush); Owner->AddInstanceComponent(Bush);
        Bush->SetMobility(EComponentMobility::Static);
        Bush->SetStaticMesh(Mesh);
        if(auto* Reeds=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RedLineKit/Meadow/Patina8fb5ada3c/M_Leaf3.M_Leaf3")))Bush->SetMaterial(0,Reeds);
        Bush->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bush->SetGenerateOverlapEvents(false);
        Bush->SetCanEverAffectNavigation(false);
        Bush->SetCastShadow(false);
        Bush->bAffectDistanceFieldLighting=false;
        Bush->bAffectDynamicIndirectLighting=false;
        Bush->SetCullDistances(4500,5150);
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineProof")) &&
           FParse::Param(FCommandLine::Get(),TEXT("RedLineLodPair"))){
            // The material uses PerInstanceRandom for lean and blade count.
            Bush->InstancingRandomSeed=45791+Variant*311;
            if(FParse::Param(FCommandLine::Get(),TEXT("RedLineLodHigh"))){
                Bush->SetCullDistances(7500,8400);
                auto* ProofLeaf=Bush->CreateDynamicMaterialInstance(0);
                if(!ProofLeaf)UE_LOG(LogTemp,Fatal,TEXT("No leaf material"));
                ProofLeaf->SetScalarParameterValue(TEXT("CP1NoFade"),1.f);
                if(ProofLeaf->K2_GetScalarParameterValue(TEXT("CP1NoFade"))<.99f)
                    UE_LOG(LogTemp,Fatal,TEXT("Missing CP1NoFade"));
            }
        }
        Bush->AddInstances(Plants,false,false,false);
        Bush->RegisterComponent();
        Inventory+=FString::Printf(TEXT("%s,%d\n"),*Name,Bush->GetInstanceCount());
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RedLineProof")))
        FFileHelper::SaveStringToFile(Inventory,*(FPaths::ProjectSavedDir()/TEXT("meadow.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
