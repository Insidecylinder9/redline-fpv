#include "RedLineFPV.h"
#include "RotorRadio.h"
#include "FlightAudio.h"
#include "PracticeZone.h"
#include "PilotLog.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "Misc/App.h"
#include "Misc/ScopeExit.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Scalability.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Meadow.h"
#include "ContentStreaming.h"
#include "UObject/UObjectIterator.h"
#include "Engine/Texture2D.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Slate/SceneViewport.h"
#include <deque>
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "StaticMeshResources.h"
#include "DistanceFieldAtlas.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, RedLineFPV, "RedLineFPV");

namespace RedLineFPV
{
    constexpr const TCHAR* QualityNames[] = {TEXT("LOW LATENCY"),TEXT("BALANCED"),TEXT("CINEMATIC")};
    constexpr const TCHAR* LightingNames[]={TEXT("Original"),TEXT("Midday"),TEXT("Late sun")};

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
                    if(Preset==1){
                        Rotation.Pitch=-57.;Rotation.Yaw+=36.;
                        if(UGameplayStatics::GetCurrentLevelName(World,true).Equals(TEXT("grigny"),ESearchCase::IgnoreCase)){
                            Rotation.Pitch=-62.;
                        }
                    }
                    if(Preset==2){Rotation.Pitch=-11.;Rotation.Yaw-=52.;}
                    Actor->SetActorRotation(Rotation);
                    Sun->SetIntensity(Preset==0?SunLux:(Preset==1?88000.f:23500.f));
                    Sun->SetTemperature(Preset==0?SunK:(Preset==1?5900.f:4220.f));
                    Sun->SetLightSourceAngle(Preset==0?SunAngle:(Preset==1?.84f:1.32f));
                }
                else if(auto* Fog=Actor->FindComponentByClass<UExponentialHeightFogComponent>())
                {
                    if(!Look) Haze=Fog->FogDensity;
                    const bool bBelt=UGameplayStatics::GetCurrentLevelName(World,true).Equals(TEXT("corvid"),ESearchCase::IgnoreCase);
                    Fog->SetFogDensity(Haze*(Preset==0?1.f:(Preset==1?.64f:1.28f))*(bBelt?.47f:1.06f));
                    if(bBelt)Fog->SetStartDistance(7100.f);
                }
                else if(auto* Air=Actor->FindComponentByClass<USkyAtmosphereComponent>())
                {
                    if(UGameplayStatics::GetCurrentLevelName(World,true).Equals(TEXT("corvid"),ESearchCase::IgnoreCase))
                    {
                        Air->SetAerialPespectiveViewDistanceScale(.36f);
                        Air->SetSkyAndAerialPerspectiveLuminanceFactor(FLinearColor(.38f,.39f,.42f));
                        Air->SetHeightFogContribution(.35f);
                    }
                }
                else if(auto* FoundSky=Actor->FindComponentByClass<USkyLightComponent>())Sky=FoundSky;
            }
            if(Sky)
            {
                if(!Look) Fill=Sky->Intensity;
                const bool bOhio=UGameplayStatics::GetCurrentLevelName(World,true).Equals(TEXT("meridian"),ESearchCase::IgnoreCase);
                Sky->SetIntensity(Fill*(Preset==0?1.f:(Preset==1?(bOhio?.90f:.95f):1.38f)));
                Sky->RecaptureSky();
            }
            Look=Preset;
        }
        void Cycle(UWorld* World){Set(World,(Look+1)%3);}
    };
    constexpr const TCHAR* BlurNames[]={TEXT("OFF"),TEXT("LIGHT"),TEXT("CINEMATIC")};
    // 02b-3 flight adapter. Keep earlier graphics and practice choices available to earlier builds.
    constexpr const TCHAR* PreviousFlightKey=TEXT("RedLineFPV.Corvid02bShared");
    constexpr const TCHAR* FlightKey=TEXT("RedLineFPV.Corvid02b3Flight");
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
    // Horizontal dial at 16:9. The existing post-process computes radius
    // from ViewSize. Match the centre-column edge ray after that warp.
    constexpr double ReferenceAspect=16./9.;
    double VerticalScale(double Aspect){
        const double R=1./std::sqrt(1.+Aspect*Aspect);
        return .47+.53*std::tan(.91*R)/(1.286369*R);
    }
    double VerticalAngle(double Dial){
        return 2.*std::atan(std::tan(.5*Dial*rl::DegreesToRadians)
            *VerticalScale(ReferenceAspect)/ReferenceAspect)/rl::DegreesToRadians;
    }
    constexpr const TCHAR* Builds[] = { TEXT("3.5\"  POCKET"), TEXT("5\"  BANDO THRASHER"), TEXT("7.5\"  LONG RANGE") };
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

#include "StartReadiness.h"
#include "RouteProof.h"
#include "RadioNav.h"
#include "TunePanel.h"
#include "Desk.h"
struct FRedLineFPVState
{
    mutable RLD::Desk Menu;
    FTunePanel Tuning;
    RedLineNav::Reader Nav;
    RedLineNav::Setup RadioSetup;
    FKey NavKey=EKeys::F2;
    FRouteProof Route;
    FStartReadiness Readiness;
    rl::audio::EngineSound Sound;
    int32 Volume=2;
    float Gain() const {return Volume==0?0.f:Volume==1?.31f:Volume==2?.64f:.92f;}
    rl::Flight Sim, Marker;
    FRotorRadio Radio;
    FRedLinePilotLog PilotLog;
    RedLineFPV::FSunStudy Light;
    float FrameMs=0;
    int32 TestSun=0;
    bool bProof=false;
    bool bProofMenu=false, bOldLens=false, bFallTiming=false;
    int32 Payload=0;
    bool bPreferOwner=false,bOwnerInfo=false;
    #include "ReceiverV2.inl"
    void FrameCamera(UCameraComponent& Cam,FIntPoint Size) const
    {
        if(bOldLens || Size.X<1 || Size.Y<1)return;
        const double Aspect=double(Size.X)/Size.Y;
        const double Reference=RedLineFPV::ReferenceAspect;
        Cam.bOverrideAspectRatioAxisConstraint=true;
        Cam.SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
        Cam.SetAspectRatio(float(Reference*RedLineFPV::VerticalScale(Aspect)/RedLineFPV::VerticalScale(Reference)));
    }
    double ProofStarted=0;
    int32 ProofFrames=0;
    bool bRequested=false;
    std::vector<rl::Solid> Solids;
    std::deque<rl::Flight> Memory;
    TArray<RedLineFPV::FPad> Pads;
    TArray<RedLineFPV::FPad> LandingZones;
    int32 Pad=0, Landing=INDEX_NONE;
    bool bCorvid=false, bGarage=false, bClimbHeld=false;
    rl::ZoneStatus ZoneFor(rl::Vec3 Point,const rl::Vec3& V={}) const {
        if(bCorvid){Point[0]-=90.;Point[2]+=20.;}
        return rl::practiceZone(Point,V,bCorvid?260.:rl::PracticeRadius);
    }
    const TCHAR* SiteTitle() const {return bCorvid?TEXT("CORVID POINT"):bGarage?TEXT("MERIDIAN GARAGE"):TEXT("LA ROTONDE");}
    const RedLineFPV::FPad& CurrentPad() const {
        return Landing==INDEX_NONE ? Pads[Pad] : LandingZones[Landing];
    }
    bool bPaused=true,bPlaying=false,bMarked=false,bReplay=false,bOverlay=true,bValid=false;
    bool bNeedsIdle=false, bExitPrompt=false, bKeyboardSelected=false;
    float ViewAngle=110.f;
    int32 Blur=1;
    bool bCut=true;
    bool bControllers=false, bConfirmForget=false;
    int32 ControllerRow=0;
    FString PreviousRadio, DeferredConnection;
    bool bSetupDeferred=false,bReturnToReady=false;
    // The stored pad belongs to Corvid. Do not apply a site index to a different map.
    void LoadQuick()
    {
        const auto& Q=Radio.Quick;
        if(!bCorvid || !Q.Valid || !Pads.IsValidIndex(Q.Pad) || Q.Frame<0 || Q.Frame>2)return;
        auto& B=Tuning.Book.frames[Q.Frame];
        if(bPreferOwner){
            Pad=FParse::Param(FCommandLine::Get(),TEXT("RedLineMyQuad"))?0:(Q.Frame==1?Q.Pad:0);
            Landing=INDEX_NONE;
            LoadTune();Reset();return;
        }
        Sim.cfg.frame=Q.Frame;
        B.rate=Q.Rate;B.feel=Q.Feel;B.power=FMath::Clamp(Q.Power,0,1);
        Pad=Q.Pad;Landing=INDEX_NONE;
        LoadTune();
        Reset();
    }
    void StoreQuick()
    {
        if(!bCorvid || bProof || GIsEditor || !Radio.bReady || !Sim.cfg.usb || Landing!=INDEX_NONE)return;
        const auto& B=Tuning.Book.frames[Sim.cfg.frame];
        if(!Radio.Remember(Sim.cfg.frame,Pad,B.rate,B.feel,B.power) && Radio.bPersistent)
            Tell(TEXT("Could not save Quick Fly settings."));
    }
    static constexpr double Grace=rl::ReturnSeconds;
    double OutsideTime=0.;

    // Use the same actions as the keyboard and mouse. The two camera rows
    // have paired left/right adjustments. Context-only choices drop out
    // when a radio, replay, checkpoint or physics feature is unavailable.
    struct FChoice { FKey Key; const TCHAR* Caption; };
    using FMenuList=TArray<FChoice,TInlineAllocator<28>>;
    FMenuList RadioChoices() const
    {
        FMenuList Items;
        const auto Add=[&](FKey Key,const TCHAR* Caption){Items.Add(FChoice{Key,Caption});};
        Add(Sim.crash?EKeys::G:EKeys::Enter,Sim.crash?TEXT("Recover in place"):
            bPlaying?TEXT("Resume flight"):TEXT("Start flight"));
        Add(EKeys::F2,Sim.cfg.myQuad?TEXT("My quad details"):TEXT("Flight tuning"));
        Add(EKeys::F7,TEXT("Controller settings"));
        Add(EKeys::Tab,TEXT("Next launch point"));
        Add(EKeys::Q,TEXT("Next quad"));
        if(Sim.cfg.myQuad){
            Add(EKeys::P,TEXT("Camera mass +/- 10 g"));
            Add(EKeys::K,TEXT("Camera mass +/- 1 g"));
        }else{
            Add(EKeys::P,TEXT("Next stick feel"));
            Add(EKeys::K,TEXT("Next motor preset"));
        }
        if(!Sim.crash)Add(EKeys::G,TEXT("Toggle God mode"));
        Add(EKeys::H,TEXT("Flight display"));
        Add(EKeys::Y,TEXT("Change daylight"));
        if(!GIsEditor)Add(EKeys::L,TEXT("Graphics quality"));
        Add(EKeys::M,TEXT("Motion blur"));
        Add(EKeys::Up,TEXT("Camera tilt"));
        Add(EKeys::Right,TEXT("Field of view"));
        if(Sim.tuned())Add(EKeys::O,TEXT("Battery sag"));
        Add(EKeys::U,TEXT("Sound level"));
        Add(EKeys::J,Sim.cfg.usb?TEXT("Use keyboard"):TEXT("Use radio"));
        if(!Sim.cfg.usb)Add(EKeys::A,TEXT("Keyboard assist"));
        Add(EKeys::C,TEXT("Recalibrate radio"));
        Add(EKeys::N,TEXT("Change level"));
        Add(EKeys::F8,PilotLog.Active()?TEXT("Stop and save local log"):TEXT("Start local flight log"));
        Add(EKeys::R,TEXT("Restart and fly"));
        if(Memory.size()>2){
            Add(EKeys::V,TEXT("Watch replay"));
            Add(EKeys::T,TEXT("Rewind and fly"));
        }
        if(bPlaying && !Sim.crash && !ZoneFor(Sim.pos).outside)Add(EKeys::B,TEXT("Mark this position"));
        if(bMarked)Add(EKeys::F,TEXT("Return to marker and fly"));
        Add(EKeys::X,TEXT("Quit to desktop"));
        return Items;
    }
    int32 ChoiceIndex(const FMenuList& Items) const
    {
        const int32 Found=Items.IndexOfByPredicate([this](const FChoice& V){return NavKey==V.Key;});
        return Found==INDEX_NONE?1:Found;
    }
    void MenuAction(RedLineNav::Action Event,FKey& Activated)
    {
        using E=RedLineNav::Action;
        if(Event==E::Noop)return;
        if(Event==E::Back){Nav.clear();Tell(TEXT("Stick navigation off. You can check live inputs."));return;}
        const auto Items=RadioChoices();
        const int32 I=ChoiceIndex(Items);
        if(Event==E::Up||Event==E::Down){
            NavKey=Items[FTunePanel::Cycle(I,Event==E::Up?-1:1,Items.Num())].Key;
            return;
        }
        if(Event==E::Right||Event==E::Left){
            if(Sim.cfg.myQuad && NavKey==EKeys::P)Activated=Event==E::Right?EKeys::P:EKeys::I;
            if(Sim.cfg.myQuad && NavKey==EKeys::K)Activated=Event==E::Right?EKeys::K:EKeys::D;
            if(NavKey==EKeys::Up)Activated=Event==E::Right?EKeys::Up:EKeys::Down;
            if(NavKey==EKeys::Right)Activated=Event==E::Right?EKeys::Right:EKeys::Left;
            return;
        }
        if(Event!=E::Select)return;
        if(Items[I].Key!=NavKey){NavKey=EKeys::F2;return;}
        if(NavKey==EKeys::B){Marker=Sim;bMarked=true;Tell(TEXT("Position marked."));return;}
        if(NavKey==EKeys::Enter || NavKey==EKeys::R || NavKey==EKeys::T || NavKey==EKeys::F ||
           (NavKey==EKeys::G && Sim.crash))
        {
            // Do not launch keyboard assistance from a stick gesture.
            if(!Sim.cfg.usb){NavKey=EKeys::J;Tell(TEXT("Select Use radio first."));return;}
            bNeedsIdle=true;
        }
        if(NavKey!=EKeys::Up && NavKey!=EKeys::Right)Activated=NavKey;
    }

    void Configure()
    {
        int32 TiltOffset=10;
        Sim.cfg.sag=true;
        if(!bProof)Tuning.Load();
        if(!bProof && GConfig)
        {
            // Inherit only volume and pack behaviour. Graphics and lens start
            // with the 1c Low latency / Light / 110 / 30 baseline and remain editable.
            if(!GIsEditor)RedLineFPV::Detail=0;
            GConfig->GetBool(RedLineFPV::PreviousFlightKey,TEXT("Sag"),Sim.cfg.sag,GGameUserSettingsIni);
            GConfig->GetInt(RedLineFPV::PreviousFlightKey,TEXT("Volume"),Volume,GGameUserSettingsIni);
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Frame"),Sim.cfg.frame,GGameUserSettingsIni);
            Sim.cfg.frame=FMath::Clamp(Sim.cfg.frame,0,2);
            if(!GConfig->GetBool(RedLineFPV::FlightKey,TEXT("UseMyQuad"),bPreferOwner,GGameUserSettingsIni))
                bPreferOwner=true;
            // 835 g fly-ready minus an estimated 800 g base. This is not a scale
            // measurement of the camera. Save the user's final mass adjustment.
            if(!GConfig->GetInt(RedLineFPV::FlightKey,TEXT("PayloadGrams"),Payload,GGameUserSettingsIni))Payload=35;
            Payload=FMath::Clamp(Payload,0,rl::MaxCameraGrams);
            if(bPreferOwner)Sim.cfg.frame=1;
            GConfig->GetInt(RedLineFPV::FlightKey,TEXT("Volume"),Volume,GGameUserSettingsIni);
            Volume=FMath::Clamp(Volume,0,3);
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
        LoadTune();
    }
    void LoadTune()
    {
        auto& C=Sim.cfg;
        C.profile=2; C.mass=0;
        if(bPreferOwner)rl::useMyQuad(C,Payload);
        else {
            C.myQuad=false; C.dynamicIdleRpm=0; C.cameraGrams=0;
            C.tuning=rl::tune::selected(Tuning.Book.frames[C.frame]);
        }
        Sim.refreshThrust();
    }
    void SavePractice() const
    {
        if(bProof || !GConfig || GIsEditor)return;
        GConfig->SetBool(RedLineFPV::FlightKey,TEXT("UseMyQuad"),bPreferOwner,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("PayloadGrams"),Payload,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Frame"),Sim.cfg.frame,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Volume"),Volume,GGameUserSettingsIni);
        GConfig->SetBool(RedLineFPV::FlightKey,TEXT("Sag"),Sim.cfg.sag,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Blur"),Blur,GGameUserSettingsIni);
        GConfig->SetFloat(RedLineFPV::FlightKey,TEXT("FOV"),ViewAngle,GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("TiltOffset"),static_cast<int32>(Sim.cfg.tilt),GGameUserSettingsIni);
        GConfig->SetInt(RedLineFPV::FlightKey,TEXT("Graphics"),RedLineFPV::Detail,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    void CameraSettings(UCameraComponent& Cam,bool bEnabled) const
    {
        auto& PP=Cam.PostProcessSettings;
        // Preserve the fast flight path. Higher presets use the cleaned distance-field mesh set.
        const bool bBounce=RedLineFPV::Detail>0;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        PP.DepthOfFieldFocalDistance=0.f;
        PP.bOverride_VignetteIntensity=true;
        PP.VignetteIntensity=.21f;
        if(!bCorvid)
        {
            PP.bOverride_LocalExposureHighlightContrastScale=true;
            PP.bOverride_LocalExposureShadowContrastScale=true;
            PP.bOverride_LocalExposureDetailStrength=true;
            PP.LocalExposureHighlightContrastScale=bGarage?.70f:.66f;
            PP.LocalExposureShadowContrastScale=bGarage?.71f:.77f;
            PP.LocalExposureDetailStrength=1.10f;
            PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;
            PP.AutoExposureSpeedUp=5.1f;PP.AutoExposureSpeedDown=3.9f;
            PP.bOverride_AutoExposureBias=true;
            PP.AutoExposureBias=bGarage?-.19f:-.14f;
            PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.105f;
            PP.bOverride_ColorGainShadows=true;
            PP.ColorGainShadows=bGarage?FVector4(1.064,1.024,.95,1.03):FVector4(1.02,1.0,1.,1.05);
            PP.bOverride_ColorGammaShadows=true;
            PP.ColorGammaShadows=FVector4(1.,1.,1.,bGarage?1.16:1.055);
            PP.bOverride_ColorOffsetShadows=true;
            PP.ColorOffsetShadows=FVector4(.005,.005,.005,0.);
            PP.bOverride_IndirectLightingIntensity=true;
            PP.IndirectLightingIntensity=bGarage&&bBounce?.59f:1.00f;
            PP.bOverride_ColorGainHighlights=true;
            PP.ColorGainHighlights=FVector4(1.017,1.002,.97,.97);
            PP.bOverride_LumenSceneDetail=true;
            PP.LumenSceneDetail=1.28f;
            PP.bOverride_LumenFinalGatherQuality=true;
            PP.LumenFinalGatherQuality=1.25f;
        }
        
        {
            PP.bOverride_DynamicGlobalIlluminationMethod=true;
            PP.DynamicGlobalIlluminationMethod=(bBounce||!bGarage) ? EDynamicGlobalIlluminationMethod::Lumen : EDynamicGlobalIlluminationMethod::ScreenSpace;
            PP.bOverride_AmbientOcclusionIntensity=true;
            PP.AmbientOcclusionIntensity=bCorvid?1.15f:1.19f;
        }
        if(bCorvid)
        {
            // Keep shaded steel legible without lifting the entire hall to daylight.
            PP.bOverride_AutoExposureMinBrightness=true;
            PP.AutoExposureMinBrightness=8.52f;
            PP.bOverride_LocalExposureHighlightContrastScale=true;
            PP.bOverride_LocalExposureShadowContrastScale=true;
            PP.bOverride_LocalExposureDetailStrength=true;
            PP.LocalExposureHighlightContrastScale=.40f;
            PP.bOverride_FilmShoulder=true;
            PP.FilmShoulder=.11f;
            PP.bOverride_FilmWhiteClip=true;
            PP.FilmWhiteClip=.009f;
            PP.bOverride_ColorGainHighlights=true;
            PP.ColorGainHighlights=FVector4(1.,1.,1.,.42);
            PP.bOverride_ColorCorrectionHighlightsMin=true;
            PP.ColorCorrectionHighlightsMin=.60f;
            PP.bOverride_LocalExposureBlurredLuminanceBlend=true;
            PP.LocalExposureBlurredLuminanceBlend=.65f;
            PP.LocalExposureShadowContrastScale=.62f;
            PP.LocalExposureDetailStrength=1.39f;
            PP.bOverride_ColorGammaShadows=true;
            PP.ColorGammaShadows=FVector4(1.,1.,1.,1.16);
            PP.bOverride_ColorOffsetShadows=true;
            PP.ColorOffsetShadows=FVector4(.015,.015,.015,0.);
            PP.bOverride_LumenSceneDetail=true;
            PP.bOverride_LumenFinalGatherQuality=true;
            PP.LumenSceneDetail=1.5f;
            PP.LumenFinalGatherQuality=2.f;
            PP.bOverride_AutoExposureMaxBrightness=true;
            PP.AutoExposureMaxBrightness=15.f;
            PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;
            PP.AutoExposureSpeedUp=6.0f; PP.AutoExposureSpeedDown=2.9f;
            PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.045f;
            PP.bOverride_ScreenSpaceReflectionIntensity=true; PP.ScreenSpaceReflectionIntensity=6.f;
        }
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
        bGarage=MapName.Equals(TEXT("meridian"),ESearchCase::IgnoreCase);
        bCorvid=MapName.Equals(TEXT("corvid"),ESearchCase::IgnoreCase);
        if (!bCorvid && !bGarage && !MapName.Equals(TEXT("grigny"),ESearchCase::IgnoreCase)) return false;
        const FString File=FPaths::ProjectContentDir()/TEXT("FlightData")/(MapName.ToLower()+TEXT(".json"));
        FString Json;
        if(!FFileHelper::LoadFileToString(Json,*File)) return false;
        TSharedPtr<FJsonObject> Root;
        const auto Reader=TJsonReaderFactory<>::Create(Json);
        if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid())return false;
        const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
        const auto ReadPads=[&](const TCHAR* Field,TArray<RedLineFPV::FPad>& Out)
        {
        if(!Root->TryGetArrayField(Field,Rows))return false;
        for (const auto& Entry:*Rows)
        {
            const auto& Obj=Entry->AsObject();
            RedLineFPV::FPad P;
            if(!Obj || !Obj->TryGetStringField(TEXT("name"),P.Name) || !RedLineFPV::ReadValues(Obj,TEXT("point"),P.Point)
                || !Obj->TryGetNumberField(TEXT("yaw"),P.Yaw) || !Obj->TryGetNumberField(TEXT("deck"),P.Deck))return false;
            Out.Add(P);
        }
        return !Out.IsEmpty();
        };
        if(!ReadPads(TEXT("launches"),Pads)||!ReadPads(TEXT("landingZones"),LandingZones))return false;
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
        const auto& P=CurrentPad();
        const auto Config=Sim.cfg;
        Sim.reset(Config,P.Point,P.Yaw,P.Deck);
        if(Landing!=INDEX_NONE)
        {
            Sim.pos[1]=P.Deck+Sim.radius+.015;
            Sim.motors.fill(0.);
            Sim.sticks=Sim.keys=Sim.input={};
            bNeedsIdle=true;
        }
        Memory.clear();Memory.push_back(Sim);
        TimeDebt=0; bMarked=bPlaying=bReplay=false; bPaused=true;
        OutsideTime=0.; bCut=true;
    }
    void Restore(const rl::Flight& Sample,bool bClear)
    {
        const auto Current=Sim.cfg;
        Sim=Sample; Sim.cfg=Current; Sim.refreshThrust(); Sim.setGod(Current.god);
        OutsideTime=0.; bCut=true;
        if(bClear){Memory.clear();Memory.push_back(Sim);}
        bReplay=false;bPlaying=true;bPaused=false;TimeDebt=0;
    }
    bool ZoneStep()
    {
        rl::limitAltitude(Sim.pos,Sim.vel);
        const rl::ZoneStatus Zone=ZoneFor(Sim.pos,Sim.vel);
        OutsideTime=Zone.outside?OutsideTime+rl::Tick:0.;
        if(!Zone.hard && OutsideTime+1e-8<Grace)return false;
        double Best=1.e30;
        Landing=0;
        for(int32 I=0; I<LandingZones.Num(); ++I)
        {
            const auto& P=LandingZones[I].Point;
            const double D=std::hypot(P[0]-Sim.pos[0],P[2]-Sim.pos[2]);
            if(D<Best){Best=D; Landing=I;}
        }
        Reset();
        Tell(FString::Printf(TEXT("Landed at %s  /  %s"),*CurrentPad().Name,
            Sim.cfg.usb?TEXT("Lower throttle, then resume"):TEXT("Release climb, then resume")));
        return true;
    }
    bool NeedsLowThrottle() const
    {
        if(!Sim.cfg.usb) return Landing!=INDEX_NONE && (!bPlaying || bNeedsIdle) && bClimbHeld;
        return Radio.bReady && (!bPlaying || bNeedsIdle) && Radio.Read().throttle>(Landing!=INDEX_NONE?.05:.10);
    }
    bool RequiresInputChoice() const
    {
        // Other proof scripts already provide their own artificial inputs.
        return (!bProof || (Menu.Proof && FParse::Param(FCommandLine::Get(),TEXT("RedLineReadyTest"))))
            && !GIsEditor && !Sim.cfg.usb && !bKeyboardSelected && !Radio.bReady;
    }
    bool CanStart()
    {
        if(RequiresInputChoice()){
            Tell(TEXT("Connect a USB radio or choose Fly with keyboard."));return false;
        }
        if(!bProof && !GIsEditor && !Sim.cfg.usb && !bKeyboardSelected && Radio.bReady){
            Tell(TEXT("Select a controller in Radio."));return false;
        }
        if(!Readiness.IsReady()){Tell(TEXT("Preparing the flight area. Try again when ready."));return false;}
        if(!bProof && Sim.cfg.usb && Radio.bReady && Radio.ArmButton && !Radio.Armed()){
            Tell(TEXT("Enable your simulator arm switch before launch."));
            return false;
        }
        if ((Sim.cfg.usb && !Radio.bReady) || NeedsLowThrottle())
        {
            Tell(!Sim.cfg.usb?TEXT("Release climb before starting"):Radio.bReady?TEXT("Lower throttle to continue"):TEXT("Connect your radio and open Controller."));
            return false;
        }
        bNeedsIdle=false;
        return true;
    }
    void Play()
    {
        if(Sim.crash){Tell(TEXT("Enable God mode or rewind to recover."));return;}
        if(!CanStart())return;
        if(!bPlaying){
            if(Menu.Modern)Menu.Remember(*this);
            StoreQuick();
        }
        Until=0.; bPlaying=true; bPaused=false; bReplay=false; TimeDebt=0;
    }
    void Advance(double Delta, const rl::Sticks& Stick)
    {
        const bool bLogging=PilotLog.CanCapture(Sim.cfg.usb);
        if(bLogging)PilotLog.BeginFrame(Delta,Stick,Sim.cfg.usb);
        TimeDebt+=FMath::Clamp(Delta,0.,.08);
        while(TimeDebt>=rl::Tick)
        {
            Sim.step(Stick,Solids);TimeDebt-=rl::Tick;
            if(ZoneStep())break;
            if(Sim.crash){bPaused=true;break;}
            if(Sim.steps%8==0)
            {
                Memory.push_back(Sim);
                if(Memory.size()>3601)Memory.pop_front();
            }
        }
        if(bLogging && !PilotLog.EndFrame())Tell(TEXT("Flight log stopped. Check free space."));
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
            if(!Pilot->bProofMenu)RedLineFPV::Detail=0;
        }
        else Pilot->Radio.Poll();
        Pilot->bBackdropTiming=Pilot->bProof && FParse::Param(FCommandLine::Get(),TEXT("RedLineSceneryCost"));
        Pilot->bPilotRadioProbe=!Pilot->bProof && FParse::Param(FCommandLine::Get(),TEXT("RedLineRadioCheck"));
        Pilot->MeterMap=UGameplayStatics::GetCurrentLevelName(this,true).ToLower();
        Pilot->bOldLens=Pilot->bProof && FParse::Param(FCommandLine::Get(),TEXT("RedLineBaselineOptics"));
        Pilot->bFallTiming=Pilot->bProof && Pilot->bCorvid && FParse::Param(FCommandLine::Get(),TEXT("RedLineFallClock"));
        Pilot->Configure();
        if(Pilot->bProof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineLumenTest"))) RedLineFPV::Detail=1;
        auto& Desk=Pilot->Menu;
        Desk.Proof=Pilot->bProof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineMenuV2"));
        Desk.Modern=!Pilot->bProof||Desk.Proof;
        Desk.NavProof=Desk.Proof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineRadioNavV2"));
        Desk.Beauty=Desk.Proof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineHangarShots"));
        Desk.Perf=Desk.Proof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineMenuPerf"));
        Desk.Here=Pilot->bCorvid?1:Pilot->bGarage?2:0;
        Desk.Site=Desk.Here;
        if(Desk.Proof){Pilot->Payload=35;Pilot->bPreferOwner=true;Pilot->LoadTune();}
        Pilot->Sim.cfg.usb = Pilot->Radio.bReady;
        const bool bReadyTest=Desk.Proof&&FParse::Param(FCommandLine::Get(),TEXT("RedLineReadyTest"));
        if(Desk.Modern&&(!Desk.Proof||bReadyTest)&&!RLD::Transfer.Active){
            // Dirty blocks late USB discovery from changing the visible pad or tune.
            Desk.Dirty=true;Desk.Site=Desk.Target=Desk.Here;Desk.Pad=Pilot->Pad=0;
            Pilot->bPreferOwner=true;Pilot->Payload=35;Pilot->LoadTune();
            Pilot->bNeedsIdle=Pilot->Sim.cfg.usb;
            Desk.Parent=RLD::Page::Home;Desk.Go(RLD::Page::Ready);
        }
        RedLineFPV::ApplyDetail();
        Camera->SetFieldOfView(Pilot->ViewAngle);
        Pilot->CameraSettings(*Camera,false);
        Pilot->Sim.cfg.usb=Pilot->Radio.bReady;
        if(Desk.Modern&&!Desk.Proof&&RLD::Transfer.Active){
            const auto Next=RLD::Transfer;
            RLD::Transfer={};
            if(Next.Location==Desk.Here&&Pilot->Pads.IsValidIndex(Next.Pad)){
                Desk.Site=Next.Location;Desk.Pad=Pilot->Pad=Next.Pad;Desk.Dirty=true;
                Pilot->Payload=Next.Payload;Pilot->bPreferOwner=Next.Owner;
                Pilot->Sim.cfg.frame=Next.Frame;Pilot->Sim.cfg.usb=Next.USB;
                Pilot->bKeyboardSelected=!Next.USB;Pilot->bNeedsIdle=Next.USB;
                auto& Slots=Pilot->Tuning.Book.frames[Next.Frame];
                Slots.rate=Next.Rate;Slots.feel=Next.Feel;Slots.power=Next.Power;
                Pilot->bOverlay=Next.Overlay;Desk.InitialDay=Next.Daylight;
                Pilot->Sim.cfg.god=Next.God;Pilot->Sim.cfg.assist=Next.Assist;Pilot->LoadTune();
                Desk.Switching=!Next.USB||(Pilot->Radio.bReady&&!Next.RadioId.IsEmpty()&&Next.RadioId==Pilot->Radio.Hardware);
                if(!Desk.Switching)Pilot->Tell(TEXT("Check the selected radio and lower throttle before resuming."));
                if(Pilot->bGarage){
                    Desk.Switching=false;Desk.Dirty=true;Desk.ArmLow=false;
                    Desk.Parent=RLD::Page::Home;Desk.Go(RLD::Page::Ready);
                }else{
                    Desk.Parent=RLD::Page::Pause;Desk.Go(Desk.Parent);
                }
            }
        }
        if(Pilot->bProof && Pilot->bCorvid && !Pilot->bProofMenu)
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("RedLineFields")))
            {
                TArray<AActor*> MeshActors;
                UGameplayStatics::GetAllActorsOfClass(GetWorld(),AStaticMeshActor::StaticClass(),MeshActors);
                FString Fields=TEXT("mesh,valid,always_loaded_bytes\n");
                for(auto* A:MeshActors)
                {
                    const UStaticMesh* M=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent()->GetStaticMesh();
                    if(!M||!M->GetName().StartsWith(TEXT("corvidmesh")))continue;
                    const auto* Data=M->GetRenderData();
                    const auto* DF=Data&&Data->LODResources.Num()>0?Data->LODResources[0].DistanceFieldData:nullptr;
                    Fields+=FString::Printf(TEXT("%s,%d,%d\n"),*M->GetName(),int32(DF&&DF->IsValid()),DF?DF->AlwaysLoadedMip.Num():0);
                }
                FFileHelper::SaveStringToFile(Fields,*(FPaths::ProjectSavedDir()/TEXT("fields.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
            Pilot->Route.Start();
            if(Pilot->Route.Active()){
                const auto& Line=Pilot->Route.Label;
                Pilot->Pad=Line.StartsWith(TEXT("easy"))?3:Line.StartsWith(TEXT("yard"))?0:Line.StartsWith(TEXT("north"))?4:Line.StartsWith(TEXT("tower"))?5:2;
                auto& C=Pilot->Sim.cfg; C.usb=true; C.god=C.assist=false; C.mass=750;
            }
        }
        Pilot->Reset();
        Pilot->Light.Set(GetWorld(),1);
        RedLineVerge::Install(GetWorld(),UGameplayStatics::GetCurrentLevelName(this,true).ToLower());
        if(Desk.InitialDay!=1)Pilot->Light.Set(GetWorld(),Desk.InitialDay);
        if(!Pilot->bProof)Pilot->Sound.Start(this,FlightSpeaker,FlightWave);
        SetActorLocationAndRotation(RedLineFPV::Position(Pilot->Sim.pos),RedLineFPV::Attitude(Pilot->Sim));
        UE_LOG(LogTemp,Display,TEXT("RedLineFPV initialized with %d solids and %d launches"),static_cast<int32>(Pilot->Solids.size()),Pilot->Pads.Num());
    }
    else UE_LOG(LogTemp,Error,TEXT("RedLineFPV could not load flight geometry for the open level."));
}
void ARedLineFPVPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Pilot && !Pilot->PilotLog.Stop())UE_LOG(LogTemp,Warning,TEXT("Local pilot CSV flush failed."));
    if(Pilot){
        Pilot->Menu.RememberWindow(GetWorld());
        if(Pilot->Menu.Show)Pilot->Menu.Hangar.Update(GetWorld(),Camera,Pilot->Sim,0,0,false,false);
        Pilot->Sound.Stop(FlightSpeaker.Get());
    }
    Pilot.Reset();
    Super::EndPlay(Reason);
}

void ARedLineFPVPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if (!Pilot || !Pilot->bValid || !PC || !PC->IsLocalController())return;
    auto& S=*Pilot;
    const bool bLoadTest=S.bProof && S.bGarage && FParse::Param(FCommandLine::Get(),TEXT("RedLineGarageInterlock"));
    S.Readiness.Tick(FPlatformTime::Seconds(),(!S.bProof&&!GIsEditor)||S.Route.bTiming||bLoadTest,S.Route.bTiming,S.bGarage);
    if(bLoadTest){
        static int32 Blocked=0;
        if(!S.Readiness.IsReady()){
            S.Play();
            if(!S.bPaused||S.bPlaying)UE_LOG(LogTemp,Fatal,TEXT("Launch during garage warmup"));
            ++Blocked;
        }else{
            const bool Valid=Blocked>0 && S.bPaused && !S.bPlaying;
            S.Play();
            if(!Valid||S.bPaused||!S.bPlaying)UE_LOG(LogTemp,Fatal,TEXT("Garage launch gate failed"));
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("blocked=%d elapsed=%.3f manual_start=1"),Blocked,S.Readiness.ElapsedSeconds()),*(FPaths::ProjectSavedDir()/TEXT("interlock.txt")));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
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
    const bool bFlightWasPaused=S.bPaused,bFlightWasReplay=S.bReplay;
    ON_SCOPE_EXIT
    {
        if(!S.bProof && (S.bPaused!=bFlightWasPaused || S.bReplay!=bFlightWasReplay || S.bCut)){
            if(!bFlightWasPaused && S.bPaused && S.Sim.cfg.usb)S.bNeedsIdle=true;
            S.CameraSettings(*Camera,false);
            if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
    };
    S.FrameMs=S.FrameMs>0 ? FMath::Lerp(S.FrameMs,DeltaSeconds*1000.f,.045f):DeltaSeconds*1000.f;
    FKey Activated;
    S.bClimbHeld=!S.bProof && PC->IsInputKeyDown(EKeys::W);
    bool bDeskHandled=false;
    const auto Press=[&](const FKey& Key){return Activated==Key||(!bDeskHandled&&!S.bProof&&PC->WasInputKeyJustPressed(Key));};
    const auto Axis=[PC,&S](const FKey& Up,const FKey& Down){return S.Menu.Proof?0.:double(PC->IsInputKeyDown(Up))-double(PC->IsInputKeyDown(Down));};
    const double Now=FPlatformTime::Seconds();
    if(auto* GV=GetWorld()->GetGameViewport(); GV && GV->Viewport)
        S.FrameCamera(*Camera,GV->Viewport->GetSizeXY());
    if(S.bProof && !S.bProofMenu && !S.Route.Active()){
        const bool bVisitDome=FParse::Param(FCommandLine::Get(),TEXT("RedLineProofDome"));
        const bool bVisitGarage=FParse::Param(FCommandLine::Get(),TEXT("RedLineProofGarage"));
        const bool bVisitYard=FParse::Param(FCommandLine::Get(),TEXT("RedLineProofCorvid"));
        if((bVisitDome && (S.bCorvid||S.bGarage)) || (bVisitGarage && !S.bGarage) || (bVisitYard && !S.bCorvid)){
            UGameplayStatics::OpenLevel(this,FName(bVisitDome?TEXT("/Game/Spots/grigny"):bVisitGarage?TEXT("/Game/Spots/meridian"):TEXT("/Game/Spots/corvid")));
            return;
        }
        if(S.ProofFrames++==0)FFileHelper::SaveStringToFile(UGameplayStatics::GetCurrentLevelName(this,true),*(FPaths::ProjectSavedDir()/TEXT("captured-site.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    if(S.bProof && FParse::Param(FCommandLine::Get(),TEXT("RedLineGrassCost"))){
        #include "MeadowCost.inl"
        return;
    }
    if(S.bBackdropTiming)
    {
        #include "SceneryCost.inl"
        return;
    }
    if(S.bFallTiming)
    {
        #include "FallClock.inl"
        return;
    }
    if(S.Route.Active())
    {
        S.bPlaying=true; S.bPaused=false;
        S.Route.Run(S,Now,GetWorld()->GetGameViewport()->Viewport->GetSizeXY());
        SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
        return;
    }
    if(S.bProof&&!S.bProofMenu&&!S.Menu.Proof)
    {
        static TArray<FString> Rows;
        static int32 Frame=0, Warm=150;
        static FString ProofOutput;
        const bool bPairAB=FParse::Param(FCommandLine::Get(),TEXT("RedLineLodPair"));
        const bool bDetailAB=bPairAB&&FParse::Param(FCommandLine::Get(),TEXT("RedLineLodHigh"));
        static FString TimelineAB;
        static TArray<TWeakObjectPtr<UStreamableRenderAsset>> AssetsAB;
        if(bPairAB&&Rows.IsEmpty()){
            FApp::SetFixedDeltaTime(1./60.);FApp::SetUseFixedTimeStep(true);
            auto ForceIntAB=[](const TCHAR* KeyAB,int32 TargetAB){
                auto* CV=IConsoleManager::Get().FindConsoleVariable(KeyAB);
                if(!CV)UE_LOG(LogTemp,Fatal,TEXT("Unknown CP1 console variable %s"),KeyAB);
                CV->Set(TargetAB,ECVF_SetByCode);
                if(CV->GetInt()!=TargetAB)UE_LOG(LogTemp,Fatal,TEXT("Failed to pin %s"),KeyAB);
            };
            if(bDetailAB){
                ForceIntAB(TEXT("foliage.ForceLOD"),0);
                ForceIntAB(TEXT("r.Streaming.FullyLoadUsedTextures"),1);
                ForceIntAB(TEXT("r.Streaming.UseAllMips"),1);
                auto* MinSizeAB=IConsoleManager::Get().FindConsoleVariable(TEXT("foliage.MinimumScreenSize"));
                if(MinSizeAB)MinSizeAB->Set(0.f,ECVF_SetByCode);
            }
            int32 CountAB=0,MultisAB=0,MeadowsAB=0;
            TSet<UStreamableRenderAsset*> UsedAB;
            for(TObjectIterator<UStaticMeshComponent> ItAB;ItAB;++ItAB){
                auto* ItemAB=*ItAB;
                if(ItemAB->GetWorld()!=GetWorld()||!ItemAB->IsRegistered()||!ItemAB->GetStaticMesh())continue;
                UStaticMesh* MeshAB=ItemAB->GetStaticMesh();
                UsedAB.Add(MeshAB);
                ++CountAB;
                if(MeshAB->GetNumLODs()>1)++MultisAB;
                const bool bGrassAB=ItemAB->GetOwner()&&ItemAB->GetOwner()->ActorHasTag(TEXT("RailVerge"));
                if(bGrassAB)++MeadowsAB;
                if(bDetailAB){
                    // StaticMesh uses a 1-based selector. HISM uses the zero-based foliage CVar.
                    if(!bGrassAB)ItemAB->SetForcedLodModel(1);
                    ItemAB->SetTextureForceResidentFlag(true);
                }
                TArray<UTexture*> TextureListAB;
                ItemAB->GetUsedTextures(TextureListAB,EMaterialQualityLevel::High);
                for(auto* TextureAB:TextureListAB)if(TextureAB)UsedAB.Add(TextureAB);
            }
            for(auto* ResourceAB:UsedAB){
                AssetsAB.Add(TWeakObjectPtr<UStreamableRenderAsset>(ResourceAB));
                if(bDetailAB)ResourceAB->SetForceMipLevelsToBeResident(600.f);
            }
            if(bDetailAB)IStreamingManager::Get().StreamAllResources(12.f);
            const FString SettingsAB=FString::Printf(TEXT("high=%d components=%d multilod=%d sets=%d resources=%d first_seed=45791 seed_step=311\n"),int(bDetailAB),CountAB,MultisAB,MeadowsAB,AssetsAB.Num());
            FFileHelper::SaveStringToFile(SettingsAB,*(FPaths::ProjectSavedDir()/TEXT("lod.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            TimelineAB=TEXT("frame,world_time,real_time,delta_s,active_assets,below_max,missing_levels,expired\n");
        }

        if(Rows.IsEmpty())
        {
            ProofOutput=FPaths::ProjectSavedDir();
#if WITH_EDITOR
            if(FParse::Param(FCommandLine::Get(),TEXT("RedLineLab")))
            {
                ProofOutput=FPaths::ProjectDir()/TEXT("Saved/LightingCheck");
                Warm=420;
            }
#endif
            if(!FFileHelper::LoadFileToStringArray(Rows,*(ProofOutput/TEXT("poses.csv")))||Rows.Num()<1)
            {
                UE_LOG(LogTemp,Fatal,TEXT("Missing camera trace"));
            }
            Camera->SetFieldOfView(110.f);
            UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels)
            {
                const FString File=ProofOutput/TEXT("Frames")/FString::Printf(TEXT("%04d.bgra"),Frame);
                if(((W!=1920||H!=1080)&&(W!=3440||H!=1440)&&(W!=2560||H!=1080)&&(W!=2064||H!=864))||!FFileHelper::SaveArrayToFile(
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
#if WITH_EDITOR
        if(Fields.Num()>8 && FParse::Param(FCommandLine::Get(),TEXT("RedLineLab")))
        {
            static int ChangedAt=-1;
            if(ChangedAt!=Frame)
            {
                ChangedAt=Frame;
                auto* GV=GetWorld()->GetGameViewport();
                const FString& Layer=Fields[8];
                if(Layer.StartsWith(TEXT("Cost")))
                {
                    TArray<AActor*> TestActors;
                    UGameplayStatics::GetAllActorsOfClass(GetWorld(),AStaticMeshActor::StaticClass(),TestActors);
                    int32 HiddenTrees=0,HiddenTown=0;
                    for(auto* Actor:TestActors)
                    {
                        auto* C=CastChecked<AStaticMeshActor>(Actor)->GetStaticMeshComponent();
                        if(!C || !C->GetMaterial(0))continue;
                        const FString N=C->GetMaterial(0)->GetName();
                        const bool Tree=N.Contains(TEXT("M_Corvid_Canopy"));
                        const bool Town=N.Contains(TEXT("M_Corvid_Town"));
                        if(Tree||Town)
                        {
                            const bool Hide=(Tree && Layer!=TEXT("CostAll")) || (Town && Layer==TEXT("CostBare"));
                            Actor->SetActorHiddenInGame(Hide);
                            if(Hide){if(Tree)++HiddenTrees;else ++HiddenTown;}
                        }
                    }
                    UE_LOG(LogTemp,Display,TEXT("Corvid cost %d %s hidden %d %d"),Frame,*Layer,HiddenTrees,HiddenTown);
                    Warm=193;
                }
                GV->EngineShowFlags.SetVisualizeMeshDistanceFields(false);
                GV->SetCurrentLumenVisualizationMode(NAME_None);
                GV->SetCurrentBufferVisualizationMode(NAME_None);
                GV->SetViewMode(VMI_Lit);
                if(Layer==TEXT("LightingOnly")) GV->SetViewMode(VMI_LightingOnly);
                if(Layer==TEXT("MeshDistanceFields")) GV->EngineShowFlags.SetVisualizeMeshDistanceFields(true);
                if(Layer==TEXT("LumenScene") || Layer==TEXT("SurfaceCache"))
                {
                    GV->SetViewMode(VMI_VisualizeLumen);
                    GV->SetCurrentLumenVisualizationMode(FName(*Layer));
                }
                if(Layer==TEXT("BaseColor"))
                {
                    GV->SetViewMode(VMI_VisualizeBuffer);
                    GV->SetCurrentBufferVisualizationMode(FName(TEXT("BaseColor")));
                    GV->ConsoleCommand(TEXT("r.BufferVisualizationTarget BaseColor"));
                }
                Warm=FMath::Max(Warm,105);
                UE_LOG(LogTemp,Display,TEXT("Corvid study %d %s mode %d"),Frame,*Layer,GV->ViewModeIndex);
            }
            if(Fields[8].StartsWith(TEXT("Cost")) && Warm>0 && Warm<=110)
            {
                static FString Samples;
                Samples+=FString::Printf(TEXT("%d,%s,%d,%.6f\n"),Frame,*Fields[8],Warm,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
                if(Warm==1 && Frame==Rows.Num()-1)
                    FFileHelper::SaveStringToFile(Samples,*(ProofOutput/TEXT("sample-times.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
        }
#endif
        auto V=[&](int32 N){return FCString::Atod(*Fields[N]);};
        SetActorLocationAndRotation(FVector(V(1),V(2),V(3)),FQuat(V(4),V(5),V(6),V(7)));
        if(bPairAB){
            // Time and real time back both branches of the material Time node.
            // Nothing in the interactive or benchmark paths sees this clock.
            const double ClockAB=(150.+Frame-Warm)/60.;
            GetWorld()->TimeSeconds=ClockAB;
            GetWorld()->RealTimeSeconds=ClockAB;
            if(Warm==0){
                int32 ActiveAB=0,ShortAB=0,MissingAB=0,ExpiredAB=0;
                for(const auto& RefAB:AssetsAB){
                    if(!RefAB.IsValid()){++ExpiredAB;continue;}
                    const auto& StateAB=RefAB->GetStreamableResourceState();
                    if(!StateAB.MaxNumLODs)continue;
                    ++ActiveAB;
                    if(StateAB.NumResidentLODs<StateAB.MaxNumLODs){
                        ++ShortAB;
                        MissingAB+=int32(StateAB.MaxNumLODs)-int32(StateAB.NumResidentLODs);
                    }
                }
                TimelineAB+=FString::Printf(TEXT("%d,%.9f,%.9f,%.9f,%d,%d,%d,%d\n"),Frame,GetWorld()->GetTimeSeconds(),
                    GetWorld()->GetRealTimeSeconds(),double(DeltaSeconds),ActiveAB,ShortAB,MissingAB,ExpiredAB);
                if(Frame+1==Rows.Num())
                    FFileHelper::SaveStringToFile(TimelineAB,*(ProofOutput/TEXT("lod-time.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
        }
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
        if(Test==1 && (S.Pads.Num()!=(S.bCorvid?11:8) || S.Pad!=0 || S.LandingZones.Num()!=(S.bCorvid?5:12) || S.Pads[0].Name!=(S.bCorvid?TEXT("Pad C"):S.bGarage?TEXT("East apron"):TEXT("Traverse"))))
            UE_LOG(LogTemp,Fatal,TEXT("Unexpected site launches"));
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
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineOwnerTest")) && Test>=52){
            if(Test==52 || Test==68 || Test==69 || Test==70)Activated=EKeys::Q;
            if(Test==53 && (!Config.myQuad || Config.dynamicIdleRpm!=2000 || FMath::Abs(S.Sim.mass-.8)>.00001))
                UE_LOG(LogTemp,Fatal,TEXT("Owner frame failed"));
            if(Test==53 || Test==54)Activated=EKeys::P;
            if(Test==55)Activated=EKeys::D;
            if(Test==56 && (S.Payload!=19 || FMath::Abs(S.Sim.mass-.819)>.00001))
                UE_LOG(LogTemp,Fatal,TEXT("Owner payload failed"));
            if(Test==57)Activated=EKeys::I;
            if(Test>=58 && Test<=66)Activated=EKeys::D;
            if(Test==67){
                if(S.Payload!=0 || FMath::Abs(S.Sim.mass-.8)>.00001)UE_LOG(LogTemp,Fatal,TEXT("Camera reset failed"));
                S.Payload=35;S.LoadTune();S.Reset();S.bOwnerInfo=true;
                if(FMath::Abs(S.Sim.mass-.835)>.00001)UE_LOG(LogTemp,Fatal,TEXT("Ready mass failed"));
                FScreenshotRequest::RequestScreenshot(false);
            }
            if(Test==72){
                if(Config.myQuad || Config.frame!=1 || FMath::Abs(S.Sim.mass-.75)>.00001 || S.Sim.activePower()!=1)
                    UE_LOG(LogTemp,Fatal,TEXT("Fleet return failed"));
                FFileHelper::SaveStringToFile(TEXT("My quad, idle, payload and fleet return passed"),*(FPaths::ProjectSavedDir()/TEXT("owner-check.txt")));
                FPlatformMisc::RequestExit(false);
                return;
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
        if(Test==101 && (S.Sim.activePower()!=1 || !Config.sag || Config.profile!=2 || S.Blur!=1 || S.ViewAngle!=110.f || S.Sim.tilt()!=30 || S.Light.Look!=1 || RedLineFPV::Detail!=0 || S.Pad!=0))
            UE_LOG(LogTemp,Fatal,TEXT("Wrong practice defaults"));
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineControllerTest"))){
            if(Test==102 || Test==106)Activated=EKeys::F7;
            if(Test==104){
                if(!S.bControllers)UE_LOG(LogTemp,Fatal,TEXT("Controller settings did not open"));
                FScreenshotRequest::RequestScreenshot(false);
            }
            if(Test==108 && S.bControllers)UE_LOG(LogTemp,Fatal,TEXT("Controller settings did not close"));
        }
        if(Test==114)
        {
            S.Sim.pos={12,122,0}; S.Sim.vel={0,12,0};
        }
        if(Test==115 && (S.Sim.pos[1]>rl::PracticeCeiling || S.bPaused || S.Sim.crash))
            UE_LOG(LogTemp,Fatal,TEXT("Ceiling test failed"));
        if(Test==116)
        {
            S.Sim.pos={S.bCorvid?-164.:-153.,29,0};S.Sim.vel={-8,0,0};
            if(!S.ZoneFor(S.Sim.pos,S.Sim.vel).warning)
                UE_LOG(LogTemp,Fatal,TEXT("No zone alert"));
        }
        if(Test==122){S.Sim.pos={S.bCorvid?352.:159.,28,0};S.Sim.vel={0,0,0};}
        if(Test==127)
        {
            if(S.OutsideTime<=0 || S.bPaused)UE_LOG(LogTemp,Fatal,TEXT("No recovery timer"));
            // Run the same zone handler at full solver resolution. Even a fast
            // excursion must allow re-entry until the final grace tick.
            S.OutsideTime=0.;
            S.Sim.pos={365.,28.,0.};
            for(int I=1; I<int(S.Grace/rl::Tick); ++I)
                if(S.ZoneStep())UE_LOG(LogTemp,Fatal,TEXT("Returned early"));
            S.Sim.pos={S.bCorvid?348.:157.,28.,0.};
            if(S.ZoneStep() || S.OutsideTime!=0.)UE_LOG(LogTemp,Fatal,TEXT("Re-entry failed"));
            Config.usb=true;
            S.Radio.Device=0; S.Radio.bReady=true;
            for(int32 I=1;I<4;++I)S.Radio.Axis[I]={I,0.,1.,-1.};
            S.Radio.Axis[0]={0,-1.,1.,-1.};
            S.Radio.Raw[0]=1.;
            S.Sim.pos={S.bCorvid?355.:220.,28.,0.};
            S.OutsideTime=S.Grace-rl::Tick;
            if(!S.ZoneStep() || S.bPlaying || !S.bPaused || S.Landing!=0 || S.Memory.size()!=1 ||
               S.Sim.vel!=rl::Vec3{} || S.Sim.motors!=rl::Vec4{} || !S.NeedsLowThrottle())
                UE_LOG(LogTemp,Fatal,TEXT("Landing failed"));
            Activated=EKeys::Enter;
        }
        if(Test==128)
        {
            if(!S.bPaused || S.bPlaying)UE_LOG(LogTemp,Fatal,TEXT("High throttle bypass"));
            Activated=EKeys::R;
        }
        if(Test==129 && (!S.bPaused || S.bPlaying))UE_LOG(LogTemp,Fatal,TEXT("Restart bypass"));
        if(Test==130)
        {
            S.Radio.Raw[0]=-1.;
            if(S.NeedsLowThrottle() || !S.bPaused)UE_LOG(LogTemp,Fatal,TEXT("Idle gate failed"));
            Activated=EKeys::Enter;
        }
        if(Test==131)
        {
            if(!S.bPlaying || S.bPaused)UE_LOG(LogTemp,Fatal,TEXT("Low throttle launch failed"));
            S.Radio.Disconnect(); Config.usb=false; S.Landing=INDEX_NONE;
            S.Reset(); S.Play(); S.Advance(.075,{});
            S.Until=0;
            UE_LOG(LogTemp,Display,TEXT("Boundary tests passed"));
        }
        if(Test==136||Test==141||Test==143)Activated=EKeys::M;
        if(Test==139&&(S.Blur!=2 || !S.bPlaying))UE_LOG(LogTemp,Fatal,TEXT("Blur cycle failed"));
        if(Test==145 && S.Blur!=1)UE_LOG(LogTemp,Fatal,TEXT("Shutter restore failed"));
        if(Test==219||Test==224)Activated=EKeys::K;
        if(Test==220&& (S.Sim.activePower()!=0 || S.Sim.mass!=.75 || !Config.sag))
            UE_LOG(LogTemp,Fatal,TEXT("Freestyle motor isolation failed"));
        if(Test==225&& (S.Sim.activePower()!=1 || S.Sim.mass!=.75 || !Config.sag))
            UE_LOG(LogTemp,Fatal,TEXT("Race motor isolation failed"));
        if(Test==220||Test==222)Activated=EKeys::O;
        if(Test==221&&Config.sag)UE_LOG(LogTemp,Fatal,TEXT("Pack load toggle failed"));
        if(Test==223&&!Config.sag)UE_LOG(LogTemp,Fatal,TEXT("Pack load restore failed"));
        if(Test==226||Test==228||Test==230)Activated=EKeys::P;
        if(Test>=227 && Test<=231){
            const int32 Slot=((Test-227)/2+1)%3;
            if(S.Tuning.Book.frames[1].rate!=Slot || S.Sim.activePower()!=1 || S.Sim.mass!=.75 || !Config.sag)
                UE_LOG(LogTemp,Fatal,TEXT("Rates changed motors or mass"));
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineTuneTest")) && Test>=233 && Test<=239)
        {
            if(Test==233){
                S.Tuning.Open(Config.frame);
                const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
                FString User;
                if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User)||!FPaths::GetCleanFilename(User).StartsWith(TEXT("TestTune-"))||
                   !FPaths::IsUnderDirectory(Dir,FPaths::ConvertRelativePathToFull(User)))
                    UE_LOG(LogTemp,Fatal,TEXT("Require isolated test directory"));
                auto Probe=rl::tune::defaultsBook();
                Probe.frames[1].rates[2].name="Probe";
                Probe.frames[1].feels[2].feel.boost=9;
                Probe.frames[1].feels[2].feel.boostHz=21;
                S.Tuning.Select(2);
                S.Tuning.Row=6;
                S.Tuning.Edit(1,1);
                if(S.Tuning.Data().power!=0)UE_LOG(LogTemp,Fatal,TEXT("Motor switch failed"));
                S.Tuning.Edit(-1,1);
                if(S.Tuning.Data().power!=1)UE_LOG(LogTemp,Fatal,TEXT("Motor restore failed"));
                Probe.frames[1].rates[2].rates.axis[0].max=91;
                if(FParse::Param(FCommandLine::Get(),TEXT("RedLineReadTune"))){
                    S.Tuning.Load();
                    if(S.Tuning.bDamaged || rl::tune::saveBook(S.Tuning.Book)!=rl::tune::saveBook(Probe))
                        UE_LOG(LogTemp,Fatal,TEXT("Profile persistence failed"));
                }else if(IFileManager::Get().FileExists(*FTunePanel::File())||!S.Tuning.Write(Probe))UE_LOG(LogTemp,Fatal,TEXT("Profile write failed"));
            }
            if(Test==233||Test==235||Test==237){S.Tuning.Select((Test-233)/2);FScreenshotRequest::RequestScreenshot(false);}
            if(Test==239)S.Tuning.bOpen=false;
            return;
        }
        if(Test==96||Test==101||Test==124||Test==129||Test==134||Test==160||Test==188||Test==210||Test==232)
            FScreenshotRequest::RequestScreenshot(false);
        if(Test==110||Test==250)Activated=EKeys::Enter;
        if(Test==132||Test==171||Test==198||Test==218)Activated=EKeys::Escape;
        if(Test==150)Activated=EKeys::V;
        if(Test==180||Test==241)Activated=EKeys::X;
        static int32 Trips=0;
        if(Test==241 && Trips<3 && FParse::Param(FCommandLine::Get(),TEXT("RedLineSwitchTest")))
        {
            ++Trips;
            Activated=EKeys::N;
        }
        if(Test==204)Activated=EKeys::Left;
        if(Test==207)Activated=EKeys::Up;
        if(Test==211)Activated=EKeys::Escape;
        if(Test==225)Activated=EKeys::Tab;
        if(Test>=233 && Test<=239)Activated=EKeys::Tab;
        if(Test>=234 && Test<=240 && !FParse::Param(FCommandLine::Get(),TEXT("RedLineTuneTest")) && S.Pad!=(Test-232)%S.Pads.Num())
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
        const bool Menu=S.bPaused&&(!S.bReplay||S.Menu.Modern)&&!S.Menu.Proof;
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
    if (!S.bProofMenu&&!S.Menu.Proof&&(S.Radio.Device!=INDEX_NONE || Scan))
    {
        if(Scan)S.NextDetection=Now+.35;
        const bool WasCalibrating=S.Radio.Stage>=0;
        const double PollStarted=S.PilotLog.Active()?FPlatformTime::Seconds():0.;
        const bool bPolled=S.Radio.Poll(Scan);
        if(S.bSetupDeferred&&(!bPolled||S.Radio.bReady||S.Radio.Stage>=0||S.DeferredConnection!=S.Radio.Connection)){
            S.bSetupDeferred=false;S.DeferredConnection.Reset();
        }
        const bool bDropped=S.CheckReceiver(Now);
        if(!bPolled){S.Nav.clear();S.RadioSetup.clear();S.bConfirmForget=false;}
        if(bPolled && S.Radio.bReady && S.Radio.bLoaded && !S.Tuning.bOpen && !S.bExitPrompt && S.bPaused && !S.bReplay){
            S.Radio.bLoaded=false;
            const bool Changed=S.PreviousRadio!=S.Radio.Hardware;
            S.PreviousRadio=S.Radio.Hardware;
            if(!S.bKeyboardSelected && (!S.bPlaying || Config.usb)){
                Config.usb=true;
                S.bNeedsIdle=true;
                if(Changed){
                    if(S.Menu.Modern){
                        if(!S.bPlaying&&S.Menu.Parent==RLD::Page::Home&&S.Menu.View!=RLD::Page::Edit){
                            S.Menu.RestoreQuick(S);S.Reset();
                        }
                    }
                    else if(S.Radio.Quick.Valid && S.bCorvid)S.LoadQuick();
                    else S.Reset();
                }
            }
            S.Tell(S.Radio.Label()+(S.Radio.bRecovered?TEXT("   /   Backup restored"):TEXT(" · profile loaded")));
            S.Until=Now+3.;
        }
        if(bPolled && Config.usb && S.Radio.bReady){
            const double Hz=S.Radio.ReportHz();
            Config.rcSampleHz=Hz>0.?FMath::Clamp(FMath::RoundToInt(Hz),10,1000):120;
            if(!S.bPaused && S.Radio.ArmButton && !S.Radio.Armed()){
                S.bPaused=true;S.bNeedsIdle=true;S.bReplay=false;S.TimeDebt=0;
                S.Tell(TEXT("Simulator arm switch off. Re-arm, lower throttle and resume."));
                return;
            }
        }
        if(bPolled && S.PilotLog.Active())S.PilotLog.StampPoll(PollStarted,FPlatformTime::Seconds());
        if (!bPolled&&(Config.usb||WasCalibrating)&&(!S.Menu.Modern||!S.bPaused||WasCalibrating||S.Menu.SpinAt>=0||S.Menu.Switching||S.Menu.InFlight))
        {
            S.Menu.CancelLaunch();
            if(bDropped)S.Tell(TEXT("Radio disconnected"));
            Config.rcSampleHz=120;
            S.bNeedsIdle=true;
            S.bPaused=true; S.bReplay=false; S.TimeDebt=0;
            if(WasCalibrating)S.Tell(TEXT("USB disconnected. Calibration stopped."));
            return;
        }
    }
    if(S.bPaused && !S.bReplay && !S.bKeyboardSelected && !S.bExitPrompt && !S.Tuning.bOpen && !S.bControllers && !S.bSetupDeferred && S.Radio.NeedsCalibration())
    {
        S.Menu.CancelLaunch();S.bConfirmForget=false;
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
    if(!S.bProofMenu&&!S.Menu.Proof&&((View && !View->HasFocus()) || (!View && !FApp::HasFocus())))
    {
        S.Nav.clear();S.RadioSetup.clear();S.Menu.CancelLaunch();S.bConfirmForget=false;
        if(Config.usb && (!S.bPaused || S.bReplay))S.bNeedsIdle=true;
        S.bPaused=true; S.bReplay=false; S.TimeDebt=0; S.bCut=true;
        return;
    }
    using NavEvent=RedLineNav::Action;
    using NavPage=RedLineNav::Page;
    auto RC=NavEvent::Noop;
    if(!S.bProof && S.Radio.bReady && S.Radio.Stage<0)
    {
        S.RadioSetup.clear();
        const auto Page=S.bExitPrompt?NavPage::Quit:S.Tuning.bOpen?
            (S.Tuning.bName?NavPage::Name:NavPage::Tune):S.bReplay?NavPage::Replay:
            S.bPaused?NavPage::Menu:NavPage::Flight;
        RC=S.Nav.poll(Page,S.Radio.Read(),Now);
        if(RC==NavEvent::Enable){
            S.NavKey=EKeys::F2;S.Menu.Keyboard=true;
            if(Page==NavPage::Flight){
                S.bPaused=true;S.bNeedsIdle=Config.usb;S.TimeDebt=0.;S.bCut=true;
                return;
            }
        }
        if(!S.Menu.Modern && Page==NavPage::Menu && S.Nav.active && !S.bControllers)S.MenuAction(RC,Activated);
        if(Page==NavPage::Quit){
            if(RC==NavEvent::Back)Activated=EKeys::Escape;
            if(RC==NavEvent::Select)Activated=EKeys::Enter;
        }
        if(Page==NavPage::Replay&&!S.Menu.Modern){
            if(RC==NavEvent::Back || RC==NavEvent::Select)Activated=EKeys::Escape;
            if(RC==NavEvent::Right || RC==NavEvent::Left)Activated=EKeys::Tab;
        }
    }
    else if(!S.Menu.NavProof)S.Nav.clear();
if(S.Menu.Modern){
    auto& M=S.Menu;
    using Pg=RLD::Page;
    using A=RLD::Action;
    auto& T=S.Tuning;
    auto& D=T.Data();
    M.OpenDisplay(GetWorld());
    if(S.bPaused&&!S.bReplay&&Now>M.SaveAt){M.SaveAt=Now+2.;M.RememberWindow(GetWorld());}
    if(!S.bPaused&&!S.bReplay){
        M.InFlight=true;
        if(M.Show){M.Hangar.Update(GetWorld(),Camera,S.Sim,0,0,false,false);M.Show=false;}
        if(!S.bProof&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)){S.bPaused=true;S.TimeDebt=0;S.bCut=true;}
    }
    if(S.bPaused&&M.InFlight){M.InFlight=false;M.Parent=Pg::Pause;M.Go(Pg::Pause);}
    if(S.Radio.Stage>=0&&M.View!=Pg::Calibrate){
        S.bReturnToReady=M.View==Pg::Ready;M.Go(Pg::Calibrate);
    }
    if(S.Radio.Stage<0&&M.View==Pg::Calibrate){
        M.Go(S.bReturnToReady?Pg::Ready:Pg::Radio);S.bReturnToReady=false;
    }
    if(S.bReplay&&M.View!=Pg::Replay)M.Go(Pg::Replay);
    if(!S.bReplay&&M.View==Pg::Replay)M.Go(Pg::Practice);
    int32 Id=0;
    bool Tap=!S.bProof&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool Hold=!S.bProof&&PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if(!S.bProof&&(S.bPaused||S.bReplay)){
        float X=-1,Y=-1;
        if(PC->GetMousePosition(X,Y)){
            if(M.Drag&&Hold){
                M.Yaw+=.36f*(X-M.MouseX);M.Pitch=FMath::Clamp(M.Pitch+.28f*(Y-M.MouseY),-108.f,66.f);
            }
            if(X!=M.MouseX||Y!=M.MouseY)M.Keyboard=false;
            M.MouseX=X;M.MouseY=Y;
        }else{M.Drag=false;M.Slider=0;M.MouseX=M.MouseY=-1;Tap=false;}
    }
    if(M.Proof){
        if(FParse::Param(FCommandLine::Get(),TEXT("RedLineRadioV2"))){S.SimulatedReceiverTest();return;}
        #include "DeskProof.inl"
    }
    if(S.bPaused||S.bReplay){
        if(RC!=NavEvent::Noop)M.Keyboard=true;
        if(S.bConfirmForget&&(M.View!=Pg::Radio||M.ForgetHash!=S.Radio.Hardware))S.bConfirmForget=false;
        auto Go=[&](Pg P){M.Go(P);S.Nav.stop();};
        auto Commit=[&](){
            M.Dirty=true;S.LoadTune();S.Reset();S.SavePractice();
            if(!S.bProof&&!T.Write(T.Book))S.Tell(TEXT("Could not save the tune."));
        };
        auto Choose=[&](int32 Which){
            S.bPreferOwner=Which==0;Config.frame=Which==0?1:Which-1;
            M.Pitch=M.Yaw=0;M.Zoom=1;Commit();
        };
        auto Fly=[&](){
            if(!S.CanStart())return;
            M.SpinAt=Now;M.Spin=.01f;M.Sample=0;
        };
        auto Spin=[&](){
            const bool Show=!S.bReplay&&(M.Beauty||M.View==Pg::Home||M.View==Pg::Drone||M.View==Pg::Inspect||
                M.View==Pg::Power||M.View==Pg::Payload||M.View==Pg::Profiles||M.SpinAt>=0);
            if(Show||M.Show)M.Hangar.Update(GetWorld(),Camera,S.Sim,M.Yaw,M.Pitch,Show,M.View!=Pg::Home,M.Zoom,M.Spin,M.Pose);
            M.Show=Show;
        };
        if(M.SpinAt>=0.){
            if(Press(EKeys::Escape)||RC==NavEvent::Back||(!S.bProof&&Config.usb&&
                (!S.Radio.bReady||S.Radio.Read().throttle>.10||(S.Radio.ArmButton&&!S.Radio.Armed())))){
                M.CancelLaunch();S.bNeedsIdle=Config.usb;S.Tell(TEXT("Launch canceled. Check throttle and arm switch."));return;
            }
            M.Spin=FMath::Clamp(float((Now-M.SpinAt)/.46),0.f,1.f);
            if(M.Proof)M.Spin=FMath::Min(1.f,float(++M.Sample)/28.f);
            Spin();
            if(M.Spin<1.f)return;
            M.SpinAt=-1;M.Spin=0;
            if(!S.CanStart())return;
            M.Hangar.Update(GetWorld(),Camera,S.Sim,0,0,false,false);M.Show=false;
            if(M.Site!=M.Here){
                if(!S.bProof){
                    const auto& Slots=T.Book.frames[Config.frame];
                    RLD::Transfer={true,Config.usb,M.Site,M.Pad,Config.frame,S.Payload,S.bPreferOwner,Config.god,Config.assist,
                        Slots.rate,Slots.feel,Slots.power,S.Light.Look,S.bOverlay,S.Radio.Hardware};
                    S.SavePractice();
                    UGameplayStatics::OpenLevel(this,FName(*FString::Printf(TEXT("/Game/Spots/%s"),RLD::Map(M.Site))));
                }
                return;
            }
            S.Pad=M.Pad; S.Landing=INDEX_NONE; S.Reset(); S.Play();M.InFlight=!S.bPaused;
            SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
            return;
        }
        if(M.Switching){
            M.Switching=false;
            if(S.CanStart())S.Play();
            M.InFlight=!S.bPaused;return;
        }
        const int32 Wheel=int32(Press(EKeys::MouseScrollUp))-int32(Press(EKeys::MouseScrollDown));
        const bool Over=M.Turn.Hit(M.MouseX,M.MouseY)&&M.Turn.W>0;
        if(!Hold)M.Drag=false;
        if(Tap&&Over)M.Drag=true;
        if(Over&&Wheel)M.Zoom=FMath::Clamp(M.Zoom+.12f*Wheel,.65f,2.5f);
        if(M.View==Pg::Inspect&&S.Radio.bReady&&!S.bProof){
            const auto Stick=S.Radio.Read();
            M.Yaw+=float(Stick.roll)*DeltaSeconds*145.f;
            M.Pitch=FMath::Clamp(M.Pitch+float(Stick.pitch)*DeltaSeconds*85.f,-108.f,66.f);
            if(std::abs(Stick.yaw)<.77)M.Zoom=FMath::Clamp(M.Zoom+float(Stick.yaw)*DeltaSeconds,.65f,2.5f);
        }
        Spin();
        M.Hot=0;
        for(int32 I=0;I<M.Hits.Num();++I){
            const auto& H=M.Hits[I];
            if(H.Hit(M.MouseX,M.MouseY)){
                M.Hot=H.Id;if(Tap){Id=H.Id;M.Selected=I;M.Keyboard=false;}
                break;
            }
        }
        const bool Typing=M.View==Pg::Edit;
        const bool Back=Press(EKeys::Escape)||RC==NavEvent::Back;
        const bool Select=Press(EKeys::Enter)||RC==NavEvent::Select;
        const int32 Dir=int32(Press(EKeys::Right)||RC==NavEvent::Right)-int32(Press(EKeys::Left)||RC==NavEvent::Left);
        int32 Move=int32(Press(EKeys::Down)||RC==NavEvent::Down)-int32(Press(EKeys::Up)||RC==NavEvent::Up);
        if(!Over&&Wheel){
            if(M.View==Pg::Pads)Id=Wheel>0?A::Previous:A::Next;
            else Move=-Wheel;
        }
        if(M.View==Pg::Inspect&&(RC==NavEvent::Up||RC==NavEvent::Down))Move=0;
        if(Move&&!M.Hits.IsEmpty()){
            M.Selected=FTunePanel::Cycle(M.Selected,Move,M.Hits.Num());M.Keyboard=true;
        }
        if(Select)Id=Typing&&Press(EKeys::Enter)?A::Accept:M.Focus();
        if(Back)Id=A::Back;
        if(Dir&&!Typing&&M.Focus()>=A::Field0&&M.Focus()<A::Field0+8)Id=M.Focus();
        if(S.Radio.Stage<0&&!S.bReplay&&!Typing&&M.View!=Pg::Exit&&(!T.bOpen||!S.bProof)){
            if(Press(EKeys::F7)&&!T.bOpen)Id=A::Radio;
            if(Press(EKeys::F2))Id=A::Tune;
            if(Press(EKeys::F3)&&T.bOpen)Id=A::Rename;
            if(Press(EKeys::F4)&&T.bOpen)Id=A::Copy;
            if(Press(EKeys::F5))Id=A::Reset;
            if(Press(EKeys::F6))Id=A::Classic;
            if(!T.bOpen){
                if(Press(EKeys::X))Id=A::Exit;
                if(Press(EKeys::N))Id=A::Levels;
                if(Press(EKeys::C))Id=A::Setup;
                if(M.View==Pg::Radio&&Press(EKeys::F9))Id=A::Forget;
                if(Press(EKeys::SpaceBar))Id=M.Parent==Pg::Home?A::Launch:A::Resume;
                if(Press(EKeys::R))Id=M.Parent==Pg::Home?A::Launch:A::Restart;
            }
            if(T.bOpen&&Press(EKeys::One))Id=A::Rates;
            if(T.bOpen&&Press(EKeys::Two))Id=A::Feel;
            if(T.bOpen&&Press(EKeys::Three))Id=A::Throttle;
            if(!S.bProof&&PC->IsInputKeyDown(EKeys::LeftControl)&&T.bOpen){
                if(Press(EKeys::C))Id=A::Export;
                if(Press(EKeys::V))Id=A::Paste;
            }
        }
        if(M.Track.W>0&&((Tap&&M.Track.Hit(M.MouseX,M.MouseY))||M.Slider)){
            M.Slider=Hold?1:0;
            M.Num=FMath::RoundToInt(FMath::Lerp(float(M.Lower),float(M.Upper),
                FMath::Clamp((M.MouseX-M.Track.X)/M.Track.W,0.f,1.f)));
            M.Typed.Reset();Id=A::None;
        }
        if(Typing&&M.Field!=A::Rename){
            const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            const FKey Nums[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            for(int32 I=0;I<10;++I)if((Press(Keys[I])||Press(Nums[I]))&&M.Typed.Len()<6)M.Typed+=FString::FromInt(I);
            if(Press(EKeys::Hyphen)&&M.Lower<0&&M.Typed.IsEmpty())M.Typed=TEXT("-");
            if(Press(EKeys::BackSpace)&&M.Typed.Len())M.Typed.LeftChopInline(1);
            if(!M.Typed.IsEmpty()&&M.Typed!=TEXT("-"))M.Num=FMath::Clamp(FCString::Atoi(*M.Typed),M.Lower,M.Upper);
            const int32 Step=Dir+int32(Id==A::Add)-int32(Id==A::Delete);
            if(Step){M.Typed.Reset();M.Num=FMath::Clamp(M.Num+Step,M.Lower,M.Upper);}
            if(Id==A::Add||Id==A::Delete||Id==0)return;
        }
        if(Typing&&M.Field==A::Rename){
            if(!S.bProof&&Id==0){
                T.Input(PC,S.Nav,RC,S.Radio.bReady,Now);
                if(!T.bName)Go(Pg::More);
            }
            if(Id==A::Delete&&!T.Name.IsEmpty())T.Name.LeftChopInline(1);
            if(Id==A::Reset){T.Name.Reset();M.Letter=0;return;}
            if(Id==A::Add&&T.Name.Len()<18)T.Name.AppendChar(FTunePanel::KeyText(M.Letter)[0]);
            if(Dir||Id==A::Previous||Id==A::Next)M.Letter=(M.Letter+(Dir?Dir:Id==A::Next?1:-1)+62)%62;
            if(Id==A::Accept){T.Rename();if(!T.bName)Go(Pg::More);}
            if(Id==A::Back){T.bName=false;Go(Pg::More);}
            return;
        }
        if(M.View==Pg::Exit&&Id!=A::Quit&&Id!=A::Back&&!(M.Parent==Pg::Pause&&Id==A::Return))return;
        if((Id&&Id!=A::Forget)||Move)S.bConfirmForget=false;
        if(RC!=NavEvent::Noop&&(Id==A::Launch||Id==A::Resume||Id==A::Restart||Id==A::Recall||
            Id==A::Rewind||(Id==A::God&&S.Sim.crash)||(Id==A::Back&&M.View==Pg::Pause))){
            if(!Config.usb){S.Tell(TEXT("Choose USB radio in Controller before launching from the sticks."));return;}
            S.bNeedsIdle=true;
        }
        bDeskHandled=Id!=0;
        if(M.View==Pg::Calibrate){
            if(Id==A::Back)Activated=EKeys::Escape;
            if(Id==A::Confirm)Activated=EKeys::Enter;
            if(Id==A::Preset)Activated=EKeys::P;
            if(Id==A::Bind)Activated=EKeys::B;
            if(Id==A::Switch)Activated=EKeys::Tab;
        }else if(S.bReplay){
            if(Id==A::Back)Activated=EKeys::Escape;
            if(Id==A::Speed||Dir)Activated=EKeys::Tab;
        }else{
            #include "DeskActions.inl"
        }
    }
}

    if(S.bPaused && !S.bExitPrompt && !S.bReplay && !S.Tuning.bOpen && S.Radio.Stage<0){
        if(Press(EKeys::F7)){
            S.bControllers=!S.bControllers;
            S.ControllerRow=0;S.bConfirmForget=false;
            return;
        }
        if(S.bControllers){
            if(Press(EKeys::Escape)||RC==NavEvent::Back){
                S.bControllers=S.bConfirmForget=false;return;
            }
            if(RC==NavEvent::Down || Press(EKeys::Down))S.ControllerRow=(S.ControllerRow+1)%5;
            if(RC==NavEvent::Up || Press(EKeys::Up))S.ControllerRow=(S.ControllerRow+4)%5;
            const int32 Choice=(RC==NavEvent::Select || Press(EKeys::Enter))?S.ControllerRow:
                Press(EKeys::Tab)?0:Press(EKeys::C)?1:Press(EKeys::B)?2:Press(EKeys::F9)?3:Press(EKeys::BackSpace)?4:-1;
            if(Choice<0)return;
            if(Choice!=3)S.bConfirmForget=false;
            if(Choice==4){S.bControllers=false;return;}
            if(Choice==0){
                if(S.Radio.NextController()){
                    S.Nav.clear();S.PreviousRadio.Reset();S.bNeedsIdle=true;
                    S.bKeyboardSelected=false; Config.usb=false;
                    S.Reset();
                    S.Tell(TEXT("Controller selected."));
                }else S.Tell(TEXT("No other controller connected."));
            }else if(S.Radio.Device==INDEX_NONE)S.Tell(TEXT("Connect a USB controller first."));
            else if(Choice==1){
                S.bControllers=false;S.bKeyboardSelected=false;S.bNeedsIdle=true;
                S.Radio.BeginCalibration();
            }else if(!S.Radio.bReady)S.Tell(TEXT("Complete calibration first."));
            else if(Choice==2){
                S.bNeedsIdle=true;
                if(!S.Radio.BindArm())S.Tell(TEXT("Could not bind. Hold one switch or release all."));
                else S.Tell(S.Radio.ArmButton?TEXT("Simulator arm switch saved."):TEXT("Launch by menu only."));
            }else if(Choice==3){
                if(!S.bConfirmForget){S.bConfirmForget=true;return;}
                S.bConfirmForget=false;
                if(S.Radio.Forget()){
                    S.bControllers=false;S.bKeyboardSelected=false;S.bNeedsIdle=true;
                    S.PreviousRadio.Reset();Config.usb=false;S.Reset();
                    S.Tell(TEXT("Profile forgotten. Set up this device again."));
                }else S.Tell(TEXT("Could not forget this profile."));
            }
            return;
        }
    }
    if(!S.bProof && !S.Tuning.bOpen && Press(EKeys::F8))
    {
        if(S.PilotLog.Active())
            S.Tell(S.PilotLog.Stop()?TEXT("Saved to %LOCALAPPDATA%/RedLineFPV/PilotLogs"):
                TEXT("Pilot log could not be saved completely."));
        else if(!S.bExitPrompt && S.Radio.Stage<0 && !S.bReplay)
            S.Tell(S.PilotLog.Start()?TEXT("Recording locally. Stop in Practice tools."):
                TEXT("Cannot create local log. Check free space."));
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
        const auto Setup=S.bProof?RedLineNav::Setup::Result::Wait:
            S.RadioSetup.poll(S.Radio.Stage,S.Radio.Raw,S.Radio.Rest,S.Radio.Axis,S.Radio.bAmbiguous,Now);
        if(S.Radio.Stage==0 && S.Radio.ControllerCount>1 && Press(EKeys::Tab)){
            if(S.Radio.NextController()){
                S.RadioSetup.clear();S.Nav.clear();S.PreviousRadio.Reset();
                S.bKeyboardSelected=false;Config.usb=false;S.bNeedsIdle=true;S.Reset();
                if(S.Radio.NeedsCalibration())S.Radio.BeginCalibration();
            }
            return;
        }
        if(S.Radio.Stage==0 && Press(EKeys::B)){
            if(S.Radio.BindArm())S.Radio.Status=S.Radio.ArmButton?TEXT("Arm switch selected. Confirm setup."):TEXT("Menu launch only.");
            return;
        }
        if(Press(EKeys::Escape)||Press(EKeys::C)||Setup==RedLineNav::Setup::Result::Cancel)
        {
            S.RadioSetup.clear();
            S.Radio.Disconnect();
            if(!S.bProof)S.Radio.Poll(true);
            // Cancel returns to the saved radio where possible. An unknown
            // radio must be calibrated before USB flight. Allow deliberate
            // keyboard use without re-opening setup on each paused frame.
            S.bKeyboardSelected=S.bProof;
            Config.usb=S.Radio.bReady;S.bNeedsIdle=Config.usb;
            S.bSetupDeferred=S.Radio.NeedsCalibration();
            if(S.bSetupDeferred)S.DeferredConnection=S.Radio.Connection;
            S.Reset();
            S.Tell(Config.usb?TEXT("Saved radio restored. Check throttle."):
                TEXT("Calibration canceled. Choose a radio or keyboard."));
        }
        else if(Press(EKeys::P) && S.Radio.Stage==0 && S.Radio.HasPreset()){
            if(S.Radio.ConfirmPreset()){
                S.bKeyboardSelected=false;S.bNeedsIdle=true;Config.usb=true;S.Reset();S.RadioSetup.clear();
                S.PreviousRadio=S.Radio.Hardware;
                S.Tell(TEXT("Preset applied. Verify all four bars before flight."));
            }else S.Tell(TEXT("Center sticks and lower throttle, or choose Capture position."));
        }
        else if(Press(EKeys::Enter)||Setup==RedLineNav::Setup::Result::Capture)
        {
            S.Radio.Capture();
            if(S.Radio.bReady){S.PreviousRadio=S.Radio.Hardware;S.bKeyboardSelected=false;S.bNeedsIdle=true;Config.usb=true;S.Reset();S.Tell(S.Radio.bPersistent?TEXT("USB calibration saved"):TEXT("Calibrated for this connection"));}
        }
        return;
    }
    if(S.Tuning.bOpen)
    {
        const bool Ready=S.Radio.bReady && !S.bProof;
        if(S.Tuning.Input(PC,S.Nav,RC,Ready,Now)==2){
            S.LoadTune();S.SavePractice();S.Reset();
            S.Tell(TEXT("Tuning saved. Check throttle before starting."));
        }
        return;
    }
    if(S.bPaused&&!S.bReplay&&Press(EKeys::F2)){
        if(Config.myQuad){S.bOwnerInfo=!S.bOwnerInfo;return;}
        S.Tuning.Open(Config.frame,S.Nav.active);return;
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
            if(S.ZoneFor(A.pos).outside && !S.ZoneFor(B.pos).warning)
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
    if(Press(EKeys::B)&&!S.bPaused&&!S.ZoneFor(S.Sim.pos).outside){S.Marker=S.Sim;S.bMarked=true;S.Tell(TEXT("Position marked"));}
    if(Press(EKeys::F)&&S.bMarked&&S.CanStart())S.Restore(S.Marker,true);
    if(Press(EKeys::T)&&S.Memory.size()>2&&S.CanStart())
    {
        S.Memory.resize(S.Memory.size()>180?S.Memory.size()-180:1);
        S.Restore(S.Memory.back(),false);
    }
    if(Press(EKeys::R)){
        if(S.Menu.Modern)S.Landing=INDEX_NONE;
        S.Reset(); S.Play();
    }
    if(Press(EKeys::SpaceBar)||Press(EKeys::Enter))
    {
        if(S.bPaused)S.Play();
        else S.bPaused=true;
    }
    if(S.bPaused)
    {
        if(Press(EKeys::N))
        {
            UGameplayStatics::OpenLevel(this,FName(S.bCorvid?TEXT("/Game/Spots/meridian"):S.bGarage?TEXT("/Game/Spots/grigny"):TEXT("/Game/Spots/corvid")));
            return;
        }
        if(Press(EKeys::Tab)){
            if(S.Landing!=INDEX_NONE)S.Landing=INDEX_NONE;
            else S.Pad=(S.Pad+1)%S.Pads.Num();
            S.Reset();
        }
        if(Press(EKeys::Y))S.Light.Cycle(GetWorld());
        if(Press(EKeys::L) && !GIsEditor)
        {
            RedLineFPV::Detail=(RedLineFPV::Detail+1)%3;
            RedLineFPV::ApplyDetail();
            S.SavePractice();
        }
        if(Press(EKeys::Q)){
            S.bOwnerInfo=false;
            S.bPreferOwner=Config.frame==1 && !Config.myQuad;
            if(!S.bPreferOwner)Config.frame=(Config.frame+1)%3;
            S.LoadTune();S.SavePractice();S.Reset();
        }
        if(Config.myQuad){
            const int32 Step=(Press(EKeys::P)?10:0)-(Press(EKeys::I)?10:0)+(Press(EKeys::K)?1:0)-(Press(EKeys::D)?1:0);
            if(Step!=0){
                S.Payload=FMath::Clamp(S.Payload+Step,0,rl::MaxCameraGrams);
                S.LoadTune();S.SavePractice();S.Reset();
            }
        }else if(Press(EKeys::P) || Press(EKeys::K)){
            auto& B=S.Tuning.Book.frames[Config.frame];
            if(Press(EKeys::P)){ B.rate=(B.rate+1)%3; B.feel=B.rate; }
            else B.power=1-B.power;
            S.LoadTune();
            S.Reset();
            if(!S.bProof && !S.Tuning.Write(S.Tuning.Book))S.Tell(TEXT("Could not save tuning."));
        }
        if(Press(EKeys::U)){S.Volume=(S.Volume+1)%4;S.SavePractice();}
        if(Press(EKeys::O)&&S.Sim.tuned()){Config.sag=!Config.sag;S.SavePractice();}
        if(Press(EKeys::M)){S.Blur=(S.Blur+1)%3;S.SavePractice();}
        if(Press(EKeys::A)&&!Config.usb){Config.assist=!Config.assist;S.Reset();}
        if(Press(EKeys::J))
        {
            if(!Config.usb && S.Radio.NeedsCalibration()){S.bKeyboardSelected=false;S.Radio.BeginCalibration();return;}
            if(Config.usb||S.Radio.bReady){
                Config.usb=!Config.usb; S.bKeyboardSelected=!Config.usb;S.bNeedsIdle=Config.usb;
                if(S.Menu.Modern){
                    if(!S.bPlaying&&S.Menu.Parent==RLD::Page::Home)S.Menu.RestoreQuick(S);
                    S.Reset();
                }
                else if(Config.usb && S.bCorvid && S.Radio.Quick.Valid)S.LoadQuick();
                else S.Reset();
            }
            else S.Tell(TEXT("Connect a radio and choose Calibrate."));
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
    if(!PilotData || (PilotData->bProof && !PilotData->Menu.Proof && !PilotData->bProofMenu && !PilotData->Route.Active()))return;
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
        Print(TEXT("RedLine FPV   /   Level could not load. Extract the full game folder and restart."),50,55,1.3f,Orange);
        return;
    }
    const auto& F=S.Sim;
    const auto& C=F.cfg;
    const auto* Mode=S.Route.Active()?TEXT("VIRTUAL RC"):C.usb?TEXT("USB ACRO"):(C.assist?TEXT("KEYS ASSIST"):TEXT("KEYS ACRO"));
    S.Controls.Reset();
    #include "DeskHUD.inl"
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
        const auto Focused=[&](FKey Key){
            return S.Nav.active && !S.Tuning.bOpen && !S.bExitPrompt && S.Radio.Stage<0 &&
                (S.NavKey==Key || (S.NavKey==EKeys::Up && Key==EKeys::Down) ||
                 (S.NavKey==EKeys::Right && Key==EKeys::Left));
        };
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
            if(Focused(Action))Box(X,Y,4,51,White);
            Fit(Label,X+15,Y+25,Width-KeyW-35,1.17f,White);
            Box(X+Width-KeyW-10,Y+11,KeyW,29,Deep);
            Fit(K,X+Width-KeyW-3,Y+25,KeyW-14,1.02f,Paper,true);
        };
        const auto Row=[&](FKey Action,const TCHAR* K,const TCHAR* Name,const FString& Value,float Y)
        {
            const bool Over=Hit(Action,48,Y,446,36)||Focused(Action);
            if(Over)Box(48,Y,446,36,Hover);
            if(Focused(Action))Box(48,Y,4,36,Orange);
            Box(54,Y+5,49,26,Over?Red:Chip);
            Fit(K,62,Y+18,34,1.01f,White);
            Fit(Name,116,Y+18,140,1.1f,Muted);
            Fit(Value,258,Y+18,228,1.075f,White,true);
        };
        const auto Adjust=[&](float Y,const TCHAR* Name,const FString& Value,FKey Minus,FKey Plus,const TCHAR* A,const TCHAR* B)
        {
            if(Focused(Plus)){Box(48,Y,446,36,Hover);Box(48,Y,4,36,Orange);}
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
        #include "TuneHUD.inl"
        #include "ControllerHUD.inl"
        Box(0,0,W/U,H/U,FLinearColor(0,0,0,.19f));
        Box(26,24,490,762,Deep);
        Box(26,24,490,4,Red);
        for(int32 I=0;I<3;++I)DrawLine((57+I*10)*U,73*U,(66+I*10)*U,50*U,Red,5.6f*U);
        Fit(TEXT("RedLine FPV"),101,61,244,1.68f,White);
        Fit(TEXT("V6   /   02B-2"),280,62,206,1.01f,Muted,true);
        Box(54,93,432,1,Rule);
        Fit(S.SiteTitle(),51,126,303,2.1f,Paper);
        const bool HasRadio=S.Radio.Device!=INDEX_NONE;
        const bool Ready=HasRadio&&S.Radio.bReady;
        const bool Calibrating=S.Radio.Stage>=0;
        const bool RadioMissing=C.usb&&!Ready&&!Calibrating;
        const bool HighThrottle=S.NeedsLowThrottle();
        const auto* State=Calibrating?TEXT("SETUP"):RadioMissing?TEXT("NO RADIO"):HighThrottle?TEXT("THROTTLE"):
            !S.Readiness.IsReady()?TEXT("LOADING"):F.crash?TEXT("GROUNDED"):(S.bPlaying?TEXT("PAUSED"):TEXT("READY"));
        Fit(State,355,126,131,1.09f,Orange,true);
        Fit(S.bCorvid?TEXT("NORTH WORKS    /    NORTH SEA ESTUARY"):S.bGarage?TEXT("TOLEDO, OHIO    /    FICTIONAL SITE"):TEXT("BADAN DEPOT    /    GRIGNY, FRANCE"),55,160,430,1.01f,Muted);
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
            Fit(S.RadioSetup.automatic?TEXT("Hold steady until the bar fills."):
                Step==0||Step==9 ? TEXT("Hold still and press Enter.") :
                TEXT("Move only that stick to its limit. Press Enter."),54,378,432,1.1f,Muted);
            Fit(S.Radio.Status,54,427,432,1.1f,Orange);
            Button(EKeys::Enter,TEXT("ENTER"),Step==9?TEXT("FINISH CALIBRATION"):TEXT("RECORD POSITION"),54,502,432,true);
            Button(EKeys::Escape,TEXT("ESC"),TEXT("USE KEYBOARD INSTEAD"),54,564,432);
            if(Step==0 && S.Radio.HasPreset())
                Button(EKeys::P,TEXT("P"),TEXT("CONFIRM DEVICE PRESET"),54,623,432);
            else Fit(TEXT("Complete setup before flying with this radio."),54,660,432,1.06f,Muted);
            Fit(TEXT("Keep any real aircraft powered off."),54,694,432,1.06f,Paper);
            if(Step==0){
                Fit(TEXT("B   Bind held arm switch    /    Optional"),54,301,425,1.01f,Muted);
                if(S.Radio.ControllerCount>1)Button(EKeys::Tab,TEXT("TAB"),TEXT("NEXT CONTROLLER"),54,443,432);
            }
        }
        else
        {
            Row(EKeys::Tab,TEXT("TAB"),S.Landing!=INDEX_NONE?TEXT("Landing zone"):TEXT("Launch point"),S.Landing!=INDEX_NONE?S.CurrentPad().Name:FString::Printf(TEXT("%02d / %02d     %s"),S.Pad+1,S.Pads.Num(),*S.Pads[S.Pad].Name),186);
            Row(EKeys::Q,TEXT("Q"),TEXT("Quad"),C.myQuad?TEXT("5\"  MY QUAD"):RedLineFPV::Builds[C.frame],222);
            if(C.myQuad){
                Adjust(258,TEXT("All-up weight"),FString::Printf(TEXT("%d g"),800+S.Payload),EKeys::I,EKeys::P,TEXT("I  -10"),TEXT("P  +10"));
                Adjust(294,TEXT("Fine adjust"),S.Payload==35?TEXT("GoPro"):S.Payload==0?TEXT("Base"):TEXT("Custom"),EKeys::D,EKeys::K,TEXT("D  -1"),TEXT("K  +1"));
            }else{
            Row(EKeys::P,TEXT("P"),TEXT("Stick feel"),S.Tuning.RateName(C.frame),258);
            Row(EKeys::K,TEXT("K"),TEXT("Motors"),FTunePanel::PowerLabel(F.activePower()),294);
            }
            Row(EKeys::G,TEXT("G"),TEXT("God mode"),F.crash?TEXT("RECOVER"):(C.god?TEXT("ON"):TEXT("OFF")),330);
            Row(EKeys::H,TEXT("H"),TEXT("Flight display"),S.bOverlay?TEXT("ON"):TEXT("OFF"),366);
            Box(54,406,432,1,Rule);
            Row(EKeys::Y,TEXT("Y"),TEXT("Daylight"),RedLineFPV::LightingNames[S.Light.Look],410);
            if(!GIsEditor)Row(EKeys::L,TEXT("L"),TEXT("Graphics"),RedLineFPV::QualityNames[RedLineFPV::Detail],446);
            Row(EKeys::M,TEXT("M"),TEXT("Motion blur"),RedLineFPV::BlurNames[S.Blur],482);
            Adjust(518,TEXT("Camera tilt"),FString::Printf(TEXT("%.0f deg"),F.tilt()),EKeys::Down,EKeys::Up,TEXT("-  Down"),TEXT("+  Up"));
            Adjust(554,TEXT("FOV  H / V"),FString::Printf(TEXT("%.0f / %.1f"),S.ViewAngle,RedLineFPV::VerticalAngle(S.ViewAngle)),EKeys::Left,EKeys::Right,TEXT("-  Left"),TEXT("+  Right"));
            Fit(FString::Printf(TEXT("%.0f g     /     %s"),F.mass*1000,RadioMissing?TEXT("RADIO OFFLINE"):Mode),55,610,246,1.04f,Muted);
            Fit(FString::Printf(TEXT("%.0f FPS"),1000.f/FMath::Max(1.f,S.FrameMs)),310,610,175,1.04f,Muted,true);
            if(RadioMissing||HighThrottle)
            {
                Box(54,633,432,51,Chip);
                Fit(RadioMissing?TEXT("RECONNECT RADIO OR PRESS J"):C.usb?TEXT("LOWER THROTTLE TO CONTINUE"):TEXT("RELEASE W TO CONTINUE"),70,658,395,1.14f,Orange);
            }
            else Button(F.crash?EKeys::G:EKeys::Enter,F.crash?TEXT("G"):TEXT("ENTER"),F.crash?TEXT("RECOVER IN PLACE"):(!S.Readiness.IsReady()?TEXT("PREPARING LEVEL"):(S.bPlaying?TEXT("RESUME FLIGHT"):Ready && C.usb && S.bCorvid && S.Radio.Quick.Valid?TEXT("QUICK FLY"):TEXT("START FLIGHT"))),54,633,432,true);
            Button(EKeys::X,TEXT("X"),TEXT("QUIT TO DESKTOP"),54,694,432);
        }
        Fit(S.bCorvid?TEXT("PAD C    YARD      /      PAD D    WORKS      /      PAD E    TOWER"):S.bGarage?TEXT("15 FT CLEARANCE    /    84 M STACK    /    CREDITS.txt"):TEXT("Turntable adapted from David SEVE    /    CC BY 4.0    /    CREDITS.txt"),54,765,432,.9f,Muted);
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
            else Fit(S.Radio.ControllerCount>0?TEXT("F7   Choose another connected controller."):TEXT("Use a data cable and USB Joystick mode."),RX,ControlY+77,330,1.02f,Orange);
            Box(Right,450,376,177,Deep);
            Fit(TEXT("FLIGHT SETUP"),RX,477,330,1.05f,Orange);
            Button(EKeys::F2,TEXT("F2"),C.myQuad?(S.bOwnerInfo?TEXT("Hide quad details"):TEXT("My quad details")):TEXT("Betaflight-style tuning"),RX,495,330);
            if(F.tuned())Button(EKeys::O,TEXT("O"),C.sag?TEXT("SAG ON"):TEXT("SAG OFF"),RX,556,142);
            else Fit(TEXT("Fixed pack"),RX,580,138,1.01f,Muted);
            static constexpr const TCHAR* SoundLevels[]={TEXT("SOUND OFF"),TEXT("SOUND LOW"),TEXT("SOUND MED"),TEXT("SOUND HIGH")};
            Button(EKeys::U,TEXT("U"),SoundLevels[S.Volume],RX+150,556,180);
            Box(Right,639,376,147,Deep);
            Fit(TEXT("CHANGE LEVEL"),RX,663,330,1.05f,Orange);
            Button(EKeys::N,TEXT("N"),S.bCorvid?TEXT("MERIDIAN GARAGE"):S.bGarage?TEXT("LA ROTONDE"):TEXT("CORVID POINT"),RX,680,330);
            Button(EKeys::F7,TEXT("F7"),TEXT("Controller settings"),RX,734,330);
        }
        if(C.myQuad && S.bOwnerInfo && !S.bExitPrompt && !S.Nav.active && S.Radio.Stage<0 && !S.bControllers){
            const float X=534.f, Width=FMath::Min(469.f,Right-X-18.f);
            Box(X,132,Width,330,Deep);
            Box(X,132,Width,3,Red);
            const auto Info=[&](float Y,const FString& Label,FLinearColor Color){
                Fit(Label,X+20,Y,Width-40,1.16f,Color);
            };
            Info(164,TEXT("MY QUAD    /    FIVE INCH"),Orange);
            Info(209,FString::Printf(TEXT("%d g total   /   Freestyle motors"),800+S.Payload),Paper);
            Info(244,TEXT("Dynamic idle    2,000 rpm"),Paper);
            Info(279,TEXT("Betaflight    1.06 RC   /   0.81 super"),Paper);
            Info(314,TEXT("Expo    0.23 roll    0.22 pitch & yaw"),Paper);
            Info(349,TEXT("Throttle expo    0.02"),Paper);
            Info(397,TEXT("835 g with GoPro   /   800 g estimated base"),Muted);
            Info(429,TEXT("Choose a stock quad to edit rates."),Muted);
        }
        if(HasRadio && !S.bProof)
        {
            const float Panel=532.f,Span=Right-Panel-16.f;
            const auto Line=[&](const FString& Text,float Y,float Zoom,FLinearColor Tint){
                Fit(Text,Panel+20,Y,Span-40,Zoom,Tint);
            };
            Box(Panel,132,Span,332,Deep);
            Box(Panel,132,Span,3,Orange);
            Line(Calibrating?TEXT("RADIO SETUP"):TEXT("RADIO MENU"),163,1.18f,Orange);
            if(Calibrating){
                if(S.RadioSetup.automatic){
                    Line(TEXT("Hands-free calibration"),207,1.39f,White);
                    Line(TEXT("Follow the prompt on the left."),254,1.04f,Muted);
                    Line(TEXT("Hold each position for 0.8 s."),286,1.04f,White);
                    Line(TEXT("Center sticks and lower throttle"),317,1.04f,Muted);
                    Line(TEXT("on the final step for 1.2 s."),344,1.04f,Muted);
                }else{
                    Line(TEXT("Start without a keyboard"),207,1.36f,White);
                    Line(TEXT("First lower throttle and center sticks."),254,1.04f,Muted);
                    Line(TEXT("At step 1, push both sticks outward"),286,1.04f,White);
                    Line(TEXT("for 1.2 s and return to center."),317,1.04f,White);
                    Line(TEXT("Keep throttle low until prompted."),344,1.04f,Muted);
                }
                Line(TEXT("Repeat the two-stick hold to cancel."),398,1.04f,Paper);
                Box(Panel+20,437,Span-40,4,Rule);
                Box(Panel+20,437,(Span-40)*S.RadioSetup.progress,4,Orange);
            }else if(Ready){
                if(!S.Nav.active){
                    Line(TEXT("Navigate with your radio"),207,1.39f,White);
                    Line(TEXT("1    Lower throttle. Center other axes."),254,1.03f,Muted);
                    Line(TEXT("2    Hold yaw fully left for 1 second."),287,1.03f,White);
                    Line(TEXT("3    Center yaw. Pitch moves selection."),320,1.03f,Muted);
                    Line(TEXT("The same hold pauses during flight."),367,1.05f,Paper);
                    Line(TEXT("Flight controls stay live during the hold."),398,1.f,Muted);
                }else if(S.bExitPrompt){
                    Line(TEXT("Confirm quit"),207,1.39f,White);
                    Line(TEXT("Keep throttle low and center the sticks."),254,1.02f,Muted);
                    Line(TEXT("Hold yaw right 1.25 s to quit."),287,1.1f,Paper);
                    Line(TEXT("Hold yaw left to go back."),320,1.05f,Muted);
                    Line(TEXT("Return to center to confirm."),382,1.07f,Orange);
                }else{
                    const auto Items=S.RadioChoices();
                    const int32 I=S.ChoiceIndex(Items);
                    Line(FString::Printf(TEXT("%02d / %02d     PITCH TO SCROLL"),I+1,Items.Num()),201,1.02f,Muted);
                    Line(Items[FTunePanel::Cycle(I,-1,Items.Num())].Caption,234,1.03f,Muted);
                    Box(Panel+12,253,Span-24,48,Chip);
                    Box(Panel+12,253,4,48,Orange);
                    Line(Items[I].Caption,277,1.29f,Paper);
                    Line(Items[FTunePanel::Cycle(I,1,Items.Num())].Caption,323,1.03f,Muted);
                    Line(!S.Nav.idle?TEXT("Lower throttle and center sticks."):
                         S.Nav.pending!=RedLineNav::Action::Noop?TEXT("Center sticks to confirm."):
                         S.NavKey==EKeys::Up||S.NavKey==EKeys::Right?TEXT("Roll left or right to adjust."):
                         TEXT("Hold yaw right 0.65 s, then center."),373,1.05f,Paper);
                    Line(TEXT("Hold yaw left and center to stop browsing."),406,.99f,Muted);
                }
                Box(Panel+20,437,Span-40,4,Rule);
                Box(Panel+20,437,(Span-40)*S.Nav.progress,4,Orange);
            }else{
                Line(TEXT("Calibration required"),212,1.22f,Paper);
                Line(TEXT("Choose Calibrate to map this radio."),255,1.05f,Muted);
            }
        }
    }
    else if(S.bOverlay)
    {
        const auto& Show=S.bReplay ? S.Memory[static_cast<size_t>(S.ReplayAt)] : F;
        const double Speed=3.6*std::sqrt(Show.vel[0]*Show.vel[0]+Show.vel[1]*Show.vel[1]+Show.vel[2]*Show.vel[2]);
        DrawRect(Ink,34*U,32*U,479*U,78*U);
        Print(FString(S.SiteTitle())+TEXT("   /   ")+(C.myQuad?FString(TEXT("MY QUAD")):S.Tuning.RateName(C.frame))+
            (C.god?TEXT("   /   GOD"):TEXT("")),52,42,1.09f,Paper);
        Print(FString::Printf(TEXT("%.0f km/h     %.1f m     THR %.0f%%     %s"),Speed,Show.pos[1]-.18,Show.sticks.throttle*100,Mode),52,77,1.03f,Orange);
        if(S.Route.Active()){
            DrawRect(Ink,W-377*U,32*U,347*U,78*U);
            Print(TEXT("SCRIPTED STICK / NOT HUMAN"),W/U-361,42,1.01f,Paper);
            Print(S.Route.Label.ToUpper()+TEXT("   /   V6  02B-2"),W/U-361,77,1.04f,Orange);
        }
        else if(S.bReplay)Print(FString::Printf(TEXT("REPLAY  %.2fx    /   Tab speed   Esc exit"),S.ReplayRate),52,130,1.2f,Paper);
        else {DrawRect(Ink,W-196*U,32*U,167*U,43*U);DrawRect(Orange,W-196*U,32*U,3*U,43*U);Print(TEXT("Click to pause"),W/U-177,43,1.15f,Paper);}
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
    if(!S.bProof && S.Radio.bReady && (S.bReplay || !S.bPaused))
    {
        if(S.bReplay && S.Nav.active){
            DrawRect(Ink,34*U,164*U,477*U,42*U);
            Print(TEXT("Idle    Roll changes speed    Hold yaw left to exit"),47,174,1.f,Paper);
        }else if(S.Nav.progress>0.){
            DrawRect(Ink,34*U,164*U,432*U,51*U);
            Print(TEXT("Hold yaw left for radio menu"),50,177,1.03f,Paper);
            DrawRect(Orange,34*U,210*U,432*U*S.Nav.progress,4*U);
        }
    }
    // Keep recording visible even if the pilot hides the flight display.
    if(!S.bProof && S.bPaused && !S.bReplay && !S.bExitPrompt && S.Radio.Stage<0)
    {
        const float L=W/(2*U)-142.f;
        DrawRect(Ink,L*U,24*U,364*U,79*U);
        Print(S.PilotLog.Active()?TEXT("REC    /    F8   STOP AND SAVE"):TEXT("F8    /    START LOCAL FLIGHT LOG"),
              L+18,35,1.04f,S.PilotLog.Active()?Orange:Paper);
        Print(TEXT("Sticks, motor commands and frame times"),L+18,69,.94f,Muted);
    }
    else if(S.PilotLog.Active())
    {
        const float L=S.bPaused&&!S.bReplay?W/(2*U)-100.f:W/U-256.f;
        DrawRect(Ink,L*U,80*U,226*U,40*U);
        Print(TEXT("REC    /    LOCAL LOG"),L+16,90,1.04f,Orange);
    }
    // Keep this thin, independent of the telemetry toggle and away from the aiming point.
    if(!S.bPaused && !S.bReplay)
    {
        const auto Zone=S.ZoneFor(F.pos,F.vel);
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
                FString::Printf(TEXT("Landing in %.1f s  /  %.1f m out"),FMath::Max(.0,S.Grace-S.OutsideTime),-Zone.distance):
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
