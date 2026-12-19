// Explicit proof runs only. Feed synthetic pointer coordinates through
// the ordinary hit test. No clipboard, external devices, profile or log I/O.
if(FScreenshotRequest::IsScreenshotRequested())return;
if(M.SpinAt<0 && (M.NavProof || M.Perf || !M.Show || M.Tick!=120 || M.Hangar.Ready()))++M.Tick;
if(FParse::Param(FCommandLine::Get(),TEXT("RedLineReadyTest"))){
    // This isolated proof uses the production click path and the actual pad.
    // No synthesized input can touch a connected radio in a menu proof.
    if(M.Tick==1&&(M.View!=Pg::Ready||M.Here!=0||M.Site!=0||M.Pad!=0||S.Pad!=0||
        !Config.myQuad||Config.usb||S.Radio.Device!=INDEX_NONE||!S.RequiresInputChoice()))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid pad-start proof conditions"));
    if(M.Tick<146&&(S.bPlaying||!S.bPaused))
        UE_LOG(LogTemp,Fatal,TEXT("Disarmed pad started without a click"));
    if(M.Tick==60){
        if(M.Hits.Num()!=3||M.Hits[0].Id!=A::Radio||M.Hits[1].Id!=A::Launch)
            UE_LOG(LogTemp,Fatal,TEXT("Expected radio first and explicit keyboard second"));
        M.Capture(TEXT("pad-disarmed"));
    }
    if(M.Tick==65||M.Tick==88){
        const int32 TargetId=M.Tick==65?A::Radio:A::Back;
        const auto* Entry=M.Hits.FindByPredicate([&](const RLD::Area& H){return H.Id==TargetId;});
        if(!Entry)UE_LOG(LogTemp,Fatal,TEXT("Missing connection path"));
        M.MouseX=Entry->X+.65f*Entry->W;M.MouseY=Entry->Y+.5f*Entry->H;Tap=true;
    }
    if(M.Tick==81){
        if(M.View!=Pg::Radio||M.CategoryFrom!=Pg::Ready)UE_LOG(LogTemp,Fatal,TEXT("Radio did not open from pad"));
        M.Capture(TEXT("pad-connect"));
    }
    if(M.Tick==96&&M.View!=Pg::Ready)UE_LOG(LogTemp,Fatal,TEXT("Back did not restore the pad"));
    if(M.Tick==100)Id=A::Launch; // a shortcut alone must not select keyboard
    if(M.Tick==110&&S.bKeyboardSelected)UE_LOG(LogTemp,Fatal,TEXT("Implicit keyboard selection"));
    if(M.Tick==145){
        const auto* PadTarget=M.Hits.FindByPredicate([](const RLD::Area& H){return H.Id==A::Launch;});
        if(!PadTarget||!S.Readiness.IsReady())UE_LOG(LogTemp,Fatal,TEXT("Missing pad flight control"));
        M.MouseX=PadTarget->X+.66f*PadTarget->W;M.MouseY=PadTarget->Y+.5f*PadTarget->H;Tap=true;
    }
    if(M.Tick==160){
        if(!S.bPlaying||S.bPaused||Config.usb||!S.bKeyboardSelected||S.Pad!=0||!Config.myQuad)
            UE_LOG(LogTemp,Fatal,TEXT("Explicit pad start failed"));
        M.Capture(TEXT("pad-flight"));
    }
    if(M.Tick==167){S.bPaused=true;M.Parent=Pg::Pause;M.Go(Pg::Pause);}
    if(M.Tick==183)M.Capture(TEXT("pad-pause"));
    if(M.Tick>=188)FPlatformMisc::RequestExit(false);
}else if(M.NavProof){
    #include "DeskNavProof.inl"
}else if(M.Perf){
    if(M.Tick==1&&!M.Meter.Start())UE_LOG(LogTemp,Fatal,TEXT("Menu timing requires a native D3D12 window"));
    if(M.Tick>850){
        if(M.Tick==851){
            const bool Paired=M.Meter.Save();
            FFileHelper::SaveStringToFile(Paired?TEXT("paired"):TEXT("check pairing"),*(FPaths::ProjectSavedDir()/TEXT("menu-timing.txt")));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    M.Meter.Record(M.Tick>240&&M.Tick<=840?0:-1,M.Tick,0,0.,0.,0.);
}else if(M.Beauty){
    const int32 Start=130;
    const int32 Turn=Start+11*18;
    const int32 Frame=FMath::Max(0,M.Tick-Turn);
    const int32 Still=FMath::Clamp((M.Tick-Start)/18,0,10);
    M.Pose=M.Tick<Turn?(Still<6?Still:Still+1):6;
    if(M.Tick>=Turn){
        if(Frame>=72*4){FPlatformMisc::RequestExit(false);return;}
        M.Yaw=5.f*(Frame/4);
        if(Frame%4==3)M.Capture(FString::Printf(TEXT("turn-%03d"),Frame/4));
    }else if(M.Tick>=Start&&(M.Tick-Start)%18==17)M.Capture(FString::Printf(TEXT("hangar-%d"),M.Pose));
}else if(M.SpinAt<0){
    struct FShot {int32 Id;const TCHAR* Name;};
    static const FShot Sequence[]={
        {A::Levels,TEXT("home")},{A::Site0,TEXT("levels")},{A::Next,TEXT("grigny")},{A::Back,TEXT("grigny-2")},
        {A::Site0+1,TEXT("coast")},{A::Next,TEXT("corvid")},{A::Next,TEXT("corvid-2")},{A::Back,TEXT("corvid-3")},
        {A::Site0+2,TEXT("garage")},{A::Next,TEXT("meridian")},{A::Back,TEXT("meridian-2")},{A::Back,TEXT("level-back")},
        {A::Radio,TEXT("home-controller")},{A::Source,TEXT("controller-shortcut")},{A::Option0,TEXT("input-choice")},
        {A::Back,TEXT("controller-return")},{A::Inspect,TEXT("home-inspect")},{A::Back,TEXT("inspect-shortcut")},
        {A::Exit,TEXT("home-quit")},{A::Back,TEXT("exit-home")},
        {A::Settings,TEXT("main")},{A::Display,TEXT("settings")},{A::Size,TEXT("display")},{A::Back,TEXT("sizes")},
        {A::BlurToggle,TEXT("display-blur")},{A::BlurToggle,TEXT("display-blur-off")},{A::Video,TEXT("settings-picture")},{A::Quality,TEXT("video")},
        {A::Option0,TEXT("quality-choice")},{A::Day,TEXT("video-day")},{A::Option0+1,TEXT("daylight-choice")},
        {A::Blur,TEXT("video-blur")},{A::Option0+1,TEXT("blur-choice")},{A::Volume,TEXT("video-volume")},
        {A::Option0+2,TEXT("volume-choice")},{A::Back,TEXT("video-return")},{A::Back,TEXT("display-back")},{A::Flight,TEXT("settings-flight")},
        {A::Lens,TEXT("settings-camera")},{A::Fov,TEXT("lens")},{A::Back,TEXT("slider")},{A::Back,TEXT("lens-back")},
        {A::Practice,TEXT("settings-practice")},{A::Back,TEXT("practice")},{A::Controls,TEXT("settings-controls")},{A::Next,TEXT("controls")},
        {A::Next,TEXT("shortcuts")},{A::Back,TEXT("radio-controls")},{A::Back,TEXT("flight-back")},
        {A::Radio,TEXT("settings-radio")},{A::Back,TEXT("radio")},{A::Exit,TEXT("settings-exit")},
        {A::Back,TEXT("exit")},{A::Drone,TEXT("walk-00")},{A::Payload,TEXT("drone")},{A::Back,TEXT("payload")},
        {A::Inspect,TEXT("drone-inspect")},{A::Back,TEXT("inspect")},{A::Quad0+2,TEXT("walk-01")},
        {A::Power,TEXT("walk-02")},{A::Power0,TEXT("walk-03")},{A::Back,TEXT("walk-04")},
        {A::Profiles,TEXT("walk-05")},{A::Slot0+2,TEXT("walk-06")},{A::Tune,TEXT("walk-07")},
        {A::Rates,TEXT("tune")},{A::Field0,TEXT("draft-slots")},{A::Option0+2,TEXT("slot-choice")},
        {A::Field0+1,TEXT("draft-curve")},{A::Option0,TEXT("curve-choice")},
        {A::Field0+2,TEXT("draft-axis")},{A::Option0,TEXT("axis-choice")},
        {A::ShowAll,TEXT("rates")},{A::Back,TEXT("rates-advanced")},
        {A::Feel,TEXT("tune-feel")},{A::ShowAll,TEXT("feel")},{A::Back,TEXT("feel-advanced")},
        {A::Throttle,TEXT("tune-throttle")},{A::Field0+6,TEXT("draft-power")},{A::Option0,TEXT("power-choice")},
        {A::ShowAll,TEXT("throttle")},{A::Back,TEXT("throttle-advanced")},
        {A::More,TEXT("tune-more")},{A::Rename,TEXT("tools")},{A::Back,TEXT("rename")},
        {A::Back,TEXT("tools-back")},{A::Apply,TEXT("walk-08")},{A::Back,TEXT("walk-09")},
        {A::Launch,TEXT("walk-10")},{-1,TEXT("walk-11")},{-2,TEXT("pause")}
    };
    if(M.Tick>=120){
        if(M.Stage>=int32(UE_ARRAY_COUNT(Sequence))){FPlatformMisc::RequestExit(false);return;}
        const auto Step=Sequence[M.Stage];
        static int32 BeforeBlur=-1;
        if(M.Tick==120&&Step.Id==A::BlurToggle){
            if(BeforeBlur<0)BeforeBlur=S.Blur;
            else if((S.Blur!=0)==(BeforeBlur!=0))UE_LOG(LogTemp,Fatal,TEXT("Display blur did not toggle"));
        }
        if(Step.Id==A::Video&&BeforeBlur>=0&&S.Blur!=BeforeBlur)
            UE_LOG(LogTemp,Fatal,TEXT("Display blur did not restore the previous setting"));
        if(Step.Id>0){
            const auto* Area=M.Hits.FindByPredicate([&](const RLD::Area& H){return H.Id==Step.Id;});
            if(!Area){UE_LOG(LogTemp,Fatal,TEXT("Missing control at %s, view %d"),Step.Name,int32(M.View));return;}
            M.MouseX=Area->X+.73f*Area->W;M.MouseY=Area->Y+.49f*Area->H;
        }
        if(M.Tick==134)M.Capture(Step.Name);
        if(M.Tick>=136){
            if(Step.Id==-1){
                if(S.bPaused||Config.myQuad||Config.frame!=1||S.Sim.activePower()!=0||T.Book.frames[1].rate!=2)
                    UE_LOG(LogTemp,Fatal,TEXT("Mouse-only flight failed"));
                S.bPaused=true;M.Parent=Pg::Pause;M.Go(Pg::Pause);
            }else if(Step.Id>0)Tap=true;
            ++M.Stage;M.Tick=119;
        }
    }
}
