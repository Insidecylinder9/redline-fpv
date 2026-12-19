#pragma once
#include "OwnerWorkshop.h"
// Real-scale RedLine workshop. Include at global scope after FlightCore.h.
// Inputs are offsets in degrees, a magnification factor and the spin-up fraction.
#include "Camera/CameraComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

class FMenuHangar
{
    struct FPiece
    {
        TWeakObjectPtr<UStaticMeshComponent> Component;
        FVector Offset;
        double Phase, Direction;
        bool bContact=false;
    };

    TWeakObjectPtr<AActor> Host;
    TWeakObjectPtr<USceneCaptureComponent2D> Capture;
    TArray<FPiece> Moving;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Workshop;
    int32 SettledFrames=0;
    double WaitingSince=0.;
    bool bWaitingNotice=false;
    FIntPoint Requested{1280,800};
    int LoadedFrame=-1,LastShot=-2;
    bool bLoadedCamera=false,bVisible=false;
    bool bSweep=false;
    float Exposure=-10.2f,StudioGain=.20f;
    double LastTime=0.,IdleClock=0.,Turn=0.;
    float LastYaw=0.f,LastPitch=0.f,LastZoom=1.f;

    static FString Package(const FString& Name)
    {
        if(Name.StartsWith(TEXT("rlh4")))return FString(RLVisual::Directory)+Name+TEXT(".")+Name;
        return FString::Printf(TEXT("/Game/RedLineKit/Hangar/%s.%s"),*Name,*Name);
    }
    static FQuat Yaw(double Degrees)
    {
        return FQuat(FVector::UpVector,FMath::DegreesToRadians(Degrees));
    }

    // A view-lighting channel isolates even translucent propellers from the
    // flight sun. A second, independent primitive channel excludes flight geometry.
    void Softbox(FVector Position,FLinearColor Tint,float Lumens,float Width,float Height,bool bKey)
    {
        URectLightComponent* Light=NewObject<URectLightComponent>(Host.Get());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetupAttachment(Host->GetRootComponent());
        Light->SetRelativeLocationAndRotation(Position,(FVector(0,0,3)-Position).Rotation());
        Light->ViewLightingChannels.bViewChannel0=false;
        Light->ViewLightingChannels.bViewChannel1=true;
        Light->SetLightingChannels(false,true,false);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Lumens);
        Light->SetLightColor(Tint);
        Light->SetAttenuationRadius(bKey?76.f:67.f);
        Light->SetSourceWidth(Width);
        Light->SetSourceHeight(Height);
        Light->SetCastShadows(bKey);
        if(bKey)
        {
            Light->ContactShadowLength=1.25f;
            Light->ContactShadowLengthInWS=true;
            Light->SetShadowBias(.12f);
            Light->SetShadowSlopeBias(.21f);
        }
        Light->RegisterComponent();
    }

    void Piece(int Frame,const TCHAR* Group,const TCHAR* Surface,FVector Offset=FVector::ZeroVector,
               double Phase=0.,double Direction=0.)
    {
        const FString Id=FString::Printf(TEXT("rlh%d%s%s"),Frame,Group,Surface);
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Package(Id));
        if(!Model)
        {
            UE_LOG(LogTemp,Error,TEXT("Missing hangar component %s"),*Id);
            return;
        }
        auto* Mesh=NewObject<UStaticMeshComponent>(Host.Get());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetVisibleInSceneCaptureOnly(true);
        // Forward-lit translucent blades can use a dedicated overhead source.
        const bool bBlade=FCString::Strcmp(Surface,TEXT("prop"))==0 ||
                          FCString::Strcmp(Surface,TEXT("purple"))==0 ||
                          FCString::Strcmp(Surface,TEXT("smoke"))==0 ||
                          FCString::Strcmp(Surface,TEXT("clear"))==0;
        Mesh->SetLightingChannels(bBlade,true,false);
        Mesh->SetupAttachment(Host->GetRootComponent());
        // UE Interchange's mapping from the GLB is verified at import time.
        Mesh->SetRelativeLocationAndRotation(Offset,Yaw(90.+Phase));
        // The two label quads are symmetric about local X=0. Exchange the
        // printed faces so their UVs read left-to-right outside the pack.
        if(FCString::Strcmp(Surface,TEXT("label"))==0)
            Mesh->SetRelativeScale3D(FVector(-1.,1.,1.));
        Mesh->SetStaticMesh(Model);
        if(Frame==3 && (FCString::Strcmp(Surface,TEXT("bench"))==0 || FCString::Strcmp(Surface,TEXT("alloy"))==0)){
            const TCHAR* Finish=FCString::Strcmp(Surface,TEXT("bench"))==0?TEXT("M_RLH_mat"):TEXT("M_RLH_rubber");
            if(auto* Matte=LoadObject<UMaterialInterface>(nullptr,*Package(Finish)))Mesh->SetMaterial(0,Matte);
        }
        const TCHAR* Revised=nullptr;
        if(Frame==3){
            if(FCString::Strcmp(Surface,TEXT("bench"))==0)Revised=TEXT("mat");
            if(FCString::Strcmp(Surface,TEXT("alloy"))==0)Revised=TEXT("metal");
        }
        if(Frame==4 && (FCString::Strcmp(Surface,TEXT("foil"))==0 || FCString::Strcmp(Surface,TEXT("strap"))==0 || FCString::Strcmp(Surface,TEXT("purple"))==0))
            Revised=Surface;
        if(Revised){
            const FString Path3=FString::Printf(TEXT("/Game/RedLineKit/Meadow/Patina8fb5ada3c/M_Workshop%s.M_Workshop%s"),Revised,Revised);
            if(auto* Finish3=LoadObject<UMaterialInterface>(nullptr,*Path3))Mesh->SetMaterial(0,Finish3);
        }
        Mesh->RegisterComponent();
        Capture->ShowOnlyComponent(Mesh);
        if(Frame!=3)Moving.Add(FPiece{Mesh,Offset,Phase,Direction,FCString::Strcmp(Surface,TEXT("contact"))==0});
        else Workshop.Add(Mesh);
    }

    // On a cold driver cache a registered component can still lack a scene
    // proxy. Keep drawing the offscreen scene while the PSOs are prepared.
    // Check every part, including each of the four translucent rotors.
    void CheckParts(double Now)
    {
        if(SettledFrames>=3)return;
        int32 Jobs=0,NoProxy=0,Invalid=0;
        auto Inspect=[&](UStaticMeshComponent* Mesh)
        {
            if(!Mesh || !Mesh->IsRegistered() || !Mesh->GetStaticMesh()){++Invalid;return;}
            if(Mesh->IsPSOPrecaching() && Mesh->CheckPSOPrecachingAndBoostPriority())++Jobs;
            if(Mesh->GetSceneProxy()==nullptr)++NoProxy;
        };
        for(const auto& Item:Moving)Inspect(Item.Component.Get());
        for(const auto& Item:Workshop)Inspect(Item.Get());
        const int32 Expected=25+(LoadedFrame==4?1:0)+(bLoadedCamera?(LoadedFrame==4?6:4):0);
        if(Jobs || NoProxy || Invalid || Moving.Num()!=Expected || Workshop.Num()!=7)
        {
            SettledFrames=0;
            if(!bWaitingNotice)
            {
                bWaitingNotice=true;
                UE_LOG(LogTemp,Display,TEXT("Hangar waiting: PSOs=%d proxies=%d invalid=%d parts=%d studio=%d"),
                    Jobs,NoProxy,Invalid,Moving.Num(),Workshop.Num());
            }
            return;
        }
        if(++SettledFrames==3)
            UE_LOG(LogTemp,Display,TEXT("Hangar scene ready: %d parts, %d studio, %.3fs"),
                Moving.Num(),Workshop.Num(),Now-WaitingSince);
    }

    bool Start(UWorld* World)
    {
        Moving.Reset();
        Workshop.Reset();
        LoadedFrame=-1;
        bVisible=false;
        AActor* Stage=World->SpawnActor<AActor>();
        if(!Stage)return false;
        Host=Stage;
        auto* Root=NewObject<USceneComponent>(Stage);
        Stage->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->SetWorldLocation(FVector(0,0,62000));
        Root->RegisterComponent();
        auto* View=NewObject<USceneCaptureComponent2D>(Stage);
        Capture=View;
        View->SetupAttachment(Root);
        View->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        View->CaptureSource=SCS_FinalColorLDR;
        View->bCaptureEveryFrame=false;
        View->bCaptureOnMovement=false;
        View->bAlwaysPersistRenderingState=true;
        View->bOverride_CustomNearClippingPlane=true;
        View->CustomNearClippingPlane=.15f;
        View->ViewLightingChannels.bViewChannel0=false;
        View->ViewLightingChannels.bViewChannel1=true;
        auto* Target=NewObject<UTextureRenderTarget2D>(View);
        Target->ClearColor=FLinearColor::Black;
        Target->InitCustomFormat(Requested.X,Requested.Y,PF_B8G8R8A8,false);
        Target->UpdateResourceImmediate(true);
        View->TextureTarget=Target;
        // OnRegister copies the archetype's show flags. Apply studio isolation
        // afterwards or the level sky reflects in the lenses and lights the bench.
        View->RegisterComponent();
        View->ShowFlags.SetFog(false);
        View->ShowFlags.SetVolumetricFog(false);
        View->ShowFlags.SetAtmosphere(false);
        View->ShowFlags.SetSkyLighting(false);
        View->ShowFlags.SetReflectionEnvironment(false);
        View->ShowFlags.SetLumenGlobalIllumination(false);
        View->ShowFlags.SetLumenReflections(false);
        View->ShowFlags.SetMotionBlur(false);
        // Persistent history smooths contact noise and thin wires. The cut
        // flag below clears it on camera changes, resize and model swaps.
        View->ShowFlags.SetAntiAliasing(true);
        View->ShowFlags.SetTemporalAA(true);
        View->ShowFlags.SetAmbientCubemap(true);
        View->ShowFlags.SetAmbientOcclusion(true);
        View->ShowFlags.SetContactShadows(true);
        View->ShowFlags.SetDepthOfField(true);
        View->ShowFlags.SetScreenSpaceReflections(true);
        View->PostProcessBlendWeight=1.f;
        FPostProcessSettings& PP=View->PostProcessSettings;
        PP.bOverride_AutoExposureMethod=true;
        PP.AutoExposureMethod=AEM_Manual;
        PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        PP.AutoExposureApplyPhysicalCameraExposure=false;
        PP.bOverride_AutoExposureBias=true;
        const TCHAR* Args=FCommandLine::Get();
        if(!GIsEditor && FParse::Param(Args,TEXT("RedLineProof")) && FParse::Param(Args,TEXT("RedLineMenuV2")))
        {
            bSweep=FParse::Param(Args,TEXT("RedLineHangarSweep"));
            float Trial=Exposure;
            if(FParse::Value(Args,TEXT("RedLineHangarEV="),Trial))
                Exposure=FMath::Clamp(Trial,-16.f,-4.f);
            if(FParse::Value(Args,TEXT("RedLineHangarHDR="),Trial))
                StudioGain=FMath::Clamp(Trial,0.f,3.f);
        }
        PP.AutoExposureBias=Exposure;
        PP.bOverride_VignetteIntensity=true;
        PP.VignetteIntensity=.47f;
        PP.bOverride_BloomIntensity=true;
        PP.BloomIntensity=.045f;
        PP.bOverride_AmbientOcclusionIntensity=true;
        PP.AmbientOcclusionIntensity=.98f;
        PP.bOverride_AmbientOcclusionRadius=true;
        PP.AmbientOcclusionRadius=3.f;
        PP.bOverride_AmbientOcclusionRadiusInWS=true;
        PP.AmbientOcclusionRadiusInWS=true;
        PP.bOverride_DepthOfFieldFstop=true;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        PP.AmbientCubemap=LoadObject<UTextureCube>(nullptr,*Package(TEXT("rlstudio")));
        PP.bOverride_AmbientCubemapIntensity=true;
        // Legacy ambient passes add to pre-exposed scene colour without first
        // multiplying by View.PreExposure (AmbientCubemapComposite.usf).
        PP.AmbientCubemapIntensity=StudioGain;
        PP.bOverride_AmbientCubemapTint=true;
        PP.AmbientCubemapTint=FLinearColor(.70f,.81f,1.f);
        if(!PP.AmbientCubemap)UE_LOG(LogTemp,Error,TEXT("Missing workshop HDRI"));
        Softbox(FVector(31,26,37),FLinearColor(1.f,.898f,.79f),1000.f,31.f,27.f,true);
        Softbox(FVector(28,-27,14),FLinearColor(.69f,.80f,1.f),116.f,21.f,31.f,false);
        Softbox(FVector(-29,-12,21),FLinearColor(.71f,.85f,1.f),481.f,21.f,6.f,false);
        auto* BladeLight=NewObject<UPointLightComponent>(Stage);
        BladeLight->SetMobility(EComponentMobility::Movable);
        BladeLight->SetupAttachment(Root);
        BladeLight->SetRelativeLocation(FVector(4,-4,27));
        BladeLight->ViewLightingChannels.bViewChannel0=false;
        BladeLight->ViewLightingChannels.bViewChannel1=true;
        BladeLight->SetLightingChannels(true,false,false);
        BladeLight->SetIntensityUnits(ELightUnits::Lumens);
        BladeLight->SetIntensity(735.f);
        BladeLight->SetSourceRadius(5.f);
        BladeLight->SetAttenuationRadius(56.f);
        BladeLight->SetCastShadows(false);
        BladeLight->RegisterComponent();
        for(const TCHAR* Surface:{TEXT("alloy"),TEXT("bench"),TEXT("mat"),TEXT("neon"),TEXT("paint"),TEXT("rubber"),TEXT("tpu")})
            Piece(3,TEXT("studio"),Surface);
        return true;
    }

    void Assemble(int Frame,bool bWithCamera,double Corner)
    {
        for(auto& Item:Moving)
        {
            if(auto* Mesh=Item.Component.Get())
            {
                Capture->RemoveShowOnlyComponent(Mesh);
                Mesh->DestroyComponent();
            }
        }
        Moving.Reset();
        const bool bPersonal=Frame==4;
        if(bPersonal)Piece(Frame,TEXT("body"),TEXT("contact"));
        for(const TCHAR* Surface:{TEXT("alloy"),TEXT("carbon"),TEXT("foil"),bPersonal?TEXT("silver"):TEXT("label"),TEXT("optic"),TEXT("pcb"),
                                  TEXT("rubber"),TEXT("strap"),TEXT("tpu")})
            Piece(Frame,TEXT("body"),Surface);
        if(bWithCamera)
            for(const TCHAR* Surface:{TEXT("alloy"),TEXT("optic"),TEXT("rubber"),TEXT("tpu")})
                Piece(Frame,TEXT("action"),Surface);
        if(bWithCamera&&bPersonal){
            Piece(Frame,TEXT("action"),TEXT("clear"));
            Piece(Frame,TEXT("action"),TEXT("silver"));
        }
        for(int X:{-1,1})for(int Y:{-1,1})
        {
            const FVector Offset=bPersonal?FVector(RLVisual::ArmX*X,RLVisual::ArmY*Y,.778):FVector(Corner*X,Corner*Y,.82);
            const double Phase=13.+X*31.+Y*16.;
            Piece(Frame,TEXT("motor"),TEXT("alloy"),Offset);
            Piece(Frame,TEXT("motor"),TEXT("copper"),Offset);
            Piece(Frame,TEXT("bell"),TEXT("alloy"),Offset,Phase,X*Y);
            const TCHAR* Blade=bPersonal?(X<0 && Y>0?TEXT("purple"):TEXT("smoke")):TEXT("prop");
            Piece(Frame,X*Y>0?TEXT("left"):TEXT("right"),Blade,Offset,Phase,X*Y);
        }
        LoadedFrame=Frame;
        bLoadedCamera=bWithCamera;
        UE_LOG(LogTemp,Display,TEXT("Hangar model %d camera=%d parts=%d"),Frame,int(bWithCamera),Moving.Num());
    }

public:
    // Called by the proof scheduler, never during ordinary flight. Returning
    // false holds its still counter while Update continues to submit renders.
    bool Ready() const
    {
        if(bVisible && SettledFrames>=3)return true;
        if(WaitingSince>0. && FPlatformTime::Seconds()-WaitingSince>15.)
        {
            UE_LOG(LogTemp,Error,TEXT("Hangar proof stopped: scene proxies did not become ready in 15s"));
            FPlatformMisc::RequestExit(false);
        }
        return false;
    }

    void Update(UWorld* World,UCameraComponent* /*FlightCamera*/,const rl::Flight& Sim,float YawDegrees,
                float PitchDegrees,bool bShow,bool bDronePage,float Zoom=1.f,float Spin=0.f,int Proof=-1)
    {
        if(!bShow || !World)
        {
            if(bVisible && Host.IsValid())Host->GetRootComponent()->SetVisibility(false,true);
            bVisible=false;
            return;
        }
        if(!Host.IsValid() || !Capture.IsValid() || Host->GetWorld()!=World)
            if(!Start(World))return;
        const int Frame=FMath::Clamp(Sim.cfg.frame,0,2);
        const auto& D=rl::detail::Layouts[Frame];
        const double Corner=D.baseMM/FMath::Sqrt(800.);
        const bool bWithCamera=Frame>0 && (!Sim.ownerFrame() || Sim.cfg.cameraGrams>0);
        const bool bOwner=Sim.ownerFrame();
        const int DisplayFrame=bOwner?4:Frame;
        const bool bChange=DisplayFrame!=LoadedFrame || bWithCamera!=bLoadedCamera;
        if(bChange)Assemble(DisplayFrame,bWithCamera,Corner);
        if(!bVisible)Host->GetRootComponent()->SetVisibility(true,true);
        const double Time=FPlatformTime::Seconds();
        if(!bVisible || bChange)
        {
            WaitingSince=Time;
            SettledFrames=0;
            bWaitingNotice=false;
        }
        CheckParts(Time);
        const double Delta=bVisible?FMath::Clamp(Time-LastTime,0.,.06):0.;
        LastTime=Time;
        const bool bInput=!FMath::IsNearlyEqual(YawDegrees,LastYaw) ||
                          !FMath::IsNearlyEqual(PitchDegrees,LastPitch) || !FMath::IsNearlyEqual(Zoom,LastZoom);
        if(bInput || !bVisible)IdleClock=0.;
        IdleClock+=Delta;
        if(!bVisible)Turn=0.;
        if(Proof<0 && IdleClock>.85 && Spin<=0.f)
            Turn=FMath::Fmod(Turn+Delta*(bDronePage?5.:7.5),360.);
        LastYaw=YawDegrees;LastPitch=PitchDegrees;LastZoom=Zoom;
        const bool bCut=!bVisible || bChange || LastShot!=Proof || SettledFrames==1;
        LastShot=Proof;
        bVisible=true;
        auto* View=Capture.Get();
        const bool bBracket=bSweep && Proof>=0 && Proof<=5;
        View->PostProcessSettings.AutoExposureBias=bBracket?Exposure+2.f-float(Proof):Exposure;
        if(bBracket)Proof=1;
        auto* Target=View->TextureTarget.Get();
        bool bResized=Target->SizeX!=Requested.X || Target->SizeY!=Requested.Y;
        if(bResized)Target->ResizeTarget(Requested.X,Requested.Y);
        const double Aspect=double(Requested.X)/Requested.Y;
        const double Span=((bOwner?RLVisual::Diagonal:D.baseMM)+25.4*D.propInches)*.1;
        double Azimuth=Proof<0?(bOwner?-33.:32.)+Turn+YawDegrees:0.;
        double Elevation=Proof<0?FMath::Clamp(22.+PitchDegrees,5.,89.):22.;
        double Lift=0.;
        FVector Aim(0,0,(D.bodyHeightMM+8.+D.packHeightMM)*.048);
        if(bOwner&&bWithCamera)Aim.Z=(Proof==0 || Proof==8)?5.0:3.42;
        double Magnification=Proof<0?FMath::Clamp(double(Zoom),.65,2.5):1.;
        if(Proof==0)Elevation=3.;
        if(Proof==1)Azimuth=bOwner?-33.:32.;
        if(Proof==2)Elevation=89.99;
        if(Proof==3)
        {
            Elevation=80.;
            Lift=(D.bodyHeightMM+8.+FMath::Max(55.,D.packHeightMM))*.1+.8;
            if(bOwner&&bWithCamera)Lift=11.6;
            Aim.Z=Lift-2.25;
        }
        if(Proof==6)Azimuth=YawDegrees;
        if(Proof==7){Azimuth=18.;Elevation=25.;}
        if(Proof==8){Azimuth=90.;Elevation=7.;}
        if(Proof==9){Azimuth=157.;Elevation=34.;}
        if(Proof==10){Azimuth=-88.;Elevation=9.;}
        if(Proof==11){Azimuth=63.;Elevation=5.;}
        const FQuat Body=Yaw(Azimuth)*FRotator(0.,0.,Proof==3?180.:0.).Quaternion();
        const double Progress=FMath::Clamp(double(Spin),0.,1.);
        const double PropTurn=Progress*Progress*1280.;
        for(auto& Item:Moving)
        {
            if(auto* Mesh=Item.Component.Get()){
                if(Item.bContact)Mesh->SetVisibility(Proof!=3);
                Mesh->SetRelativeLocationAndRotation(Body.RotateVector(Item.Offset)+FVector(0,0,Lift),
                    Body*Yaw(90.+Item.Phase+Item.Direction*PropTurn));
            }
        }
        const double VScale=FMath::Sin(FMath::DegreesToRadians(Elevation));
        // Preserve a full rotor circle during the automatic revolution. Allow
        // user zoom to crop deliberately. Top and front shots are axis aligned.
        double Width=Span*FMath::Max(1.,Aspect*(VScale+.28*(1.-VScale)))*1.125/Magnification;
        if(bOwner)Width*=1.105;
        if(Proof==2 || Proof==3)Width=(2*Corner+2.54*D.propInches)*FMath::Max(1.,Aspect)*1.15;
        if(Proof==0)Width=(2*Corner+2.54*D.propInches)*FMath::Max(1.,Aspect*.42)*(bOwner?1.38:1.22);
        if(Proof==4)
        {
            Aim=bOwner?FVector(RLVisual::ArmX,-RLVisual::ArmY,2.03):FVector(Corner,-Corner,1.9);
            Elevation=25.;
            Width=D.bellMM*.425*FMath::Max(1.,Aspect*.75);
        }
        if(Proof==5)
        {
            Aim=FVector((D.bodyLengthMM*.437+12.)*.1,0,D.bodyHeightMM*.05+1.05);
            if(bOwner)Aim=FVector(6.65,0,2.85);
            Elevation=11.;
            Width=(bOwner?7.6:5.8)*FMath::Max(1.,Aspect*.68);
        }
        if(Proof==7){Aim=Body.RotateVector(FVector(5.9,0.,7.45));Width=9.55*FMath::Max(1.,Aspect);}
        if(Proof==9){Aim=Body.RotateVector(FVector(-3.7,0.,4.51));Width=13.8*FMath::Max(1.,Aspect);}
        if(Proof==10||Proof==11){Aim=Body.RotateVector(FVector(0.,0.,2.28)); Width=(Proof==10?5.42:7.48)*FMath::Max(1.,Aspect);}
        const double Fov=(Proof==4 || Proof==5 || Proof==7)?30.:(Proof>=10?21.:(bOwner?30.:36.));
        const double Distance=Width/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Fov)));
        const FVector Eye=Aim+FRotator(Elevation,0.,0.).Vector()*Distance;
        View->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
        View->FOVAngle=float(Fov);
        View->PostProcessSettings.DepthOfFieldFocalDistance=float(Distance);
        View->PostProcessSettings.DepthOfFieldFstop=(Proof==4 || Proof==5)?11.f:(Proof>=7?8.0f:4.6f);
        View->bCameraCutThisFrame=bCut || bResized;
        View->CaptureScene();
    }

    void Draw(UCanvas* Canvas,float X,float Y,float W,float H)
    {
        if(!Canvas || !bVisible || !Capture.IsValid() || W<2.f || H<2.f)return;
        const float Limit=LastShot>=0?2560.f:1536.f;
        const float Scale=FMath::Min(1.f,Limit/FMath::Max(W,H));
        Requested=FIntPoint(FMath::Max(8,FMath::RoundToInt(W*Scale)),FMath::Max(8,FMath::RoundToInt(H*Scale)));
        // Let the surrounding menu stay interactive while the new model is
        // prepared, instead of presenting a partially assembled aircraft.
        if(SettledFrames<3 && FPlatformTime::Seconds()-WaitingSince<15.)return;
        Canvas->K2_DrawTexture(Capture->TextureTarget.Get(),FVector2D(X,Y),FVector2D(W,H),FVector2D::ZeroVector,
                               FVector2D(1,1),FLinearColor::White,BLEND_Opaque);
    }
};
