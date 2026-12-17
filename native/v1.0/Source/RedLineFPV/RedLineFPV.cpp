#include "RedLineFPV.h"
#include "RotorRadio.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Scalability.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Slate/SceneViewport.h"
#include <deque>

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, RedLineFPV, "RedLineFPV");

namespace RedLineFPV
{
    constexpr const TCHAR* Spots[] = { TEXT("detroit"), TEXT("tower"), TEXT("hotel"), TEXT("works"), TEXT("packard") };
    constexpr const TCHAR* Titles[] = { TEXT("MOTOR WORKS"), TEXT("SAMBRE STACK"), TEXT("MAR AZUL"), TEXT("SIERRA WORKS"), TEXT("PACKARD PLANT") };
    constexpr const TCHAR* QualityNames[] = {TEXT("LOW LATENCY"),TEXT("BALANCED"),TEXT("CINEMATIC")};
    constexpr const TCHAR* LightingNames[]={TEXT("Original"),TEXT("Midday"),TEXT("Late sun")};
    constexpr const TCHAR* Places[]={TEXT("DETROIT   /   USA"),TEXT("CHARLEROI   /   BELGIUM"),
        TEXT("IBIZA   /   SPAIN"),TEXT("MOUNTAIN WEST   /   USA"),TEXT("DETROIT   /   USGS LiDAR   /   APR 2017")};
    struct FSunStudy
    {
        int32 Look=0;
        FRotator SunRotation=FRotator::ZeroRotator;
        float SunLux=0,SunK=0,SunAngle=0,Haze=0,Fill=0;
        void Set(UWorld* World,int32 Preset)
        {
            TArray<AActor*> Actors;
            UGameplayStatics::GetAllActorsWithTag(World,FName(TEXT("RedLineFPVEnvironment")),Actors);
            USkyLightComponent* Sky=nullptr;
            for(auto* Actor:Actors)
            {
                if(auto* Sun=Actor->FindComponentByClass<UDirectionalLightComponent>())
                {
                    if(!Look)
                    {
                        SunRotation=Actor->GetActorRotation();
                        SunLux=Sun->Intensity;SunK=Sun->Temperature;SunAngle=Sun->LightSourceAngle;
                    }
                    FRotator Rotation=SunRotation;
                    if(Preset==1){Rotation.Pitch=-62.;Rotation.Yaw+=36.;}
                    if(Preset==2){Rotation.Pitch=-11.;Rotation.Yaw-=52.;}
                    Actor->SetActorRotation(Rotation);
                    Sun->SetIntensity(Preset==0?SunLux:(Preset==1?88000.f:23500.f));
                    Sun->SetTemperature(Preset==0?SunK:(Preset==1?5900.f:4220.f));
                    Sun->SetLightSourceAngle(Preset==0?SunAngle:(Preset==1?.61f:1.32f));
                }
                else if(auto* Fog=Actor->FindComponentByClass<UExponentialHeightFogComponent>())
                {
                    if(!Look) Haze=Fog->FogDensity;
                    Fog->SetFogDensity(Haze*(Preset==0?1.f:(Preset==1?.64f:1.28f)));
                }
                else if(auto* FoundSky=Actor->FindComponentByClass<USkyLightComponent>())Sky=FoundSky;
            }
            if(Sky)
            {
                if(!Look) Fill=Sky->Intensity;
                Sky->SetIntensity(Fill*(Preset==0?1.f:(Preset==1?.95f:1.38f)));
                Sky->RecaptureSky();
            }
            Look=Preset;
        }
        void Cycle(UWorld* World){Set(World,(Look+1)%3);}
    };
    int32 Detail=1;
    void ApplyDetail()
    {
        // Leave the editor's own viewport settings alone during PIE.
        if (GIsEditor) return;
        Scalability::FQualityLevels Q=Scalability::GetQualityLevels();
        Q.SetFromSingleQualityLevel(Detail+1);
        Q.TextureQuality=3;
        Q.ViewDistanceQuality=3;
        Q.ResolutionQuality=Detail==0?71.f:(Detail==1?83.f:100.f);
        Scalability::SetQualityLevels(Q);
    }
    constexpr const TCHAR* Builds[] = { TEXT("3.5\"  POCKET"), TEXT("5\"  BANDO THRASHER"), TEXT("7.5\"  LONG RANGE") };
    constexpr const TCHAR* Profiles[] = { TEXT("PRECISION"), TEXT("CINEMATIC"), TEXT("AGILE") };
    constexpr const TCHAR* Prompts[] = { TEXT("Throttle low, other sticks centered"),TEXT("Full throttle"),TEXT("Minimum throttle"),
        TEXT("Roll right"),TEXT("Roll left"),TEXT("Pitch forward"),TEXT("Pitch back"),TEXT("Yaw right"),TEXT("Yaw left"),
        TEXT("Throttle low, other sticks centered") };
    FVector Position(const rl::Vec3& V) { return FVector(-100.*V[2], 100.*V[0], 100.*V[1]); }
    FQuat Attitude(const rl::Flight& Sim)
    {
        const auto& Q = Sim.q;
        return FQuat(Q[2],-Q[0],-Q[1],Q[3]) * FQuat(FVector::RightVector,-Sim.tilt()*rl::DegreesToRadians);
    }
    struct FPad
    {
        FString Name;
        rl::Vec3 Point{};
        double Yaw=0, Deck=0;
    };
    template <size_t N> bool ReadValues(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, std::array<double,N>& Out)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
        if (!Obj->TryGetArrayField(Key,Values) || Values->Num()!=static_cast<int32>(N)) return false;
        for (int32 J=0; J<Values->Num(); ++J) if(!(*Values)[J]->TryGetNumber(Out[J])) return false;
        return true;
    }
}

struct FRedLineFPVState
{
    rl::Flight Sim, Marker;
    FRotorRadio Radio;
    RedLineFPV::FSunStudy Light;
    float FrameMs=0;
    int32 TestSun=0;
    bool bProof=false;
    bool bProofMenu=false;
    double ProofStarted=0;
    int32 ProofFrames=0;
    bool bRequested=false;
    std::vector<rl::Solid> Solids;
    std::deque<rl::Flight> Memory;
    TArray<RedLineFPV::FPad> Pads;
    int32 MapIndex=0, Pad=0;
    bool bPaused=true,bPlaying=false,bMarked=false,bReplay=false,bOverlay=true,bValid=false;
    bool bNeedsIdle=false;
    double TimeDebt=0, ReplayAt=0, ReplayRate=1, NextDetection=0;
    FString Notice;
    double Until=0;
    void Tell(const FString& Message)
    {
        Notice=Message;
        Until=FPlatformTime::Seconds()+3.3;
    }
    bool Load(const FString& MapName)
    {
        int32 Found=INDEX_NONE;
        for(int32 I=0;I<UE_ARRAY_COUNT(RedLineFPV::Spots);++I) if(MapName.Equals(RedLineFPV::Spots[I],ESearchCase::IgnoreCase)) Found=I;
        if (Found==INDEX_NONE) return false;
        MapIndex=Found;
        const FString File=FPaths::ProjectContentDir()/TEXT("FlightData")/(MapName.ToLower()+TEXT(".json"));
        FString Json;
        if(!FFileHelper::LoadFileToString(Json,*File)) return false;
        TSharedPtr<FJsonObject> Root;
        const auto Reader=TJsonReaderFactory<>::Create(Json);
        if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid())return false;
        const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
        if(!Root->TryGetArrayField(TEXT("launches"),Rows)) return false;
        for (const auto& Entry:*Rows)
        {
            const auto& Obj=Entry->AsObject();
            RedLineFPV::FPad P;
            if(!Obj || !Obj->TryGetStringField(TEXT("name"),P.Name) || !RedLineFPV::ReadValues(Obj,TEXT("point"),P.Point)
                || !Obj->TryGetNumberField(TEXT("yaw"),P.Yaw) || !Obj->TryGetNumberField(TEXT("deck"),P.Deck))return false;
            Pads.Add(P);
        }
        if(!Root->TryGetArrayField(TEXT("solids"),Rows))return false;
        Solids.reserve(Rows->Num());
        for (const auto& Entry:*Rows)
        {
            const auto& Obj=Entry->AsObject();
            rl::Solid S;
            if (!Obj || !Obj->TryGetNumberField(TEXT("x"),S.x)||!Obj->TryGetNumberField(TEXT("z"),S.z)
                ||!Obj->TryGetNumberField(TEXT("rx"),S.rx)||!Obj->TryGetNumberField(TEXT("rz"),S.rz)
                ||!Obj->TryGetNumberField(TEXT("y0"),S.y0)||!Obj->TryGetNumberField(TEXT("y1"),S.y1))return false;
            Obj->TryGetBoolField(TEXT("round"),S.round);
            S.oriented=Obj->HasField(TEXT("axes"));
            if (S.oriented && (!Obj->TryGetNumberField(TEXT("y"),S.y) || !RedLineFPV::ReadValues(Obj,TEXT("axes"),S.axes)
                || !RedLineFPV::ReadValues(Obj,TEXT("half"),S.half)))return false;
            Solids.push_back(S);
        }
        return !Pads.IsEmpty()&&!Solids.empty();
    }
    void Reset()
    {
        const auto& P=Pads[Pad];
        const auto Config=Sim.cfg;
        Sim.reset(Config,P.Point,P.Yaw,P.Deck);
        Memory.clear();Memory.push_back(Sim);
        TimeDebt=0; bMarked=bPlaying=bReplay=false; bPaused=true;
    }
    void Restore(const rl::Flight& Sample,bool bClear)
    {
        const bool God=Sim.cfg.god;
        Sim=Sample; Sim.setGod(God);
        if(bClear){Memory.clear();Memory.push_back(Sim);}
        bReplay=false;bPlaying=true;bPaused=false;TimeDebt=0;
    }
    bool CanStart()
    {
        if (Sim.cfg.usb && (!Radio.bReady || ((!bPlaying || bNeedsIdle) && Radio.Read().throttle>.10)))
        {
            Tell(Radio.bReady?TEXT("Lower throttle to continue"):TEXT("Connect the radio and calibrate with C"));
            return false;
        }
        bNeedsIdle=false;
        return true;
    }
    void Play()
    {
        if(Sim.crash){Tell(TEXT("Press G to recover or T to rewind"));return;}
        if(!CanStart())return;
        bPlaying=true; bPaused=false; bReplay=false; TimeDebt=0;
    }
    void Advance(double Delta, const rl::Sticks& Stick)
    {
        TimeDebt+=FMath::Clamp(Delta,0.,.08);
        while(TimeDebt>=rl::Tick)
        {
            Sim.step(Stick,Solids);TimeDebt-=rl::Tick;
            if(Sim.crash){bPaused=true;break;}
            if(Sim.steps%8==0)
            {
                Memory.push_back(Sim);
                if(Memory.size()>3601)Memory.pop_front();
            }
        }
    }
};

ARedLineFPVMode::ARedLineFPVMode()
{
    DefaultPawnClass=ARedLineFPVPilot::StaticClass();
    HUDClass=ARedLineFPVHUD::StaticClass();
}
ARedLineFPVPilot::ARedLineFPVPilot()
{
    PrimaryActorTick.bCanEverTick=true;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("PilotCamera"));
    SetRootComponent(Camera);
    Camera->bUsePawnControlRotation=false;
    Camera->bConstrainAspectRatio=false;
    Camera->SetFieldOfView(110.f);
    bUseControllerRotationYaw=false;
    bUseControllerRotationPitch=false;
    bUseControllerRotationRoll=false;
}
void ARedLineFPVPilot::BeginPlay()
{
    Super::BeginPlay();
    Pilot=MakeShared<FRedLineFPVState>();
    Pilot->bValid=Pilot->Load(UGameplayStatics::GetCurrentLevelName(this,true));
    if(Pilot->bValid)
    {
        Pilot->bProof=FParse::Param(FCommandLine::Get(),TEXT("RedLineProof")) && !GIsEditor;
        if(Pilot->bProof)
        {
            Pilot->ProofStarted=FPlatformTime::Seconds();
            RedLineFPV::Detail=2;
        }
        else Pilot->Radio.Poll();
        RedLineFPV::ApplyDetail();
        Pilot->Sim.cfg.usb=Pilot->Radio.bReady;
        Pilot->Reset();
        SetActorLocationAndRotation(RedLineFPV::Position(Pilot->Sim.pos),RedLineFPV::Attitude(Pilot->Sim));
        UE_LOG(LogTemp,Display,TEXT("RedLineFPV initialized with %d solids and %d launches"),static_cast<int32>(Pilot->Solids.size()),Pilot->Pads.Num());
    }
    else UE_LOG(LogTemp,Error,TEXT("RedLineFPV could not load flight geometry for the open level."));
}
void ARedLineFPVPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    Pilot.Reset();
    Super::EndPlay(Reason);
}

void ARedLineFPVPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if (!Pilot || !Pilot->bValid || !PC || !PC->IsLocalController())return;
    auto& S=*Pilot;
    auto& Config=S.Sim.cfg;
    S.FrameMs=S.FrameMs>0 ? FMath::Lerp(S.FrameMs,DeltaSeconds*1000.f,.045f):DeltaSeconds*1000.f;
    const auto Press=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    const auto Axis=[PC](const FKey& Up,const FKey& Down){return double(PC->IsInputKeyDown(Up))-double(PC->IsInputKeyDown(Down));};
    const double Now=FPlatformTime::Seconds();
    if(S.bProof)
    {
        // Render the actual flight camera on every launch pad. Never move a
        // player or grab screenshots unless explicitly launched in proof mode.
        ++S.ProofFrames;
        if(S.bRequested && !FScreenshotRequest::IsScreenshotRequested())
        {
            if(S.Pad+1>=S.Pads.Num() && !S.bProofMenu)
            {
                UE_LOG(LogTemp,Display,TEXT("RedLineFPV proof rendered for %d launches"),S.Pads.Num());
                FPlatformMisc::RequestExit(false);
                return;
            }
            const bool TestLight=S.MapIndex==4 && !S.Pad && S.TestSun<2 && (S.bProofMenu || S.TestSun>0);
            if(TestLight)
            {
                ++S.TestSun;
                S.bProofMenu=false;
                S.Light.Set(GetWorld(),S.TestSun);
            }
            else if(S.TestSun==2 && !S.Pad)S.Light.Set(GetWorld(),0);
            else if(S.bProofMenu) S.bProofMenu=false;
            else if(!S.Pad) S.bProofMenu=true;
            if(!S.bProofMenu && !TestLight)
            {
                ++S.Pad;
                S.Reset();
                SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
            }
            S.ProofFrames=0;
            S.ProofStarted=Now;
            S.bRequested=false;
        }
        else if(!S.bRequested && (S.bProofMenu?S.ProofFrames>6:
            (Now-S.ProofStarted>((S.Pad||S.TestSun)?4.:12.) && S.ProofFrames>(S.Pad?45:100))))
        {
            FString Name(RedLineFPV::Spots[S.MapIndex]);
            if(S.bProofMenu) Name+=TEXT("-menu");
            else if(S.Pad)Name+=FString::Printf(TEXT("-%d"),S.Pad+1);
            else if(S.TestSun)Name+=S.TestSun==1?TEXT("-midday"):TEXT("-late");
            FString Shot=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Screenshots"),Name+TEXT(".png"));
            UE_LOG(LogTemp,Display,TEXT("RedLineFPV %s capture, %d rendered frames in %.2f s"),*Name,S.ProofFrames,Now-S.ProofStarted);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Shot),false,false);
            S.bRequested=true;
        }
        return;
    }
    const bool Scan=Now>=S.NextDetection;
    if (S.Radio.Device!=INDEX_NONE || Scan)
    {
        if(Scan)S.NextDetection=Now+1;
        if (!S.Radio.Poll(Scan)&&Config.usb)
        {
            if(!S.bNeedsIdle)S.Tell(TEXT("USB disconnected. Check radio or press J for keyboard."));
            S.bNeedsIdle=true;
            S.bPaused=true; S.TimeDebt=0;
        }
    }
    // Application media focus can remain true as the viewport loses focus.
    // Stop WinMM input as well as keyboard input, including in PIE.
    auto* Client=GetWorld()->GetGameViewport();
    auto* View=Client ? Client->GetGameViewport() : nullptr;
    if((View && !View->HasFocus()) || (!View && !FApp::HasFocus()))
    {
        S.bPaused=true; S.bReplay=false; S.TimeDebt=0;
        return;
    }
    if(Press(EKeys::H))S.bOverlay=!S.bOverlay;
    if(S.Radio.Stage>=0)
    {
        if(Press(EKeys::C)) { S.Radio.Disconnect(); Config.usb=false; S.Reset(); }
        else if(Press(EKeys::Enter))
        {
            S.Radio.Capture();
            if(S.Radio.bReady){Config.usb=true;S.Reset();S.Tell(TEXT("USB radio calibrated"));}
        }
        return;
    }
    if(S.bReplay)
    {
        if(Press(EKeys::V)||Press(EKeys::SpaceBar))
        {
            S.bReplay=false;
            SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
            return;
        }
        else
        {
            if(Press(EKeys::Tab))S.ReplayRate=S.ReplayRate==1.?.5:(S.ReplayRate==.5?.25:1.);
            S.ReplayAt+=DeltaSeconds*60*S.ReplayRate;
            if(S.ReplayAt>=static_cast<double>(S.Memory.size()-1))S.ReplayAt=0;
            const auto I=static_cast<size_t>(S.ReplayAt);
            const auto& A=S.Memory[I]; const auto& B=S.Memory[I+1];
            const double Alpha=S.ReplayAt-I;
            SetActorLocationAndRotation(FMath::Lerp(RedLineFPV::Position(A.pos),RedLineFPV::Position(B.pos),Alpha),
                FQuat::Slerp(RedLineFPV::Attitude(A),RedLineFPV::Attitude(B),Alpha));
            return;
        }
    }
    else if(Press(EKeys::V)&&S.Memory.size()>2){S.bPaused=true;S.bReplay=true;S.ReplayAt=0;return;}

    if(Press(EKeys::G))
    {
        const bool Recover=S.Sim.crash!=0;
        if(Recover && !S.CanStart())return;
        S.Sim.setGod(!Config.god);
        if(Recover)S.Play();
        S.Tell(Config.god?TEXT("God mode on"):TEXT("God mode off"));
    }
    if(Press(EKeys::B)&&!S.bPaused){S.Marker=S.Sim;S.bMarked=true;S.Tell(TEXT("Marked   /   F to return"));}
    if(Press(EKeys::F)&&S.bMarked&&S.CanStart())S.Restore(S.Marker,true);
    if(Press(EKeys::T)&&S.Memory.size()>2&&S.CanStart())
    {
        S.Memory.resize(S.Memory.size()>180?S.Memory.size()-180:1);
        S.Restore(S.Memory.back(),false);
    }
    if(Press(EKeys::R)){S.Reset(); S.Play();}
    if(Press(EKeys::SpaceBar)||Press(EKeys::Enter))
    {
        if(S.bPaused)S.Play();
        else S.bPaused=true;
    }
    if(S.bPaused)
    {
        constexpr int32 Locations=UE_ARRAY_COUNT(RedLineFPV::Spots);
        const FKey MapKeys[Locations]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int32 I=0;I<Locations;++I)
        {
            if(!Press(MapKeys[I])||S.MapIndex==I)continue;
            const FString Path=FString(TEXT("/Game/Spots/"))+RedLineFPV::Spots[I];
            if(!FPackageName::DoesPackageExist(Path)){S.Tell(TEXT("This map still needs its editor import"));break;}
            UGameplayStatics::OpenLevel(this,FName(*Path));
            return;
        }
        if(Press(EKeys::Tab)){S.Pad=(S.Pad+1)%S.Pads.Num();S.Reset();}
        if(Press(EKeys::Y))S.Light.Cycle(GetWorld());
        if(Press(EKeys::L) && !GIsEditor)
        {
            RedLineFPV::Detail=(RedLineFPV::Detail+1)%3;
            RedLineFPV::ApplyDetail();
        }
        if(Press(EKeys::Q)){Config.frame=(Config.frame+1)%3;S.Reset();}
        if(Press(EKeys::P)){Config.profile=(Config.profile+1)%3;S.Reset();}
        if(Press(EKeys::K)){Config.classic=!Config.classic;S.Reset();}
        if(Press(EKeys::A)&&!Config.usb){Config.assist=!Config.assist;S.Reset();}
        if(Press(EKeys::J))
        {
            if(Config.usb||S.Radio.bReady){ Config.usb=!Config.usb; S.Reset(); }
            else S.Tell(TEXT("Connect a USB radio and press C to calibrate"));
        }
        if(Press(EKeys::C))
        {
            if(S.Radio.Device==INDEX_NONE)S.Tell(TEXT("Connect a Windows joystick with at least four axes"));
            else S.Radio.BeginCalibration();
        }
        if(Press(EKeys::Up))Config.tilt=FMath::Min(25.,Config.tilt+1);
        if(Press(EKeys::Down))Config.tilt=FMath::Max(-10.,Config.tilt-1);
        if(Press(EKeys::Left))Camera->SetFieldOfView(FMath::Max(80.f,Camera->FieldOfView-5.f));
        if(Press(EKeys::Right))Camera->SetFieldOfView(FMath::Min(135.f,Camera->FieldOfView+5.f));
    }
    else
    {
        if (Config.usb&&!S.Radio.bReady){S.bPaused=true;S.Tell(TEXT("Connect or calibrate the radio"));return;}
        const rl::Sticks Controls=Config.usb ? S.Radio.Read() :
            rl::Sticks{Axis(EKeys::Right,EKeys::Left),Axis(EKeys::Up,EKeys::Down),Axis(EKeys::D,EKeys::A),Axis(EKeys::W,EKeys::S)};
        S.Advance(DeltaSeconds,Controls);
    }
    SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
}

void ARedLineFPVHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas||!PlayerOwner||!GEngine)return;
    const auto* Pawn=Cast<ARedLineFPVPilot>(PlayerOwner->GetPawn());
    const auto* PilotData=Pawn?Pawn->GetPilotState():nullptr;
    if(!PilotData || (PilotData->bProof && !PilotData->bProofMenu))return;
    const auto& S=*PilotData;
    const float W=Canvas->ClipX, H=Canvas->ClipY;
    const float U=FMath::Min(W/1350.f,H/810.f);
    const FLinearColor Paper(.95f,.91f,.86f), Orange(1.f,.18f,.038f), Muted(.54f,.60f,.7f), Ink(.005f,.008f,.014f,.91f);
    auto Print=[this,U](const FString& Text,float X,float Y,float Scale,FLinearColor Color)
    {
        DrawText(Text,Color,X*U,Y*U,GEngine->GetMediumFont(),Scale*U,false);
    };
    if(!S.bValid)
    {
        DrawRect(Ink,20,20,840*U,100*U);
        Print(TEXT("RedLine FPV   /   Open a generated map in Content > Spots to fly."),50,55,1.3f,Orange);
        return;
    }
    const auto& F=S.Sim;
    const auto& C=F.cfg;
    const auto* Mode=C.usb?TEXT("USB ACRO"):(C.assist?TEXT("KEYS ASSIST"):TEXT("KEYS ACRO"));
    if(S.bPaused&&!S.bReplay)
    {
        const FLinearColor Rule(.105f,.119f,.143f,.86f),Chip(.05f,.059f,.078f,.92f),Deep(.003f,.005f,.009f,.97f);
        const auto Box=[this,U](float X,float Y,float Width,float Height,FLinearColor Tint)
        {
            DrawRect(Tint,X*U,Y*U,Width*U,Height*U);
        };
        const auto Key=[&](const TCHAR* K,float X,float Y,float Width)
        {
            Box(X,Y,Width,25,Chip);
            Print(K,X+7,Y+2,1.01f,Paper);
        };
        Box(32,29,526,752,Deep);
        Box(32,29,526,4,Orange);
        for(int32 I=0;I<3;++I)
        {
            DrawLine((61+I*11)*U,78*U,(70+I*11)*U,55*U,Orange,6*U);
        }
        Print(TEXT("RedLine FPV"),105,49,1.66f,Paper);
        Print(TEXT("BANDO  /  FREE FLIGHT"),347,56,1.02f,Muted);
        Box(61,94,465,1,Rule);
        Print(RedLineFPV::Titles[S.MapIndex],59,105,2.56f,Paper);
        Print(RedLineFPV::Places[S.MapIndex],62,157,1.04f,Orange);
        const float Right=W/U-240;
        Box(Right,29,208,42,Ink);
        Box(Right,29,3,42,Orange);
        Print(FString::Printf(TEXT("%.0f FPS    /    %.1f ms"),1000.f/FMath::Max(1.f,S.FrameMs),S.FrameMs),Right+19,40,1.09f,Paper);
        if(S.Radio.Stage>=0)
        {
            Print(TEXT("USB CALIBRATION    /    C to cancel"),78,196,1.2f,Muted);
            Print(RedLineFPV::Prompts[S.Radio.Stage],78,273,1.37f,Paper);
            Print(TEXT("Hold position and press Enter"),78,321,1.2f,Orange);
            Print(S.Radio.Status,78,365,1.f,Paper);
            for(int32 I=0;I<6;++I)
            {
                DrawRect(Muted,84*U,(430+30*I)*U,420*U,3*U);
                DrawRect(Orange,(290+float(S.Radio.Raw[I])*210)*U,(425+30*I)*U,8*U,13*U);
            }
        }
        else
        {
            const auto Option=[&](const TCHAR* K,const FString& Label,float X,float Y,float KW=26.f)
            {
                Key(K,X,Y,KW);
                Print(Label,X+KW+10,Y+1,1.08f,Paper);
            };
            const TCHAR* ShortNames[]={TEXT("Motor"),TEXT("Stack"),TEXT("Azul"),TEXT("Sierra"),TEXT("Packard")};
            for(int32 I=0;I<5;++I)
            {
                const float X=61+I*91.f;
                const bool Selected=S.MapIndex==I;
                Box(X,197,I==4?102:87,36,Selected?Orange:Chip);
                Print(FString::Printf(TEXT("%d  %s"),I+1,ShortNames[I]),X+8,205,1.05f,Selected?Deep:Paper);
            }
            Option(TEXT("Tab"),S.Pads[S.Pad].Name,61,249,46);
            Option(TEXT("Y"),RedLineFPV::LightingNames[S.Light.Look],324,249);
            Box(61,293,466,1,Rule);
            Print(FString::Printf(TEXT("%s    /    %.0f g"),RedLineFPV::Builds[C.frame],F.mass*1000),61,308,1.32f,Paper);
            Print(FString::Printf(TEXT("%s   /   %s   /   %s"),Mode,RedLineFPV::Profiles[C.profile],C.classic?TEXT("CLASSIC"):TEXT("ROTOR DRAG")),61,340,1.03f,Muted);
            Option(TEXT("Q"),TEXT("Change quad"),61,381);
            Option(TEXT("P"),TEXT("Rates"),324,381);
            Option(TEXT("C"),TEXT("Calibrate radio"),61,416);
            Option(TEXT("J"),TEXT("Radio / keys"),324,416);
            Option(TEXT("K"),TEXT("Flight physics"),61,451);
            Option(TEXT("A"),TEXT("Key assist"),324,451);
            Option(TEXT("Up / Dn"),FString::Printf(TEXT("Tilt   %.0f deg"),F.tilt()),61,486,76);
            Option(TEXT("Lt / Rt"),TEXT("FOV"),324,486,68);
            if(!GIsEditor)Option(TEXT("L"),FString(TEXT("Graphics     /    "))+RedLineFPV::QualityNames[RedLineFPV::Detail],61,521);
            Box(61,565,466,1,Rule);
            Print(TEXT("B   Mark       F   Return       T   Rewind       V   Replay"),61,581,1.08f,Paper);
            Print(FString::Printf(TEXT("R   Restart       G   God mode  %s       H   HUD"),C.god?TEXT("ON"):TEXT("OFF")),61,611,1.08f,Paper);
            Print(C.usb?TEXT("Lower throttle before takeoff"):TEXT("Arrows   Pitch / roll       W S   Lift       A D   Yaw"),61,648,1.06f,Muted);
            Box(61,692,466,59,Orange);
            Print(F.crash?TEXT("RECOVER IN PLACE"):(S.bPlaying?TEXT("RESUME FLIGHT"):TEXT("START FLIGHT")),84,704,1.62f,Deep);
            Box(431,705,76,33,Deep);
            Print(F.crash?TEXT("G"):TEXT("ENTER"),F.crash?462:442,711,1.08f,Paper);
        }
    }
    else if(S.bOverlay)
    {
        const auto& Show=S.bReplay ? S.Memory[static_cast<size_t>(S.ReplayAt)] : F;
        const double Speed=3.6*std::sqrt(Show.vel[0]*Show.vel[0]+Show.vel[1]*Show.vel[1]+Show.vel[2]*Show.vel[2]);
        DrawRect(Ink,34*U,32*U,441*U,78*U);
        Print(FString(RedLineFPV::Titles[S.MapIndex])+(C.god?TEXT("   /   GOD MODE"):TEXT("")),52,42,1.24f,Paper);
        Print(FString::Printf(TEXT("%.0f km/h     %.1f m     THR %.0f%%     %s"),Speed,Show.pos[1]-.18,Show.sticks.throttle*100,Mode),52,77,1.03f,Orange);
        if(S.bReplay)Print(FString::Printf(TEXT("REPLAY  %.2fx    /   Tab speed   V exit"),S.ReplayRate),52,130,1.2f,Paper);
        else DrawRect(Paper,W*.5f-2,H*.5f-2,4,4);
        for(int32 I=0;I<2;++I)
        {
            const float X=W*.5f+(I?62:-62)*U,Y=H-94*U;
            DrawRect(Ink,X-46*U,Y-46*U,92*U,92*U);
            DrawRect(Muted,X-46*U,Y,92*U,U);
            DrawRect(Muted,X,Y-46*U,U,92*U);
            const float DX=float(I?Show.sticks.roll:Show.sticks.yaw);
            const float DY=float(I?Show.sticks.pitch:2.*Show.sticks.throttle-1.);
            DrawRect(Orange,X+(DX*40-5)*U,Y-(DY*40+5)*U,10*U,10*U);
        }
    }
    if(S.Until>FPlatformTime::Seconds())
    {
        DrawRect(Ink,620*U,68*U,660*U,66*U);
        Print(S.Notice,641,86,1.26f,Paper);
    }
}
