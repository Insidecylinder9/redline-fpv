#include "RedLineFPV.h"
#include "RotorRadio.h"
#include "FlightAudio.h"
#include "PracticeZone.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/ConfigCacheIni.h"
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
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Slate/SceneViewport.h"
#include <deque>

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, RedLineFPV, "RedLineFPV");

namespace RedLineFPV
{
    constexpr const TCHAR* Site=TEXT("grigny");
    constexpr const TCHAR* SiteTitle=TEXT("LA ROTONDE");
    constexpr const TCHAR* QualityNames[] = {TEXT("LOW LATENCY"),TEXT("BALANCED"),TEXT("CINEMATIC")};
    constexpr const TCHAR* LightingNames[]={TEXT("Original"),TEXT("Midday"),TEXT("Late sun")};
    constexpr const TCHAR* SiteCaption=TEXT("BADAN DEPOT    /    GRIGNY, FRANCE");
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
    constexpr const TCHAR* BlurNames[]={TEXT("OFF"),TEXT("LIGHT"),TEXT("CINEMATIC")};
    constexpr const TCHAR* Models[]={TEXT("V5   LOADED"),TEXT("V4.1"),TEXT("V1   ROTOR DRAG"),TEXT("V4   CLASSIC"),TEXT("BLENDED")};
    constexpr const TCHAR* FlightKey=TEXT("RedLineFPV.Flight501");
    int32 Detail=0;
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
    constexpr const TCHAR* Profiles[] = { TEXT("PRECISION"), TEXT("CINEMATIC"), TEXT("AGILE"), TEXT("HANGAR"), TEXT("PLANTED") };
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
    rl::audio::EngineSound Sound;
    int32 Volume=2;
    float Gain() const {return Volume==0?0.f:Volume==1?.31f:Volume==2?.64f:.92f;}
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
    int32 Pad=0;
    bool bPaused=true,bPlaying=false,bMarked=false,bReplay=false,bOverlay=true,bValid=false;
    bool bNeedsIdle=false, bExitPrompt=false, bKeyboardSelected=false;
    float ViewAngle=110.f;
    int32 Blur=1;
    bool bCut=true;
    static constexpr double Grace=3.;
    double OutsideTime=0.;
    rl::Vec3 SafePoint{};
    void Configure()
    {
        int32 Model=0, Rates=2, TiltOffset=10;
        if(!bProof && GConfig)
        {
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Volume"),Volume,GGameUserSettingsIni);
            Volume=FMath::Clamp(Volume,0,3);
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Model"),Model,GGameUserSettingsIni);
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Rates"),Rates,GGameUserSettingsIni);
            GConfig->GetBool(RedLineFPV::FlightKey,TEXT("Sag"),Sim.cfg.sag,GGameUserSettingsIni);
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Blur"),Blur,GGameUserSettingsIni);
            GConfig->GetFloat(RedLineFPV::FlightKey,TEXT("FOV"),ViewAngle,GGameUserSettingsIni);
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("TiltOffset"),TiltOffset,GGameUserSettingsIni);
            if(!GIsEditor)
                GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Graphics"),RedLineFPV::Detail,GGameUserSettingsIni);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineNoBlur")))Blur=0;
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineFilmBlur")))Blur=2;
        Blur=FMath::Clamp(Blur,0,2);
        Sim.cfg.tilt=FMath::Clamp(TiltOffset,-10,25);
        RedLineFPV::Detail=FMath::Clamp(RedLineFPV::Detail,0,2);
        ViewAngle=FMath::IsFinite(ViewAngle)?FMath::Clamp(ViewAngle,80.f,135.f):110.f;
        Sim.cfg.profile=Rates>=0 && Rates<5 ? Rates : 2;
        ApplyModel(Model>=0 && Model<5 ? Model : 0);
    }
    int32 ModelIndex() const { return Sim.cfg.planted?0:Sim.cfg.refined?1:Sim.cfg.classic?3:Sim.cfg.blended?4:2; }
    void SavePractice() const
    {
        if(bProof || !GConfig || GIsEditor)return;
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Volume"),Volume,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Model"),ModelIndex(),GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Rates"),Sim.cfg.profile,GGameUserSettingsIni);
        GConfig->SetBool(RedLineFPV::FlightKey,TEXT("Sag"),Sim.cfg.sag,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Blur"),Blur,GGameUserSettingsIni);
        GConfig->SetFloat(RedLineFPV::FlightKey,TEXT("FOV"),ViewAngle,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("TiltOffset"),static_cast<int32>(Sim.cfg.tilt),GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Graphics"),RedLineFPV::Detail,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    void ApplyModel(int32 Index)
    {
        Sim.cfg.planted=Index==0;
        Sim.cfg.refined=Index==0 || Index==1;
        Sim.cfg.classic=Index==3;
        Sim.cfg.blended=Index==4;
        Sim.wake=Sim.cushion=0.;
        Sim.voltageFraction=1.;
    }
    void SetModel(int32 Index)
    {
        ApplyModel(Index);
        SavePractice();
    }
    void CameraSettings(UCameraComponent& Cam,bool bEnabled) const
    {
        auto& PP=Cam.PostProcessSettings;
        PP.bOverride_MotionBlurAmount=true;
        PP.bOverride_MotionBlurMax=true;
        PP.bOverride_MotionBlurTargetFPS=true;
        PP.MotionBlurTargetFPS=60;
        // The engine scales per-pixel velocity by elapsed time. Keep the
        // shutter short for gap work, and cap streaks as a % of view width.
        PP.MotionBlurAmount=bEnabled && Blur ? (Blur==1?.24f:.48f):0.f;
        PP.MotionBlurMax=bEnabled && Blur ? (Blur==1?.80f:1.90f):0.f;
    }
    struct FControl
    {
        FKey Action;
        float X,Y,W,H;
        bool Over(float A,float B) const { return A>=X&&A<X+W&&B>=Y&&B<Y+H; }
    };
    mutable TArray<FControl> Controls;
    int32 MenuTick=0;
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
        if (!MapName.Equals(RedLineFPV::Site,ESearchCase::IgnoreCase)) return false;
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
        TArray<uint8> Data;
        const FString MeshFile=FPaths::ProjectContentDir()/TEXT("FlightData")/(MapName.ToLower()+TEXT(".tri"));
        if(!FFileHelper::LoadFileToArray(Data,*MeshFile)||Data.IsEmpty()||Data.Num()%36!=0)return false;
        if(!rl::loadScan(reinterpret_cast<const float*>(Data.GetData()),Data.Num()/sizeof(float)))return false;
        UE_LOG(LogTemp,Display,TEXT("Level collision loaded %d faces"),Data.Num()/36);
        return !Pads.IsEmpty();
    }
    void Reset()
    {
        const auto& P=Pads[Pad];
        const auto Config=Sim.cfg;
        Sim.reset(Config,P.Point,P.Yaw,P.Deck);
        Memory.clear();Memory.push_back(Sim);
        TimeDebt=0; bMarked=bPlaying=bReplay=false; bPaused=true;
        OutsideTime=0.; SafePoint=Sim.pos; bCut=true;
    }
    void Restore(const rl::Flight& Sample,bool bClear)
    {
        const auto Current=Sim.cfg;
        Sim=Sample; Sim.cfg=Current; Sim.setGod(Current.god);
        OutsideTime=0.; bCut=true;
        if(!rl::practiceZone(Sim.pos).warning)SafePoint=Sim.pos;
        if(bClear){Memory.clear();Memory.push_back(Sim);}
        bReplay=false;bPlaying=true;bPaused=false;TimeDebt=0;
    }
    bool ZoneStep()
    {
        rl::limitAltitude(Sim.pos,Sim.vel);
        const rl::ZoneStatus Zone=rl::practiceZone(Sim.pos,Sim.vel);
        if(!Zone.warning && !Sim.crash && Sim.steps%8==0)SafePoint=Sim.pos;
        OutsideTime=Zone.outside?OutsideTime+rl::Tick:0.;
        if(!Zone.hard && OutsideTime+1e-8<Grace)return false;
        // Return to a point already flown. Do not replay outward velocity,
        // bounce off an invisible wall, or change the chosen launch pad.
        const auto Steps=Sim.steps;
        const int Hits=Sim.impacts;
        const auto Config=Sim.cfg;
        Sim.reset(Config,SafePoint,std::atan2(SafePoint[0],SafePoint[2]),SafePoint[1]-Sim.radius-.015);
        Sim.pos=SafePoint;
        Sim.motors.fill(Sim.hoverSpeed);
        Sim.input.throttle=Sim.keys.throttle=Sim.sticks.throttle=Sim.hover;
        Sim.steps=Steps;Sim.impacts=Hits;
        OutsideTime=TimeDebt=0.; bCut=true;
        Tell(TEXT("Back inside the practice area"));
        return true;
    }
    bool NeedsLowThrottle() const
    {
        return Sim.cfg.usb && Radio.bReady && (!bPlaying || bNeedsIdle) && Radio.Read().throttle>.10;
    }
    bool CanStart()
    {
        if (Sim.cfg.usb && (!Radio.bReady || NeedsLowThrottle()))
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
            if(ZoneStep()){Memory.push_back(Sim);if(Memory.size()>3601)Memory.pop_front();break;}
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
        Pilot->bProofMenu=Pilot->bProof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineMenuTest"));
        if(Pilot->bProof)
        {
            Pilot->ProofStarted=FPlatformTime::Seconds();
            if(!Pilot->bProofMenu)RedLineFPV::Detail=2;
        }
        else Pilot->Radio.Poll();
        Pilot->Configure();
        RedLineFPV::ApplyDetail();
        Camera->SetFieldOfView(Pilot->ViewAngle);
        Pilot->CameraSettings(*Camera,false);
        Pilot->Sim.cfg.usb=Pilot->Radio.bReady;
        Pilot->Reset();
        if(!Pilot->bProof || Pilot->bProofMenu)Pilot->Light.Set(GetWorld(),1);
        if(!Pilot->bProof)Pilot->Sound.Start(this,FlightSpeaker,FlightWave);
        SetActorLocationAndRotation(RedLineFPV::Position(Pilot->Sim.pos),RedLineFPV::Attitude(Pilot->Sim));
        UE_LOG(LogTemp,Display,TEXT("RedLineFPV initialized with %d solids and %d launches"),static_cast<int32>(Pilot->Solids.size()),Pilot->Pads.Num());
    }
    else UE_LOG(LogTemp,Error,TEXT("RedLineFPV could not load flight geometry for the open level."));
}
void ARedLineFPVPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Pilot)Pilot->Sound.Stop(FlightSpeaker.Get());
    Pilot.Reset();
    Super::EndPlay(Reason);
}

void ARedLineFPVPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if (!Pilot || !Pilot->bValid || !PC || !PC->IsLocalController())return;
    auto& S=*Pilot;
    if(!S.bProof)
    {
        const bool ReplaySound=S.bReplay && !S.Memory.empty();
        const auto& Playing=ReplaySound ? S.Memory[static_cast<size_t>(FMath::Clamp(S.ReplayAt,0.,double(S.Memory.size()-1)))] : S.Sim;
        S.Sound.Update(Playing, ReplaySound || (!S.bPaused && !S.Sim.crash), S.Gain());
    }
    auto& Config=S.Sim.cfg;
    if(S.bCut && PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    S.CameraSettings(*Camera,!S.bCut && ((!S.bPaused||S.bReplay)||(S.bProof&&!S.bProofMenu)));
    S.bCut=false;
    S.FrameMs=S.FrameMs>0 ? FMath::Lerp(S.FrameMs,DeltaSeconds*1000.f,.045f):DeltaSeconds*1000.f;
    FKey Activated;
    const auto Press=[&](const FKey& Key){return Activated==Key||(!S.bProof&&PC->WasInputKeyJustPressed(Key));};
    const auto Axis=[PC](const FKey& Up,const FKey& Down){return double(PC->IsInputKeyDown(Up))-double(PC->IsInputKeyDown(Down));};
    const double Now=FPlatformTime::Seconds();
    if(S.bProof&&!S.bProofMenu)
    {
        static TArray<FString> Rows;
        static int32 Frame=0, Warm=150;
        if(Rows.IsEmpty())
        {
            if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("poses.csv")))||Rows.Num()<1)
            {
                UE_LOG(LogTemp,Fatal,TEXT("Missing camera trace"));
            }
            Camera->SetFieldOfView(110.f);
            UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels)
            {
                const FString File=FPaths::ProjectSavedDir()/TEXT("Frames")/FString::Printf(TEXT("%04d.bgra"),Frame);
                if(W!=1920||H!=1080||!FFileHelper::SaveArrayToFile(
                    TArrayView<const uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)),*File))
                {
                    UE_LOG(LogTemp,Fatal,TEXT("Cannot write camera frame %d at %d x %d"),Frame,W,H);
                }
                ++Frame;
                if(Frame<Rows.Num() && Rows[Frame].Left(1)!=Rows[Frame-1].Left(1))Warm=68;
            });
        }
        if(Frame==Rows.Num())
        {
            UE_LOG(LogTemp,Display,TEXT("RedLine FPV reel complete %d"),Frame);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(FScreenshotRequest::IsScreenshotRequested()) return;
        TArray<FString> Fields;
        Rows[Frame].ParseIntoArray(Fields,TEXT(","),false);
        auto V=[&](int32 N){return FCString::Atod(*Fields[N]);};
        SetActorLocationAndRotation(FVector(V(1),V(2),V(3)),FQuat(V(4),V(5),V(6),V(7)));
        if(Warm>0) {--Warm;return;}
        if(Frame==0)UE_LOG(LogTemp,Display,TEXT("Practice capture blur %d strength %.3f limit %.3f"),S.Blur,Camera->PostProcessSettings.MotionBlurAmount,Camera->PostProcessSettings.MotionBlurMax);
        FScreenshotRequest::RequestScreenshot(false);
        return;
    }
    // Isolated offscreen UI regression. Only the explicit Pocket test polls the joystick. Never
    // inject OS input in this test. Normal proof captures do not enter this path.
    if(S.bProofMenu)
    {
        const int32 Test=S.MenuTick++;
        if(Test==1 && (S.Pads.Num()!=8 || S.Pad!=0 || S.Pads[0].Name!=TEXT("Traverse")))
            UE_LOG(LogTemp,Fatal,TEXT("Unexpected Grigny launches"));
        if(Test==0 && !UGameViewportClient::OnScreenshotCaptured().IsBound())
        {
            IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("MenuTest")),true);
            UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 Width,int32 Height,const TArray<FColor>& Pixels)
            {
                static int32 Index=0;
                const FString File=FPaths::ProjectSavedDir()/TEXT("MenuTest")/FString::Printf(TEXT("%02d.bgra"),Index++);
                if(!FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)),*File))
                    UE_LOG(LogTemp,Fatal,TEXT("Cannot save menu test output"));
                UE_LOG(LogTemp,Display,TEXT("Menu frame %d x %d saved %s"),Width,Height,*File);
            });
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLinePocketTest")))
        {
            if(Test<78 || (Test<99 && !S.Radio.Connection.IsEmpty()))
            {
                S.Radio.Poll(Test%15==0);
                if(!Config.usb&&S.Radio.bReady){Config.usb=true;S.Reset();}
            }
            if(Test==95)
            {
                const auto Live=S.Radio.Read();
                UE_LOG(LogTemp,Display,TEXT("USB CHECK %s ready=%d throttle=%.3f roll=%.3f pitch=%.3f yaw=%.3f"),*S.Radio.Label(),
                    int(S.Radio.bReady),Live.throttle,Live.roll,Live.pitch,Live.yaw);
                if(S.Radio.bReady && S.Radio.Label()==TEXT("RadioMaster Pocket"))
                {
                    auto R=S.Radio;
                    for (const auto& A:R.Axis)R.Raw[A.Index]=A.Center;
                    R.Raw[R.Axis[0].Index]=R.Axis[0].Negative;
                    const auto Rest=R.Read();
                    for (const auto& A:R.Axis)R.Raw[A.Index]=A.Positive;
                    const auto Positive=R.Read();
                    for (const auto& A:R.Axis)R.Raw[A.Index]=A.Negative;
                    const auto Negative=R.Read();
                    const bool Pass=Rest.roll==0&&Rest.pitch==0&&Rest.yaw==0&&Rest.throttle==0&&Positive.roll>.99&&Positive.pitch>.99&&Positive.yaw>.99&&Positive.throttle>.99
                        &&Negative.roll<-.99&&Negative.pitch<-.99&&Negative.yaw<-.99&&Negative.throttle==0;
                    UE_LOG(LogTemp,Display,TEXT("USB CHECK calibrated endpoint mapping %s"),Pass?TEXT("passed"):TEXT("custom profile or mismatch"));
                }
            }
        }
        if(Test==78 && S.Radio.Device==INDEX_NONE)
        {
            // A disconnected test PC still exercises the mandatory entry path.
            S.Radio.Device=0;
            S.Radio.bReady=false;
            UE_LOG(LogTemp,Display,TEXT("Calibration test using virtual device"));
        }
        if(Test==91 && !S.Radio.bReady && (S.Radio.Stage!=0 || !S.bPaused))
            UE_LOG(LogTemp,Fatal,TEXT("Calibration gate skipped"));
        if(Test==100){S.Radio.Disconnect();Config.usb=false;S.bKeyboardSelected=true;S.Reset();}
        if(Test==101 && (S.ModelIndex()!=0 || !Config.refined || !Config.planted || Config.profile!=2 || S.Blur!=1 || S.ViewAngle!=110.f || S.Sim.tilt()!=30 || S.Light.Look!=1 || RedLineFPV::Detail!=0 || S.Pad!=0))
            UE_LOG(LogTemp,Fatal,TEXT("Wrong practice defaults"));
        if(Test==114)
        {
            S.Sim.pos={12,122,0}; S.Sim.vel={0,12,0};
        }
        if(Test==115 && (S.Sim.pos[1]>rl::PracticeCeiling || S.bPaused || S.Sim.crash))
            UE_LOG(LogTemp,Fatal,TEXT("Ceiling test failed"));
        if(Test==116)
        {
            S.Sim.pos={-153,29,0};S.Sim.vel={-8,0,0};
            if(!rl::practiceZone(S.Sim.pos,S.Sim.vel).warning)
                UE_LOG(LogTemp,Fatal,TEXT("No zone alert"));
        }
        if(Test==122){S.Sim.pos={159.,28,0};S.Sim.vel={0,0,0};}
        if(Test==127)
        {
            if(S.OutsideTime<=0 || S.bPaused)UE_LOG(LogTemp,Fatal,TEXT("No recovery timer"));
            S.Sim.pos={164.,28,0};
        }
        if(Test==128)
        {
            if(S.bPaused || S.OutsideTime!=0 || rl::practiceZone(S.Sim.pos).outside)
                UE_LOG(LogTemp,Fatal,TEXT("Hard boundary recovery failed"));
            S.Sim.pos={160.,28,0}; S.OutsideTime=S.Grace-.001;
        }
        if(Test==130)
        {
            if(S.bPaused || S.OutsideTime!=0 || rl::practiceZone(S.Sim.pos).outside || S.Sim.crash)
                UE_LOG(LogTemp,Fatal,TEXT("Timed boundary recovery failed"));
            S.Until=0;
            UE_LOG(LogTemp,Display,TEXT("Boundary tests passed"));
        }
        if(Test==135||Test==137||Test==140||Test==142||Test==144)Activated=EKeys::K;
        if((Test==136 && (S.ModelIndex()!=1 || Config.planted || !Config.refined)) ||
           (Test==138 && (S.ModelIndex()!=2 || Config.refined || Config.classic || Config.blended)) ||
           (Test==141 && (S.ModelIndex()!=3 || !Config.classic)) ||
           (Test==143 && (S.ModelIndex()!=4 || !Config.blended)))
            UE_LOG(LogTemp,Fatal,TEXT("Flight model switch failed at %d"),Test);
        if(Test==220||Test==222)Activated=EKeys::O;
        if(Test==221&&!Config.sag)UE_LOG(LogTemp,Fatal,TEXT("Pack load toggle failed"));
        if(Test==223&&Config.sag)UE_LOG(LogTemp,Fatal,TEXT("Pack load restore failed"));
        if(Test>=226 && Test<=230)Activated=EKeys::P;
        if(Test>=227 && Test<=231)
        {
            static constexpr int32 ExpectedProfile[]={4,0,3,1,2};
            if(Config.profile!=ExpectedProfile[Test-227])
                UE_LOG(LogTemp,Fatal,TEXT("Rate profile switch failed at %d"),Test);
        }
        if(Test==136||Test==141||Test==143)Activated=EKeys::M;
        if(Test==139&&(S.ModelIndex()!=2 || S.Blur!=2 || !S.bPlaying))
            UE_LOG(LogTemp,Fatal,TEXT("Model and shutter control failed"));
        if(Test==145&&(S.ModelIndex()!=0 || !Config.refined || !Config.planted || S.Blur!=1))
            UE_LOG(LogTemp,Fatal,TEXT("Practice options cycling failed"));
        if(Test==96||Test==101||Test==124||Test==138||Test==160||Test==188||Test==210||Test==232)
            FScreenshotRequest::RequestScreenshot(false);
        if(Test==110||Test==250)Activated=EKeys::Enter;
        if(Test==132||Test==171||Test==198||Test==218)Activated=EKeys::Escape;
        if(Test==150)Activated=EKeys::V;
        if(Test==180||Test==241)Activated=EKeys::X;
        if(Test==204)Activated=EKeys::Left;
        if(Test==207)Activated=EKeys::Up;
        if(Test==211)Activated=EKeys::Escape;
        if(Test==225)Activated=EKeys::Tab;
        if(Test>=233 && Test<=239)Activated=EKeys::Tab;
        if(Test>=234 && Test<=240 && S.Pad!=(Test-232)%8)
            UE_LOG(LogTemp,Fatal,TEXT("Grigny launch selection failed at %d"),Test);
        if((Test==115&&(S.bPaused||!S.bPlaying))||(Test==138&&!S.bPaused)||
           (Test==160&&!S.bReplay)||(Test==176&&(S.bReplay||!S.bPaused))||
           (Test==188&&!S.bExitPrompt)||(Test==202&&S.bExitPrompt)||
           (Test==210&&(S.ViewAngle!=105.f||Config.tilt!=11))||
           (Test==215&&S.bPaused)||(Test==232&&(!S.bPaused||S.Pad!=1||Config.profile!=2))||
           (Test==249&&!S.bExitPrompt)||Test>280)
            UE_LOG(LogTemp,Fatal,TEXT("Failed menu test tick %d"),Test);
    }
    else
    {
        const bool Menu=S.bPaused&&!S.bReplay;
        if(Menu!=PC->ShouldShowMouseCursor())
        {
            PC->SetShowMouseCursor(Menu);
            if(Menu)
            {
                FInputModeGameAndUI InputMode;
                InputMode.SetHideCursorDuringCapture(false);
                InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
                PC->SetInputMode(InputMode);
            }
            else PC->SetInputMode(FInputModeGameOnly());
        }
        if(Menu&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            float MX=0,MY=0;
            if(PC->GetMousePosition(MX,MY))for(const auto& Hit:S.Controls)
                if(Hit.Over(MX,MY)){Activated=Hit.Action;break;}
        }
    }
    const bool Scan=Now>=S.NextDetection;
    if (!S.bProofMenu&&(S.Radio.Device!=INDEX_NONE || Scan))
    {
        if(Scan)S.NextDetection=Now+1;
        const bool WasCalibrating=S.Radio.Stage>=0;
        if (!S.Radio.Poll(Scan)&&(Config.usb||WasCalibrating))
        {
            if(!S.bNeedsIdle)S.Tell(TEXT("Radio disconnected. Reconnect or press J."));
            S.bNeedsIdle=true;
            S.bPaused=true; S.bReplay=false; S.TimeDebt=0;
            if(WasCalibrating)S.Tell(TEXT("USB disconnected. Calibration stopped."));
            return;
        }
    }
    if(S.bPaused && !S.bReplay && !S.bKeyboardSelected && !S.bExitPrompt && S.Radio.NeedsCalibration())
    {
        S.Radio.BeginCalibration();
        S.bNeedsIdle=true;
        return;
    }
    if(!S.bProofMenu&&S.bPaused&&!S.bPlaying&&!S.bKeyboardSelected&&!Config.usb&&S.Radio.bReady&&S.Radio.Stage<0&&!S.bExitPrompt)
    {
        S.bNeedsIdle=true;Config.usb=true;S.Reset();
        S.Tell(S.NeedsLowThrottle()?TEXT("Radio connected. Lower throttle."):TEXT("Radio connected. Check stick travel."));
    }
    // Application media focus can remain true as the viewport loses focus.
    // Stop WinMM input as well as keyboard input, including in PIE.
    auto* Client=GetWorld()->GetGameViewport();
    auto* View=Client ? Client->GetGameViewport() : nullptr;
    if(!S.bProofMenu&&((View && !View->HasFocus()) || (!View && !FApp::HasFocus())))
    {
        if(Config.usb && (!S.bPaused || S.bReplay))S.bNeedsIdle=true;
        S.bPaused=true; S.bReplay=false; S.TimeDebt=0; S.bCut=true;
        return;
    }
    if(S.bExitPrompt)
    {
        if(Press(EKeys::Escape)||Press(EKeys::BackSpace))S.bExitPrompt=false;
        else if(Press(EKeys::Enter))
        {
            if(S.bProofMenu)UE_LOG(LogTemp,Display,TEXT("RedLine menu test passed"));
            if(!GIsEditor)FPlatformMisc::RequestExit(false);
            else S.bExitPrompt=false;
        }
        return;
    }
    if(S.Radio.Stage>=0)
    {
        if(Press(EKeys::Escape)||Press(EKeys::C))
        {
            S.Radio.Disconnect();
            if(!S.bProofMenu)S.Radio.Poll(true);
            S.bKeyboardSelected=true;
            Config.usb=false; S.bNeedsIdle=false;
            S.Reset();S.Tell(TEXT("Keyboard active. Press C to calibrate."));
        }
        else if(Press(EKeys::Enter))
        {
            S.Radio.Capture();
            if(S.Radio.bReady){S.bKeyboardSelected=false;S.bNeedsIdle=true;Config.usb=true;S.Reset();S.Tell(S.Radio.bPersistent?TEXT("USB calibration saved"):TEXT("Calibrated for this connection"));}
        }
        return;
    }
    if(Press(EKeys::Escape))
    {
        if(S.bReplay||!S.bPaused)
        {
            S.bReplay=false;S.bPaused=true;S.TimeDebt=0;
            SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
        }
        else if(S.bPlaying)S.Play();
        else S.bExitPrompt=true;
        return;
    }
    if(S.bPaused&&!S.bReplay&&Press(EKeys::X)){S.bExitPrompt=true;return;}
    if(Press(EKeys::H))S.bOverlay=!S.bOverlay;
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
            if(S.ReplayAt>=static_cast<double>(S.Memory.size()-1))
            {
                S.ReplayAt=0; S.CameraSettings(*Camera,false);
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            }
            const auto I=static_cast<size_t>(S.ReplayAt);
            const auto& A=S.Memory[I]; const auto& B=S.Memory[I+1];
            const double Alpha=S.ReplayAt-I;
            if(rl::practiceZone(A.pos).outside && !rl::practiceZone(B.pos).warning)
            {
                S.CameraSettings(*Camera,false);
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            }
            SetActorLocationAndRotation(FMath::Lerp(RedLineFPV::Position(A.pos),RedLineFPV::Position(B.pos),Alpha),
                FQuat::Slerp(RedLineFPV::Attitude(A),RedLineFPV::Attitude(B),Alpha));
            return;
        }
    }
    else if(Press(EKeys::V)&&S.Memory.size()>2){S.bPaused=true;S.bReplay=true;S.bCut=true;S.ReplayAt=0;return;}

    if(Press(EKeys::G))
    {
        const bool Recover=S.Sim.crash!=0;
        if(Recover && !S.CanStart())return;
        S.Sim.setGod(!Config.god);
        if(Recover)S.Play();
        S.Tell(Config.god?TEXT("God mode on"):TEXT("God mode off"));
    }
    if(Press(EKeys::B)&&!S.bPaused&&!rl::practiceZone(S.Sim.pos).outside){S.Marker=S.Sim;S.bMarked=true;S.Tell(TEXT("Marked   /   F to return"));}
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
        if(Press(EKeys::Tab)){S.Pad=(S.Pad+1)%S.Pads.Num();S.Reset();}
        if(Press(EKeys::Y))S.Light.Cycle(GetWorld());
        if(Press(EKeys::L) && !GIsEditor)
        {
            RedLineFPV::Detail=(RedLineFPV::Detail+1)%3;
            RedLineFPV::ApplyDetail();
            S.SavePractice();
        }
        if(Press(EKeys::Q)){Config.frame=(Config.frame+1)%3;S.Reset();}
        if(Press(EKeys::P)){static constexpr int32 NextProfile[]={3,2,4,1,0};Config.profile=NextProfile[Config.profile];S.SavePractice();S.Reset();}
        if(Press(EKeys::K))
        {
            const int32 Index=S.ModelIndex();
            // Smaller quads use V1 for the five-inch-only flight models.
            S.SetModel(Config.frame==1?(Index+1)%5:(Index<3?3:Index==3?4:2));
        }
        if(Press(EKeys::U)){S.Volume=(S.Volume+1)%4;S.SavePractice();}
        if(Press(EKeys::O)&&S.Sim.tuned()){Config.sag=!Config.sag;S.SavePractice();}
        if(Press(EKeys::M)){S.Blur=(S.Blur+1)%3;S.SavePractice();}
        if(Press(EKeys::A)&&!Config.usb){Config.assist=!Config.assist;S.Reset();}
        if(Press(EKeys::J))
        {
            if(!Config.usb && S.Radio.NeedsCalibration()){S.bKeyboardSelected=false;S.Radio.BeginCalibration();return;}
            if(Config.usb||S.Radio.bReady){ Config.usb=!Config.usb; S.bKeyboardSelected=!Config.usb;S.bNeedsIdle=Config.usb; S.Reset(); }
            else S.Tell(TEXT("Connect a USB radio and press C to calibrate"));
        }
        if(Press(EKeys::C))
        {
            if(S.Radio.Device==INDEX_NONE)S.Tell(TEXT("Connect a Windows joystick with at least four axes"));
            else { S.Radio.BeginCalibration(); return; }
        }
        const double OldTilt=Config.tilt;
        if(Press(EKeys::Up))Config.tilt=FMath::Min(25.,Config.tilt+1);
        if(Press(EKeys::Down))Config.tilt=FMath::Max(-10.,Config.tilt-1);
        if(OldTilt!=Config.tilt){S.bCut=true; S.SavePractice();}
        if(Press(EKeys::Left))Camera->SetFieldOfView((Camera->FieldOfView==110.f?105.f:Camera->FieldOfView==105.f?103.f:Camera->FieldOfView==103.f?100.f:FMath::Max(80.f,Camera->FieldOfView-5.f)));
        if(Press(EKeys::Right))Camera->SetFieldOfView((Camera->FieldOfView==100.f?103.f:Camera->FieldOfView==103.f?105.f:FMath::Min(135.f,Camera->FieldOfView+5.f)));
        if(S.ViewAngle!=Camera->FieldOfView){S.ViewAngle=Camera->FieldOfView; S.bCut=true; S.SavePractice();}
    }
    else
    {
        if (Config.usb&&!S.Radio.bReady){S.bPaused=true;S.Tell(TEXT("Connect or calibrate the radio"));return;}
        const rl::Sticks Controls=Config.usb ? S.Radio.Read() :
            rl::Sticks{Axis(EKeys::Right,EKeys::Left),Axis(EKeys::Up,EKeys::Down),Axis(EKeys::D,EKeys::A),Axis(EKeys::W,EKeys::S)};
        S.Advance(DeltaSeconds,Controls);
    }
    if(S.bCut || S.bPaused)
    {
        S.CameraSettings(*Camera,false);
        if(S.bCut && PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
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
        Print(TEXT("RedLine FPV   /   Grigny could not load. Extract the full game folder and restart."),50,55,1.3f,Orange);
        return;
    }
    const auto& F=S.Sim;
    const auto& C=F.cfg;
    const auto* Mode=C.usb?TEXT("USB ACRO"):(C.assist?TEXT("KEYS ASSIST"):TEXT("KEYS ACRO"));
    S.Controls.Reset();
    if(S.bPaused&&!S.bReplay)
    {
        const FLinearColor Deep(.006f,.008f,.014f,.965f),Rule(.104f,.124f,.153f),Chip(.029f,.041f,.059f),Hover(.094f,.114f,.147f);
        const FLinearColor Red(.99f,.075f,.032f),White(.99f,.985f,.97f);
        const float Right=W/U-402.f;
        const auto Box=[this,U](float X,float Y,float Width,float Height,FLinearColor Tint)
        {
            DrawRect(Tint,X*U,Y*U,Width*U,Height*U);
        };
        const auto Fit=[&](const FString& Text,float X,float Y,float Limit,float Zoom,FLinearColor Tint,bool AlignRight=false)
        {
            float TW=0,TH=0;
            GetTextSize(Text,TW,TH,GEngine->GetMediumFont(),1.f);
            const float Z=FMath::Min(Zoom,Limit/FMath::Max(1.f,TW));
            Print(Text,X+(AlignRight?Limit-Z*TW:0),Y-Z*TH*.5f,Z,Tint);
        };
        float MX=-1,MY=-1;
        if(!S.bProofMenu)PlayerOwner->GetMousePosition(MX,MY);
        const auto Hit=[&](FKey Action,float X,float Y,float Width,float Height)
        {
            auto& Area=S.Controls.AddDefaulted_GetRef();
            Area={Action,X*U,Y*U,Width*U,Height*U};
            return Area.Over(MX,MY);
        };
        const auto Button=[&](FKey Action,const TCHAR* K,const TCHAR* Label,float X,float Y,float Width,bool Accent=false)
        {
            const bool Over=Hit(Action,X,Y,Width,51);
            const FLinearColor BG=Accent?(Over?Orange:Red):(Over?Hover:Chip);
            const float KeyW=FCString::Strlen(K)>3?72.f:48.f;
            Box(X,Y,Width,51,BG);
            Fit(Label,X+15,Y+25,Width-KeyW-35,1.17f,White);
            Box(X+Width-KeyW-10,Y+11,KeyW,29,Deep);
            Fit(K,X+Width-KeyW-3,Y+25,KeyW-14,1.02f,Paper,true);
        };
        const auto Row=[&](FKey Action,const TCHAR* K,const TCHAR* Name,const FString& Value,float Y)
        {
            const bool Over=Hit(Action,48,Y,446,36);
            if(Over)Box(48,Y,446,36,Hover);
            Box(54,Y+5,49,26,Over?Red:Chip);
            Fit(K,62,Y+18,34,1.01f,White);
            Fit(Name,116,Y+18,140,1.1f,Muted);
            Fit(Value,258,Y+18,228,1.075f,White,true);
        };
        const auto Adjust=[&](float Y,const TCHAR* Name,const FString& Value,FKey Minus,FKey Plus,const TCHAR* A,const TCHAR* B)
        {
            Fit(Name,55,Y+18,140,1.1f,Muted);
            Fit(Value,200,Y+18,111,1.09f,Paper,true);
            for(int32 I=0;I<2;++I)
            {
                const float X=326.f+I*84.f;
                const bool Over=Hit(I?Plus:Minus,X,Y,78,36);
                Box(X,Y+4,78,28,Over?Red:Chip);
                Fit(I?B:A,X+8,Y+18,62,1.01f,White);
            }
        };
        Box(0,0,W/U,H/U,FLinearColor(0,0,0,.19f));
        Box(26,24,490,762,Deep);
        Box(26,24,490,4,Red);
        for(int32 I=0;I<3;++I)DrawLine((57+I*10)*U,73*U,(66+I*10)*U,50*U,Red,5.6f*U);
        Fit(TEXT("RedLine FPV"),101,61,244,1.68f,White);
        Fit(TEXT("V5   /   PILOT"),280,62,206,1.01f,Muted,true);
        Box(54,93,432,1,Rule);
        Fit(RedLineFPV::SiteTitle,51,126,303,2.1f,Paper);
        const bool HasRadio=S.Radio.Device!=INDEX_NONE;
        const bool Ready=HasRadio&&S.Radio.bReady;
        const bool Calibrating=S.Radio.Stage>=0;
        const bool RadioMissing=C.usb&&!Ready&&!Calibrating;
        const bool HighThrottle=S.NeedsLowThrottle();
        const auto* State=Calibrating?TEXT("SETUP"):RadioMissing?TEXT("NO RADIO"):HighThrottle?TEXT("THROTTLE"):
            F.crash?TEXT("GROUNDED"):(S.bPlaying?TEXT("PAUSED"):TEXT("READY"));
        Fit(State,355,126,131,1.09f,Orange,true);
        Fit(RedLineFPV::SiteCaption,55,160,430,1.01f,Muted);
        if(S.bExitPrompt)
        {
            Fit(TEXT("Quit to desktop?"),54,304,427,2.12f,White);
            Fit(TEXT("Your current flight and replay will close."),54,353,427,1.09f,Muted);
            Button(EKeys::Enter,TEXT("ENTER"),TEXT("QUIT TO DESKTOP"),54,416,432,true);
            Button(EKeys::Escape,TEXT("ESC"),TEXT("BACK TO MENU"),54,478,432);
        }
        else if(S.Radio.Stage>=0)
        {
            const int32 Step=FMath::Clamp(S.Radio.Stage,0,9);
            Fit(FString::Printf(TEXT("CALIBRATE RADIO    /    %02d OF 10"),Step+1),54,238,432,1.07f,Orange);
            for(int32 I=0;I<10;++I)Box(54+I*43.f,267,39,5,I<=Step?Red:Rule);
            Fit(RedLineFPV::Prompts[Step],54,334,432,1.59f,White);
            Fit(Step==0||Step==9 ? TEXT("Hold still and press Enter.") :
                TEXT("Move only that stick to its limit. Press Enter."),54,378,432,1.1f,Muted);
            Fit(S.Radio.Status,54,427,432,1.1f,Orange);
            Button(EKeys::Enter,TEXT("ENTER"),Step==9?TEXT("FINISH CALIBRATION"):TEXT("RECORD POSITION"),54,502,432,true);
            Button(EKeys::Escape,TEXT("ESC"),TEXT("USE KEYBOARD INSTEAD"),54,564,432);
            Fit(TEXT("Complete setup before flying with this radio."),54,660,432,1.06f,Muted);
            Fit(TEXT("Keep any real aircraft powered off."),54,694,432,1.06f,Paper);
        }
        else
        {
            Row(EKeys::Tab,TEXT("TAB"),TEXT("Launch point"),FString::Printf(TEXT("%02d / %02d     %s"),S.Pad+1,S.Pads.Num(),*S.Pads[S.Pad].Name),186);
            Row(EKeys::Q,TEXT("Q"),TEXT("Quad"),RedLineFPV::Builds[C.frame],222);
            Row(EKeys::P,TEXT("P"),TEXT("Stick feel"),RedLineFPV::Profiles[C.profile],258);
            Row(EKeys::K,TEXT("K"),TEXT("Physics"),C.refined&&C.frame!=1?TEXT("V1   ROTOR DRAG"):RedLineFPV::Models[S.ModelIndex()],294);
            Row(EKeys::G,TEXT("G"),TEXT("God mode"),F.crash?TEXT("RECOVER"):(C.god?TEXT("ON"):TEXT("OFF")),330);
            Row(EKeys::H,TEXT("H"),TEXT("Flight display"),S.bOverlay?TEXT("ON"):TEXT("OFF"),366);
            Box(54,406,432,1,Rule);
            Row(EKeys::Y,TEXT("Y"),TEXT("Daylight"),RedLineFPV::LightingNames[S.Light.Look],410);
            if(!GIsEditor)Row(EKeys::L,TEXT("L"),TEXT("Graphics"),RedLineFPV::QualityNames[RedLineFPV::Detail],446);
            Row(EKeys::M,TEXT("M"),TEXT("Motion blur"),RedLineFPV::BlurNames[S.Blur],482);
            Adjust(518,TEXT("Camera tilt"),FString::Printf(TEXT("%.0f deg"),F.tilt()),EKeys::Down,EKeys::Up,TEXT("-  Down"),TEXT("+  Up"));
            Adjust(554,TEXT("Field of view"),FString::Printf(TEXT("%.0f deg"),S.ViewAngle),EKeys::Left,EKeys::Right,TEXT("-  Left"),TEXT("+  Right"));
            Fit(FString::Printf(TEXT("%.0f g     /     %s"),F.mass*1000,RadioMissing?TEXT("RADIO OFFLINE"):Mode),55,610,246,1.04f,Muted);
            Fit(FString::Printf(TEXT("%.0f FPS"),1000.f/FMath::Max(1.f,S.FrameMs)),310,610,175,1.04f,Muted,true);
            if(RadioMissing||HighThrottle)
            {
                Box(54,633,432,51,Chip);
                Fit(RadioMissing?TEXT("RECONNECT RADIO OR PRESS J"):TEXT("LOWER THROTTLE TO CONTINUE"),70,658,395,1.14f,Orange);
            }
            else Button(F.crash?EKeys::G:EKeys::Enter,F.crash?TEXT("G"):TEXT("ENTER"),F.crash?TEXT("RECOVER IN PLACE"):(S.bPlaying?TEXT("RESUME FLIGHT"):TEXT("START FLIGHT")),54,633,432,true);
            Button(EKeys::X,TEXT("X"),TEXT("QUIT TO DESKTOP"),54,694,432);
        }
        Fit(TEXT("Turntable adapted from David SEVE    /    CC BY 4.0    /    CREDITS.txt"),54,765,432,.9f,Muted);
        const float RX=Right+23;
        const bool ShowAxes=HasRadio&&(Ready||Calibrating);
        const float InputH=S.bExitPrompt?100.f:Calibrating?392.f:ShowAxes?414.f:322.f;
        Box(Right,24,376,InputH,Deep);
        Box(Right,24,376,4,C.usb||Calibrating?Orange:Rule);
        Fit(TEXT("CONTROLS"),RX,59,145,1.25f,Paper);
        const auto* ActiveMode=Calibrating?TEXT("USB SETUP"):RadioMissing?TEXT("DISCONNECTED"):
            C.usb?TEXT("USB ACRO"):(C.assist?TEXT("KEYBOARD ASSIST"):TEXT("KEYBOARD ACRO"));
        Fit(ActiveMode,RX+143,59,187,1.03f,C.usb||Calibrating?Orange:Muted,true);
        Fit(HasRadio?S.Radio.Label():FString(RadioMissing?TEXT("Reconnect your radio in USB Joystick mode."):TEXT("Connect a radio in USB Joystick mode.")),RX,94,330,1.08f,Muted);
        if(ShowAxes&&!S.bExitPrompt)
        {
            const auto Bar=[&](const FString& Name,float Y,double Position,bool Throttle)
            {
                const float Value=FMath::Clamp(float(Position),Throttle?0.f:-1.f,1.f);
                Fit(Name,RX,Y,107,.99f,Muted);
                const float Ux=RX+109,Zero=Throttle?Ux:Ux+80,Step=Throttle?160.f:80.f;
                Box(Ux,Y-3,160,6,Rule);
                Box(FMath::Min(Zero,Zero+Value*Step),Y-3,FMath::Abs(Value)*Step,6,Red);
                Box(Zero+Value*Step-2,Y-6,4,12,Paper);
                Fit(FString::Printf(TEXT("%.0f%%"),Value*100),RX+270,Y,60,.99f,Paper,true);
            };
            Box(RX,118,330,1,Rule);
            if(Calibrating)
            {
                Fit(TEXT("LIVE USB AXES"),RX,145,330,1.03f,Paper);
                for(int32 I=0;I<6;++I)Bar(FString::Printf(TEXT("Axis %d"),I+1),176.f+I*30.f,S.Radio.Raw[I],false);
                Fit(TEXT("Return to center between steps."),RX,366,330,1.02f,Muted);
                Fit(TEXT("Keep throttle low after step 3."),RX,389,330,1.02f,Paper);
            }
            else
            {
                const auto Stick=S.Radio.Read();
                const TCHAR* AxisNames[]={TEXT("Throttle"),TEXT("Roll"),TEXT("Pitch"),TEXT("Yaw")};
                const double Values[]={Stick.throttle,Stick.roll,Stick.pitch,Stick.yaw};
                for(int32 I=0;I<4;++I)
                    Bar(FString::Printf(TEXT("%s  %d"),AxisNames[I],S.Radio.Axis[I].Index+1),151.f+I*31.f,Values[I],I==0);
                Fit(HighThrottle?TEXT("Lower throttle before you fly."):S.Radio.bPersistent?
                    TEXT("Calibration saved on this PC."):TEXT("Calibrated for this connection."),RX,282,330,1.03f,HighThrottle?Orange:Muted);
            }
        }
        if(!S.bExitPrompt&&!Calibrating)
        {
            if(!ShowAxes)
            {
                Box(RX,118,330,1,Rule);
                Fit(TEXT("Arrow keys"),RX,145,120,1.03f,Paper);
                Fit(TEXT("Pitch / roll"),RX+130,145,200,1.03f,Muted,true);
                Fit(TEXT("W / S"),RX,173,120,1.03f,Paper);
                Fit(C.assist?TEXT("Climb / descend"):TEXT("Throttle up / down"),RX+130,173,200,1.03f,Muted,true);
                Fit(TEXT("A / D"),RX,201,120,1.03f,Paper);
                Fit(TEXT("Yaw left / right"),RX+130,201,200,1.03f,Muted,true);
            }
            const float ControlY=ShowAxes?307.f:223.f;
            Button(EKeys::J,TEXT("J"),C.usb?TEXT("USE KEYBOARD"):TEXT("USE RADIO"),RX,ControlY,330);
            if(HasRadio)
            {
                Button(EKeys::C,TEXT("C"),Ready?TEXT("RECALIBRATE"):TEXT("CALIBRATE"),RX,ControlY+59,C.usb?330.f:200.f);
                if(!C.usb)Button(EKeys::A,TEXT("A"),C.assist?TEXT("ASSIST ON"):TEXT("ASSIST OFF"),RX+208,ControlY+59,122);
            }
            else if(!C.usb)Button(EKeys::A,TEXT("A"),C.assist?TEXT("ASSIST ON"):TEXT("ASSIST OFF"),RX,ControlY+59,330);
            else Fit(TEXT("Use a data cable and USB Joystick mode."),RX,ControlY+77,330,1.02f,Orange);
            Box(Right,450,376,177,Deep);
            Fit(TEXT("FLIGHT SETUP"),RX,477,330,1.05f,Orange);
            Fit(C.profile==4?TEXT("Planted softens small stick corrections."):
                TEXT("P changes stick feel and resets flight."),RX,506,330,1.04f,Paper);
            Fit(RedLineFPV::Detail==0?TEXT("Low Latency graphics active."):RedLineFPV::Detail==1?
                TEXT("L for Cinematic. Twice for Low Latency."):TEXT("L for Low Latency graphics."),RX,533,330,1.02f,Muted);
            if(F.tuned())Button(EKeys::O,TEXT("O"),C.sag?TEXT("SAG ON"):TEXT("SAG OFF"),RX,556,142);
            else Fit(TEXT("Fixed pack"),RX,580,138,1.01f,Muted);
            static constexpr const TCHAR* SoundLevels[]={TEXT("SOUND OFF"),TEXT("SOUND LOW"),TEXT("SOUND MED"),TEXT("SOUND HIGH")};
            Button(EKeys::U,TEXT("U"),SoundLevels[S.Volume],RX+150,556,180);
            Box(Right,639,376,147,Deep);
            Fit(TEXT("FLIGHT SHORTCUTS"),RX,663,330,1.04f,Orange);
            Fit(TEXT("Esc   Pause / resume       R   Restart"),RX,694,330,1.04f,Paper);
            Fit(TEXT("B   Mark position             F   Return"),RX,725,330,1.04f,Paper);
            Fit(TEXT("T   Rewind                        V   Replay"),RX,756,330,1.04f,Paper);
        }
    }
    else if(S.bOverlay)
    {
        const auto& Show=S.bReplay ? S.Memory[static_cast<size_t>(S.ReplayAt)] : F;
        const double Speed=3.6*std::sqrt(Show.vel[0]*Show.vel[0]+Show.vel[1]*Show.vel[1]+Show.vel[2]*Show.vel[2]);
        DrawRect(Ink,34*U,32*U,441*U,78*U);
        Print(FString(RedLineFPV::SiteTitle)+TEXT("   /   ")+RedLineFPV::Profiles[Show.cfg.profile]+
            (C.god?TEXT("   /   GOD"):TEXT("")),52,42,1.09f,Paper);
        Print(FString::Printf(TEXT("%.0f km/h     %.1f m     THR %.0f%%     %s"),Speed,Show.pos[1]-.18,Show.sticks.throttle*100,Mode),52,77,1.03f,Orange);
        if(S.bReplay)Print(FString::Printf(TEXT("REPLAY  %.2fx    /   Tab speed   Esc exit"),S.ReplayRate),52,130,1.2f,Paper);
        else {DrawRect(Ink,W-173*U,32*U,143*U,38*U);Print(TEXT("ESC    MENU"),W/U-153,40,1.03f,Paper);}
        if(!S.bReplay)DrawRect(Paper,W*.5f-2,H*.5f-2,4,4);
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
    // Keep this thin, independent of the telemetry toggle and away from the aiming point.
    if(!S.bPaused && !S.bReplay)
    {
        const auto Zone=rl::practiceZone(F.pos,F.vel);
        if(Zone.warning)
        {
            const auto Dir=RedLineFPV::Position(Zone.inward).GetSafeNormal();
            const auto Local=Pawn->GetActorQuat().UnrotateVector(Dir);
            const bool High=Zone.inward[1]<-.5;
            const TCHAR* Cue=High?TEXT("DESCEND"):
                Local.X>.85?TEXT("FLY FORWARD"):
                FMath::Abs(Local.Y)<.09 && Local.X<0?TEXT("TURN BACK"):
                Local.Y>0?TEXT("TURN RIGHT"):TEXT("TURN LEFT");
            const float Left=FMath::Max(490.f,W/(2*U)-215.f);
            const auto Tint=Zone.outside ? FLinearColor(1.f,.065f,.022f) : FLinearColor(1.f,.48f,.075f);
            const auto Heading=Zone.outside ? TEXT("OUTSIDE ZONE") : High?TEXT("400 FT LIMIT"):TEXT("YARD LIMIT");
            const auto Range=Zone.outside?
                FString::Printf(TEXT("Return in %.1f s  /  %.1f m over"),FMath::Max(.0,S.Grace-S.OutsideTime),-Zone.distance):
                High?FString::Printf(TEXT("%.0f ft above yard   /   %.0f ft left"),F.pos[1]/.3048,Zone.distance/.3048):
                FString::Printf(TEXT("%.1f m to the flight boundary"),Zone.distance);
            DrawRect(Ink,Left*U,33*U,430*U,76*U);
            DrawRect(Tint,Left*U,33*U,5*U,76*U);
            Print(FString::Printf(TEXT("%s    /    %s"),Heading,Cue),Left+23,44,1.13f,Tint);
            Print(Range,Left+23,76,.99f,Paper);
            const double Fraction=Zone.outside ? FMath::Clamp(1.-S.OutsideTime/S.Grace,0.,1.):1.-FMath::Clamp(Zone.distance/18.,0.,1.);
            DrawRect(Tint,Left*U,107*U,430*U*Fraction,2*U);
        }
    }
    if(S.Until>FPlatformTime::Seconds())
    {
        const float L=S.bPaused?532.f:W/(2*U)-239.f;
        const float Span=S.bPaused?W/U-950.f:478.f;
        float TW=0,TH=0;
        GetTextSize(S.Notice,TW,TH,GEngine->GetMediumFont(),1.f);
        const float Z=FMath::Min(1.06f,(Span-24.f)/FMath::Max(1.f,TW));
        DrawRect(Ink,L*U,568*U,Span*U,60*U);
        Print(S.Notice,L+(Span-Z*TW)*.5f,598.f-Z*TH*.5f,Z,Paper);
    }
}
