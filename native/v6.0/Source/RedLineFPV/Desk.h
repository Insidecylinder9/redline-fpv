#pragma once
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SWindow.h"
#include "Hangar.inl"

namespace RLD {
enum class Page : uint8 { Home, Pause, Levels, Pads, Drone, Power, Payload, Tune, Rates, Feel, Throttle,
    More, Edit, Settings, Display, Size, Video, Lens, Practice, Controls, Radio, Calibrate, Exit, Replay, Inspect, Profiles, Options, Ready, Flight };
enum Action : int32 {
    None, Back, Reset, Launch, Levels, Drone, Settings, Exit, Quit, Resume, Restart, Return, Power, Payload,
    Rates, Feel, Throttle, Tune, Apply, More, Rename, Copy, Factory, Classic, Paste, Export, ShowAll,
    Display, Size, Video, Lens, Practice, Controls, Radio, Setup, Switch, Bind, Forget, Source, InputAssist,
    Record, Mark, Recall, Rewind, Replay, Speed, God, Overlay, Day, Quality, Blur, Sag, Volume, Tilt,
    Fov, Mass, Inspect, Previous, Next, SetValue, Confirm, Delete, Add, Preset, Nav, Profiles, Accept, SwitchSource, ResetFlight, Flight, BlurToggle,
    Site0=100, Pad0=120, Quad0=150, Power0=160, Mode0=170, Size0=180, Field0=200, Slot0=220, Option0=240, Letter0=300
};
inline const TCHAR* Map(int32 I){return I==0?TEXT("grigny"):I==1?TEXT("corvid"):TEXT("meridian");}
inline const TCHAR* Title(int32 I){return I==0?TEXT("La Rotonde"):I==1?TEXT("Corvid Point"):TEXT("Meridian Garage");}
// Names are generated from the same immutable launch manifests as the preview indices.
#include "DeskPads.inl"
struct Travel {
    bool Active=false, USB=false;
    int32 Location=0,Pad=0,Frame=1,Payload=35;
    bool Owner=true,God=true,Assist=true;
    int32 Rate=0,Feel=0,Power=0,Daylight=1;
    bool Overlay=true;
    FString RadioId;
};
inline Travel Transfer;

struct Area {
    int32 Id=0;
    float X=0,Y=0,W=0,H=0;
    bool Hit(float A,float B)const{return A>=X&&A<X+W&&B>=Y&&B<Y+H;}
};
struct Desk {
    bool TuneFromFlight=false;
    bool Modern=false,Proof=false,Beauty=false,Perf=false,Show=false,Advanced=false,Dirty=false,Switching=false;
    bool Drag=false,Keyboard=false,InFlight=false,HasQuick=false,WindowStarted=false,NavProof=false;
    int32 Here=0,Site=0,Pad=0,Target=0,Sheet=0,Selected=0,Hot=0,Field=0,Num=0,Letter=0;
    int32 Scroll=0,Tick=0,Stage=0,Pose=-1,LastFocus=0,Slider=0,Upper=0,Lower=0,Sample=0;
    int32 NavFrame=0,NavFires=0,InitialDay=1;
    double SpinAt=-1,SaveAt=0;
    float Yaw=0,Pitch=0,Zoom=1,Spin=0,MouseX=-1,MouseY=-1;
    bool WaitRadio=false;
    FString ArmLink;
    FString Typed,ProofFile,Timing,ForgetHash;
    Page View=Page::Home,Parent=Page::Home,OptionsFrom=Page::Home,CategoryFrom=Page::Settings;
    Page InspectFrom=Page::Drone;
    int32 HomeInput=-1,Option=0,ReturnFocus=0,CategoryFocus=0;
    bool ArmLow=false;
    int32 ArmSlot=INDEX_NONE,LastBlur=1;
    double HintUntil=0.;
    FString ArmIdentity;
    TArray<Area> Hits;
    Area Turn,Track;
    FMenuHangar Hangar;
    FDisplayMeter Meter;
    TArray<TStrongObjectPtr<UTexture2D>> Photos;
    void CancelLaunch(){ArmLow=false;SpinAt=-1; Spin=0; Sample=0; Switching=false; Drag=false; Slider=0;}
    void Go(Page P) {
        View=P; ArmLow=false; HintUntil=0.; HomeInput=-1; Selected=0; Hot=0; Drag=false; Scroll=0; Sheet=0;
        Slider=0; Typed.Reset(); Hits.Reset(); Turn={}; Track={};
    }
    int32 Focus()const{return Hits.IsValidIndex(Selected)?Hits[Selected].Id:0;}
    UTexture2D* Image(int32 Level,int32 Index){
        const int32 Id=Level*12+Index;
        if(Photos.Num()<36)Photos.SetNum(36);
        if(!Photos.IsValidIndex(Id))return nullptr;
        if(!Photos[Id].IsValid()){
            const FString Key=FString::Printf(TEXT("/Game/RedLineKit/Pads/%s_%d.%s_%d"),Map(Level),Index,Map(Level),Index);
            Photos[Id].Reset(LoadObject<UTexture2D>(nullptr,*Key));
        }
        return Photos[Id].Get();
    }
    static FString Section(const FRotorRadio& R,bool USB){
        if(USB&&(!R.bReady||R.Hardware.IsEmpty()||!R.bPersistent))return {};
        return FString(TEXT("RedLineFPV.QuickV3."))+(USB?R.Hardware:TEXT("Keys"));
    }
    static void ClearQuick(const FString& Key){
        if(Key.IsEmpty()||GIsEditor||!GConfig)return;
        for(int32 I=0;I<8;++I)GConfig->RemoveKey(*Key,*FString::Printf(TEXT("Choice%d"),I),GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    template<class State> void Remember(State& S){
        if(S.bProof||GIsEditor||!GConfig||S.Landing!=INDEX_NONE)return;
        const auto& C=S.Sim.cfg;
        const FString Key=Section(S.Radio,C.usb);
        if(Key.IsEmpty())return;
        const auto& D=S.Tuning.Book.frames[C.frame];
        const int32 V[]={Here,S.Pad,C.frame,int32(C.myQuad),S.Payload,D.rate,D.feel,D.power};
        for(int32 I=0;I<8;++I)GConfig->SetInt(*Key,*FString::Printf(TEXT("Choice%d"),I),V[I],GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
        Site=Here;Pad=S.Pad;HasQuick=true;Dirty=false;
    }
    template<class State> void RestoreQuick(State& S){
        if(S.bProof||GIsEditor||!GConfig||Dirty)return;
        const FString Key=Section(S.Radio,S.Sim.cfg.usb);
        if(Key.IsEmpty())return;
        int32 V[8]={};
        const int32 Max[]={2,10,2,1,rl::MaxCameraGrams,2,2,1};
        for(int32 I=0;I<8;++I)if(!GConfig->GetInt(*Key,*FString::Printf(TEXT("Choice%d"),I),V[I],GGameUserSettingsIni)
            ||V[I]<0||V[I]>Max[I])return;
        if(V[1]>=Count(V[0])||(V[3]&&V[2]!=1))return;
        Site=V[0];Pad=V[1];HasQuick=true;
        S.Sim.cfg.frame=V[2];S.bPreferOwner=V[3]!=0;S.Payload=V[4];
        auto& D=S.Tuning.Book.frames[V[2]];
        D.rate=V[5];D.feel=V[6];D.power=V[7];S.LoadTune();
    }
    void Capture(const FString& Name){
        if(!Proof||FScreenshotRequest::IsScreenshotRequested())return;
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("MenuV2");
        IFileManager::Get().MakeDirectory(*Folder,true);
        ProofFile=Folder/(Name+TEXT(".bgra"));
        if(!UGameViewportClient::OnScreenshotCaptured().IsBound())
            UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 W,int32 H,const TArray<FColor>& Pixels){
                if(!FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)),*ProofFile))
                    UE_LOG(LogTemp,Fatal,TEXT("Menu capture failed"));
                const auto Record=FString::Printf(TEXT("%s,%d,%d,%d,%d\n"),*FPaths::GetBaseFilename(ProofFile),W,H,int32(View),Focus());
                FFileHelper::SaveStringToFile(Record,*(FPaths::GetPath(ProofFile)/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            });
        FScreenshotRequest::RequestScreenshot(false);
    }
    void OpenDisplay(UWorld* World){
        if(WindowStarted||Proof||GIsEditor||!World||!GEngine||!GConfig)return;
        auto* User=GEngine->GetGameUserSettings();
        auto* V=World->GetGameViewport();
        if(!User||!V||!V->GetWindow().IsValid())return;
        const auto Screen=User->GetDesktopResolution();
        if(Screen.X<800||Screen.Y<500)return;
        WindowStarted=true;
        bool Seen=false;
        if(!GConfig->GetBool(TEXT("RedLineFPV.DisplayV3"),TEXT("Initialized"),Seen,GGameUserSettingsIni)||!Seen){
            SetWindow(World,0);
            GConfig->SetBool(TEXT("RedLineFPV.DisplayV3"),TEXT("Initialized"),true,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }else if(User->GetFullscreenMode()==EWindowMode::Windowed){
            const FIntPoint P=User->GetWindowPosition();
            if(P.X!=-1&&P.Y!=-1){
                const FIntPoint Dim=User->GetScreenResolution();
                const auto Monitors=FSlateApplication::Get().GetPreferredWorkArea();
                // Only recover a completely inaccessible window. Secondary
                // displays may legitimately have a negative origin.
                const FSlateRect TestRect(P.X,P.Y,P.X+Dim.X,P.Y+48);
                const auto WorkArea=FSlateApplication::Get().GetWorkArea(TestRect);
                if(P.X+Dim.X<WorkArea.Left+80||P.X>WorkArea.Right-80||P.Y<WorkArea.Top-40||P.Y>WorkArea.Bottom-40)
                    V->GetWindow()->MoveWindowTo(FVector2D(Monitors.Left+32,Monitors.Top+32));
                else V->GetWindow()->MoveWindowTo(FVector2D(P.X,P.Y));
            }
        }
        SaveAt=FPlatformTime::Seconds()+3.;
    }
    static FIntPoint Resolution(int32 Index){
        const FIntPoint Screen=GEngine->GetGameUserSettings()->GetDesktopResolution();
        const double Scale=Index==0?.6:Index==1?.75:.9;
        const FIntPoint Raw=Index==3?FIntPoint(1600,900):Index==4?FIntPoint(1920,1080):
            FIntPoint(FMath::RoundToInt(Screen.X*Scale),FMath::RoundToInt(Screen.Y*Scale));
        const double Fit=FMath::Min(1.,FMath::Min((Screen.X-40.)/Raw.X,(Screen.Y-88.)/Raw.Y));
        return FIntPoint(FMath::Max(1,FMath::FloorToInt(Raw.X*Fit)),FMath::Max(1,FMath::FloorToInt(Raw.Y*Fit)));
    }
    void SetWindow(UWorld* World,int32 Mode,int32 Index=-1){
        if(Proof||GIsEditor||!GEngine||!World)return;
        auto* SettingsPtr=GEngine->GetGameUserSettings();
        if(!SettingsPtr)return;
        const EWindowMode::Type Kind=Mode==0?EWindowMode::Windowed:Mode==1?EWindowMode::WindowedFullscreen:EWindowMode::Fullscreen;
        const auto Screen=SettingsPtr->GetDesktopResolution();
        auto Dim=Mode==0?Resolution(Index<0?0:Index):Screen;
        if(Mode==0){Dim.X=FMath::Min(Dim.X,Screen.X-40);Dim.Y=FMath::Min(Dim.Y,Screen.Y-88);}
        SettingsPtr->SetFullscreenMode(Kind);
        SettingsPtr->SetScreenResolution(Dim);
        SettingsPtr->ApplyResolutionSettings(false);
        SettingsPtr->ConfirmVideoMode();
        if(Mode==0){
            const FIntPoint P=(Screen-Dim)/2;
            SettingsPtr->SetWindowPosition(P.X,P.Y);
            if(auto* V=World->GetGameViewport())if(auto W=V->GetWindow())W->MoveWindowTo(FVector2D(P.X,P.Y));
        }
        SettingsPtr->SaveSettings();
    }
    void RememberWindow(UWorld* World){
        if(!Modern||Proof||!World||GIsEditor||!GEngine)return;
        auto* User=GEngine->GetGameUserSettings();
        auto* V=World->GetGameViewport();
        if(!V||!V->Viewport||!User)return;
        auto Win=V->GetWindow();
        if(!Win.IsValid()||Win->GetWindowMode()!=EWindowMode::Windowed||Win->IsWindowMinimized())return;
        const auto Pos=Win->GetPositionInScreen();
        const FIntPoint D=V->Viewport->GetSizeXY();
        if(D.X<640||D.Y<360)return;
        const FIntPoint P(FMath::RoundToInt(Pos.X),FMath::RoundToInt(Pos.Y));
        if(D!=User->GetScreenResolution()||P!=User->GetWindowPosition()){
            User->SetScreenResolution(D);User->SetWindowPosition(P.X,P.Y);User->ConfirmVideoMode();User->SaveSettings();
        }
    }
};
}
