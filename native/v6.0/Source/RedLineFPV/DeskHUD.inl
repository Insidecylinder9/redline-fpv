if(S.Menu.Modern&&(S.bPaused||S.bReplay)){
    auto& M=S.Menu;
    using Pg=RLD::Page;
    using A=RLD::Action;
    const auto& T=S.Tuning;
    const auto& D=T.Data();
    const auto& B=T.Book.frames[C.frame];
    const float Width=W/U,Height=H/U,Y0=(Height-810.f)*.5f;
    const float L=46,R=Width-46,X=555,Span=R-X;
    const FLinearColor Backdrop(.005f,.008f,.013f),Tile(.022f,.030f,.043f),Lift(.055f,.073f,.10f),
        Line(.105f,.136f,.17f),White(1,1,1),Accent(.89f,.052f,.014f),Dust(.46f,.53f,.62f);
    auto Rect=[&](float A0,float Y,float DX,float DY,FLinearColor Tint){DrawRect(Tint,A0*U,(Y+Y0)*U,DX*U,DY*U);};
    auto Label=[&](const FString& Caption,float A0,float Y,float Max,float Scale,FLinearColor Tint,bool Right=false){
        float TW=0,TH=0;GetTextSize(Caption,TW,TH,GEngine->GetMediumFont(),1.f);
        const float Z=FMath::Min(Scale,Max/FMath::Max(TW,1.f));
        Print(Caption,A0+(Right?Max-Z*TW:0),Y+Y0-TH*Z*.5f,Z,Tint);
    };
    M.Hits.Reset();M.Turn={};M.Track={};
    if(M.Beauty){M.Hangar.Draw(Canvas,0,0,W,H);return;}
    auto Hit=[&](int32 Id,float PX,float Y,float DX,float DY){
        M.Hits.Add(RLD::Area{Id,PX*U,(Y+Y0)*U,DX*U,DY*U});
        return (M.Keyboard&&M.Focus()==Id)||(!M.Keyboard&&M.Hits.Last().Hit(M.MouseX,M.MouseY));
    };
    const bool Held=!S.bProof&&PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    auto Plate=[&](float PX,float Y,float DX,float DY,bool Hot,bool Primary=false,bool Active=false){
        const float Stroke=Hot||Primary||Active?2.f:1.f;
        Rect(PX,Y,DX,DY,Hot?White:Active||Primary?Accent:Line);
        Rect(PX+Stroke,Y+Stroke,DX-2*Stroke,DY-2*Stroke,
            Hot&&Held?FLinearColor(.48f,.025f,.009f):Primary?Accent:Hot?Lift:Tile);
    };
    auto Arrow=[&](float PX,float Y,FLinearColor Tint){
        DrawLine((PX-6)*U,(Y+Y0-7)*U,(PX+1)*U,(Y+Y0)*U,Tint,2.5f*U);
        DrawLine((PX+1)*U,(Y+Y0)*U,(PX-6)*U,(Y+Y0+7)*U,Tint,2.5f*U);
    };
    auto Chip=[&](int32 Id,const FString& Title,float PX,float Y,float DX,float DY=52.f){
        const bool Hot=Hit(Id,PX,Y,DX,DY);
        Plate(PX,Y,DX,DY,Hot);
        const bool Opens=Id==A::Radio||Id==A::Display||Id==A::Settings||Id==A::Inspect;
        Label(Title,PX+16,Y+DY*.5f,DX-(Opens?45:32),Opens?1.29f:1.2f,Hot?White:Paper);
        if(Opens)Arrow(PX+DX-17,Y+DY*.5f,Orange);
    };
    if(S.bReplay){
        Chip(A::Back,TEXT("End replay"),L,34,190);
        Chip(A::Speed,FString::Printf(TEXT("Speed   %.2fx"),S.ReplayRate),L+202,34,180);
        return;
    }
    if(M.View==Pg::Ready){
        // The real pad remains visible. Drawing the controls never starts a flight.
        M.HomeInput=C.usb?1:S.RequiresInputChoice()?0:2;
        const bool PadLoaded=S.Readiness.IsReady();
        const double PadClock=FPlatformTime::Seconds();
        if(PadLoaded&&M.HintUntil==0.)M.HintUntil=PadClock+3.;
        const bool PadSwitch=C.usb&&S.Radio.bReady&&S.Radio.ArmButton;
        const bool PadHigh=S.NeedsLowThrottle();
        const float Tray=(Width-770.f)*.5f;
        if(PadSwitch){
            // No controls, background plate or clickable hit areas when the transmitter
            // already has a simulator arm switch. The live pad remains unobscured.
            const FString Prompt=!PadLoaded?TEXT("Preparing the flight area"):
                PadHigh?TEXT("Lower throttle   ·   Esc for menu"):
                S.Radio.Armed()?TEXT("Switch off, then arm at low throttle   ·   Esc for menu"):
                TEXT("Throttle low   ·   Arm to fly   ·   Esc for menu");
            float PW=0,PH=0;GetTextSize(Prompt,PW,PH,GEngine->GetMediumFont(),1.f);
            const float ScalePad=FMath::Min(1.33f,760.f/FMath::Max(PW,1.f));
            const float StartX=(Width-PW*ScalePad)*.5f;
            Label(Prompt,StartX+1,748,760,ScalePad,FLinearColor(0,0,0,.85f));
            Label(Prompt,StartX,747,760,ScalePad,White);
            return;
        }
        const bool PadConnect=!S.Radio.bReady&&(!S.bKeyboardSelected||C.usb);
        const bool PadWaiting=!PadLoaded||PadHigh;
        const auto* PadType=PadConnect?TEXT("Radio setup"):C.usb?TEXT("USB Acro"):C.assist?TEXT("Keyboard Assist"):TEXT("Keyboard Acro");
        const auto* PadHelp=!PadLoaded?TEXT("Preparing the flight area"):
            PadConnect?(S.Radio.Device==INDEX_NONE?TEXT("Select USB Joystick on your radio"):TEXT("Calibrate your radio to fly")):
            PadHigh?(C.usb?TEXT("Lower the throttle"):TEXT("Release the climb key")):
            C.usb?TEXT("Radio ready"):S.Radio.bReady?TEXT("Radio connected, keyboard selected"):
            S.Radio.Device!=INDEX_NONE?TEXT("Radio needs calibration"):TEXT("No radio connected");
        const FLinearColor Panel(.005f,.008f,.013f,.91f);
        Rect(L,31,465,81,Panel);Rect(L,31,5,81,Accent);
        Label(FString::Printf(TEXT("%s    /    %s"),RLD::Title(M.Site),RLD::PadName(M.Site,M.Pad)),L+22,56,421,1.57f,White);
        Label(FString::Printf(TEXT("%s    /    %.0f g    /    DISARMED"),C.myQuad?TEXT("My quad"):RedLineFPV::Builds[C.frame],F.mass*1000),
            L+22,88,421,1.26f,Paper);
        if(!PadConnect&&PadClock<M.HintUntil){
            Rect(Tray+155,563,460,54,Panel);
            const FString Hint=TEXT("Select Fly   ·   Esc for menu");
            float HintW=0,HintH=0;GetTextSize(Hint,HintW,HintH,GEngine->GetMediumFont(),1.f);
            const float HintZ=FMath::Min(1.55f,426.f/FMath::Max(HintW,1.f));
            Label(Hint,Tray+385-HintW*HintZ*.5f,590,426,HintZ,White);
        }
        Rect(Tray,631,770,145,Panel);
        Label(PadType,Tray+20,660,208,1.32f,White);
        Label(PadHelp,Tray+237,660,513,1.3f,PadWaiting?Orange:Paper,true);
        const float PadWidth=PadConnect?296.f:375.f;
        const bool PadHot=Hit(PadConnect?A::Radio:A::Launch,Tray+16,687,PadWidth,72);
        Plate(Tray+16,687,PadWidth,72,PadHot,PadConnect||!PadWaiting);
        Label(PadConnect?TEXT("Connect radio"):C.usb?TEXT("Fly"):TEXT("Fly with keyboard"),
            Tray+37,723,PadWidth-63,1.87f,White);
        Arrow(Tray+PadWidth-9,723,White);
        if(PadConnect)Chip(C.usb?A::SwitchSource:A::Launch,C.usb?TEXT("Use keyboard"):TEXT("Fly with keyboard"),Tray+323,687,234,72);
        else Chip(A::Radio,TEXT("Radio"),Tray+402,687,155,72);
        Chip(A::Back,TEXT("Menu   /   Esc"),Tray+568,687,186,72);
        if(S.Nav.progress>0.)Rect(Tray+16,765,738*float(S.Nav.progress),5,Orange);
        if(S.Until>PadClock){
            Rect(Tray,480,770,61,Panel);Rect(Tray,480,4,61,Orange);
            Label(S.Notice,Tray+21,510,728,1.33f,White);
        }
        if(M.Proof&&M.MouseX>0){
            DrawLine(M.MouseX,M.MouseY,M.MouseX+9*U,M.MouseY+18*U,White,4*U);
            DrawLine(M.MouseX,M.MouseY,M.MouseX+15*U,M.MouseY+10*U,White,4*U);
        }
        return;
    }
    const bool Pause=M.View==Pg::Pause;
    Rect(0,-Y0,Width,Height,Pause?FLinearColor(.002f,.005f,.008f,.31f):Backdrop);
    Rect(0,-Y0,525,Height,Backdrop);
    Rect(524,0,1,810,Line);
    const bool Home=M.View==Pg::Home;
    for(int32 I=0;I<3;++I)DrawLine((L+I*11)*U,(Y0+66)*U,(L+10+I*11)*U,(Y0+39)*U,Accent,6*U);
    Label(TEXT("RedLine FPV"),L+51,52,237,1.61f,White);
    Label(TEXT("V6     /     PILOT"),315,52,162,1.02f,Dust,true);
    Rect(L,91,431,1,Line);
    FString Heading,Help;
    int32 N=0;
    const float Row=Home?111.f:71.f;
    const float Top=Home?176.f:164.f;
    auto Button=[&](int32 Id,const FString& Name,const FString& Caption,bool Active=false){
        const float Y=Top+N*Row;
        const bool Hot=Hit(Id,L,Y,431,Row-7);
        const bool Primary=Home?N==0:Id==A::Launch||Id==A::Resume||Id==A::Apply||Id==A::Accept;
        const bool Toggle=Id==A::BlurToggle||Id==A::God||Id==A::Sag||Id==A::Overlay||Id==A::Nav||(Id==A::InputAssist&&!C.usb);
        const bool Choice=(Id>=A::Option0&&Id<A::Option0+4)||(Id>=A::Quad0&&Id<A::Size0+5)||
            (Id>=A::Slot0&&Id<A::Slot0+3)||(Id>=A::Pad0&&Id<A::Pad0+11);
        Plate(L,Y,431,Row-7,Hot,Primary,Active);
        const float Mid=Y+(Row-7)*.5f;
        if(Hot||Active)Rect(L,Y,5,Row-7,Hot?White:Orange);
        Label(Name,L+20,Y+(Home?34:20),Toggle?297:354,Home?(Primary?2.24f:1.87f):1.39f,White);
        Label(Caption,L+20,Y+(Home?71:45),Toggle?297:368,Home?1.39f:1.06f,Primary?White:Home?Paper:Muted);
        if(Toggle){
            Rect(L+329,Mid-15,82,30,Active?Accent:Line);
            Rect(L+(Active?383:333),Mid-11,24,22,White);
            Label(Active?TEXT("ON"):TEXT("OFF"),L+(Active?340:365),Mid,40,1.1f,White);
        }else if(Choice){
            Rect(L+385,Mid-11,22,22,Active?Accent:Dust);
            Rect(L+388,Mid-8,16,16,Tile);
            if(Active)Rect(L+391,Mid-5,10,10,White);
        }else Arrow(L+404,Mid,Primary||Hot?White:Orange);
        if(Hot)Help=Caption;
        ++N;
    };
    auto Say=[](bool On){return On?TEXT("On"):TEXT("Off");};
    auto OnOff=[&](int32 Id,const TCHAR* Name,bool Value){
        Button(Id,Name,Id==A::God?TEXT("Keep flying after a crash"):Id==A::Sag?TEXT("Model voltage drop under load"):
            Id==A::Overlay?TEXT("Show speed, height and input"):
            Id==A::Nav?TEXT("Use the radio to browse menus"):TEXT("Help hold altitude with keys"),Value);
    };
    auto Dig=[](int32 V){return FString::FromInt(V);};
    const auto Location=FString::Printf(TEXT("%s    /    %s"),RLD::Title(M.Site),RLD::PadName(M.Site,M.Pad));
    const bool MissingUSB=C.usb&&!S.Radio.bReady;
    const auto Craft=C.myQuad?TEXT("My quad"):RedLineFPV::Builds[C.frame];
    const auto Power=FTunePanel::PowerLabel(F.activePower());
    auto Field=[&](int32 I,const TCHAR* Name,FString Value,const TCHAR* Info){
        Button(A::Field0+I,FString(Name)+TEXT("      ")+Value,Info);
    };
    switch(M.View){
    case Pg::Home:{
        Heading=TEXT("Free flight");
        M.HomeInput=C.usb?1:S.RequiresInputChoice()?0:2;
        const bool HomeConnected=S.Radio.Device!=INDEX_NONE||S.Radio.bReady;
        const bool HomeArmOff=C.usb&&S.Radio.bReady&&S.Radio.ArmButton&&!S.Radio.Armed();
        const TCHAR* HomeMode=C.usb?TEXT("USB Acro"):C.assist?TEXT("Keyboard Assist"):TEXT("Keyboard Acro");
        const TCHAR* HomeGate=!S.Readiness.IsReady()?TEXT("Preparing the flight area"):
            MissingUSB?(HomeConnected?TEXT("Calibrate the radio in Controller"):TEXT("Reconnect USB or choose keyboard")):
            S.NeedsLowThrottle()?(C.usb?TEXT("Lower the throttle"):TEXT("Release the climb key")):
            HomeArmOff?TEXT("Turn on the simulator arm switch"):nullptr;
        const FString HomeStatus=HomeGate?FString(HomeGate):
            FString::Printf(TEXT("%s    /    %s"),HomeMode,M.SpinAt>=0?TEXT("Starting"):
                M.HomeInput==0?TEXT("Click to fly"):TEXT("Ready"));
        const FString HomeRadio=C.usb&&S.Radio.bReady?(M.NavProof?FString(TEXT("Virtual USB radio")):S.Radio.Label()):
            MissingUSB?FString(HomeConnected?TEXT("Calibration required"):TEXT("USB disconnected")):
            HomeConnected?FString(S.Radio.bReady?TEXT("Radio connected   /   Keyboard selected"):TEXT("USB detected   /   Calibrate to use")):
            FString(TEXT("No radio   /   Connect in USB Joystick mode"));
        const bool HomeConnect=!S.Radio.bReady||MissingUSB;
        Button(HomeConnect?A::Radio:A::Launch,HomeConnect?TEXT("Connect radio"):C.usb?TEXT("Fly"):TEXT("Fly with keyboard"),
            HomeConnect?FString(TEXT("Select USB Joystick on your radio")):HomeStatus);
        Button(A::Levels,TEXT("Location"),Location);
        Button(A::Drone,TEXT("Drone"),FString::Printf(TEXT("%s    /    %.0f g"),Craft,F.mass*1000));
        if(HomeConnect)Button(C.usb?A::SwitchSource:A::Launch,C.usb?TEXT("Use keyboard"):TEXT("Fly with keyboard"),
            C.assist?TEXT("Keyboard Assist"):TEXT("Keyboard Acro"));
        else Button(A::Radio,TEXT("Controller"),HomeRadio);
        break;}
    case Pg::Pause:Heading=TEXT("Flight paused");
        Button(A::Resume,TEXT("Resume"),MissingUSB?FString(TEXT("Reconnect radio or choose keyboard")):S.NeedsLowThrottle()?
            FString(C.usb?TEXT("Lower throttle to continue"):TEXT("Release climb to continue")):S.CurrentPad().Name);
        Button(A::Restart,TEXT("Reset to pad"),TEXT("Return to the selected launch point"));
        Button(A::Levels,TEXT("Level and pad"),Location);
        Button(A::Drone,TEXT("Drone"),Craft);
        Button(A::Settings,TEXT("Settings"),TEXT("Flight, display and radio"));
        Button(A::Exit,TEXT("Quit"),TEXT("Return to menu or quit to desktop"));break;
    case Pg::Levels:Heading=TEXT("Choose a level");
        Button(A::Site0,TEXT("La Rotonde"),TEXT("Rhône valley   /   8 pads"),M.Site==0);
        Button(A::Site0+1,TEXT("Corvid Point"),TEXT("Coastal yard   /   11 pads"),M.Site==1);
        Button(A::Site0+2,TEXT("Meridian Garage"),TEXT("Toledo   /   8 pads"),M.Site==2);break;
    case Pg::Pads:Heading=RLD::Title(M.Target);
        for(int32 I=M.Sheet*5;I<FMath::Min(M.Sheet*5+5,RLD::Count(M.Target));++I)
            Button(A::Pad0+I,RLD::PadName(M.Target,I),FString::Printf(TEXT("Pad %02d     /     Select for flight"),I+1),M.Site==M.Target&&M.Pad==I);
        Button(A::Next,TEXT("More pads"),FString::Printf(TEXT("Page %d of %d"),M.Sheet+1,(RLD::Count(M.Target)+4)/5));break;
    case Pg::Drone:Heading=TEXT("Choose a quad");
        Button(A::Quad0,TEXT("My quad"),TEXT("Five-inch   /   Saved Betaflight setup"),C.myQuad);
        for(int32 I=0;I<3;++I)Button(A::Quad0+I+1,RedLineFPV::Builds[I],FString::Printf(TEXT("%.0f g   /   %.1f inch"),rl::detail::Layouts[I].grams,rl::detail::Layouts[I].propInches),!C.myQuad&&C.frame==I);
        Button(C.myQuad?A::Payload:A::Power,C.myQuad?TEXT("Camera load"):TEXT("Power"),C.myQuad?FString::Printf(TEXT("%.0f g ready to fly"),F.mass*1000):FString(Power));
        Button(C.myQuad?A::Tune:A::Profiles,TEXT("Rates & tuning"),C.myQuad?FString(TEXT("Edit a separate five-inch setup")):T.RateName(C.frame));
        Button(A::Inspect,TEXT("Inspect"),TEXT("Rotate and zoom the workshop model"));break;
    case Pg::Inspect:Heading=TEXT("Inspect");
        Button(A::Back,TEXT("Done"),M.InspectFrom==Pg::Home?TEXT("Return to free flight"):TEXT("Return to the drone list"));break;
    case Pg::Power:Heading=TEXT("Motor setup");
        Button(A::Power0,TEXT("Freestyle"),TEXT("Progressive power for tight lines"),!F.activePower());
        Button(A::Power0+1,TEXT("Race"),TEXT("More pull at full throttle"),F.activePower()==1);break;
    case Pg::Payload:Heading=TEXT("Camera load");
        Button(A::Mass,FString::Printf(TEXT("%d g added"),S.Payload),TEXT("Adjust total mass above the 800 g base"));break;
    case Pg::Profiles:Heading=TEXT("Rate profile");
        for(int32 I=0;I<3;++I)Button(A::Slot0+I,FTunePanel::Label(B.rates[I].name),TEXT("Select matching rate and feel slots"),B.rate==I);
        Button(A::Tune,TEXT("Advanced tuning"),TEXT("Customize the selected quad"));break;
    case Pg::Settings:Heading=TEXT("Settings");break;
    case Pg::Flight:Heading=TEXT("Flight");
        Button(A::Lens,TEXT("FPV camera"),TEXT("Tilt, field of view and flight display"));
        Button(A::Practice,TEXT("Practice tools"),TEXT("God mode, sag, replay and flight logs"));
        Button(A::Controls,TEXT("Controls"),TEXT("Keyboard shortcuts and radio navigation"));
        Button(A::Tune,TEXT("Rates & tuning"),TEXT("Edit a separate draft before applying"));break;
    case Pg::Display:{
        Heading=TEXT("Display");
        const auto* User=GEngine->GetGameUserSettings();
        const auto Kind=User->GetFullscreenMode();
        Button(A::BlurToggle,TEXT("Motion blur"),S.Blur?TEXT("Turn off the current effect"):TEXT("Enable motion blur"),S.Blur!=0);
        Button(A::Video,TEXT("Graphics & sound"),TEXT("Quality, daylight, blur strength and volume"));
        Button(A::Mode0,TEXT("Windowed"),TEXT("Resize freely or pick a size"),Kind==EWindowMode::Windowed);
        Button(A::Mode0+1,TEXT("Borderless"),TEXT("Use the desktop without a frame"),Kind==EWindowMode::WindowedFullscreen);
        Button(A::Mode0+2,TEXT("Fullscreen"),TEXT("Fill the display"),Kind==EWindowMode::Fullscreen);
        Button(A::Size,TEXT("Window size"),FString::Printf(TEXT("Current viewport    %.0f × %.0f"),W,H));break;}
    case Pg::Size:Heading=TEXT("Window size");
        for(int32 I=0;I<5;++I){const auto P=M.Resolution(I);Button(A::Size0+I,FString::Printf(TEXT("%d × %d"),P.X,P.Y),
            I==0?TEXT("60%   /   Default"):I==1?TEXT("75% of desktop"):I==2?TEXT("90% of desktop"):TEXT("16:9 window"));}break;
    case Pg::Video:Heading=TEXT("Graphics & sound");
        Button(A::Quality,TEXT("Graphics"),RedLineFPV::QualityNames[RedLineFPV::Detail]);
        Button(A::Day,TEXT("Daylight"),RedLineFPV::LightingNames[S.Light.Look]);
        Button(A::Blur,TEXT("Motion blur"),S.Blur==0?TEXT("Off"):S.Blur==1?TEXT("Light"):TEXT("Film"));
        Button(A::Volume,TEXT("Motor volume"),S.Volume?Dig(S.Volume)+TEXT(" / 3"):FString(TEXT("Muted")));break;
    case Pg::Lens:Heading=TEXT("FPV camera");
        Button(A::Tilt,TEXT("Camera tilt"),FString::Printf(TEXT("%.0f° above level"),F.tilt()));
        Button(A::Fov,TEXT("Field of view"),FString::Printf(TEXT("%.0f° horizontal at 16:9   /   %.1f° vertical"),S.ViewAngle,RedLineFPV::VerticalAngle(S.ViewAngle)));
        OnOff(A::Overlay,TEXT("Flight display"),S.bOverlay);break;
    case Pg::Practice:Heading=TEXT("Practice tools");
        OnOff(A::God,TEXT("God mode"),C.god);OnOff(A::Sag,TEXT("Battery sag"),C.sag);
        Button(A::Mark,TEXT("Mark location"),TEXT("Remember this position and motion"));
        Button(A::Recall,TEXT("Return to mark"),S.bMarked?TEXT("Restore the saved line"):TEXT("Set a mark first"));
        Button(A::Rewind,TEXT("Rewind"),TEXT("Go back up to three seconds"));
        Button(A::Replay,TEXT("Replay"),TEXT("Watch the most recent flight"));
        Button(A::Record,S.PilotLog.Active()?TEXT("Stop & save log"):TEXT("Record local flight log"),TEXT("Inputs, motor commands and frame timing"));break;
    case Pg::Radio:Heading=TEXT("Controller");
        Button(A::Source,TEXT("Input device"),MissingUSB?TEXT("USB disconnected   /   Switch to keyboard"):C.usb?TEXT("USB radio"):TEXT("Keyboard"));
        Button(A::Switch,TEXT("Next controller"),S.Radio.Device==INDEX_NONE?FString(TEXT("No radio connected")):S.Radio.Label());
        Button(A::Setup,TEXT("Calibrate"),TEXT("Measure all four stick directions"));
        Button(A::Bind,TEXT("Arm switch"),TEXT("Hold one switch to bind, none to clear"));
        OnOff(A::Nav,TEXT("Stick navigation"),S.Nav.active);
        if(C.usb)Button(A::InputAssist,TEXT("Keyboard assist"),TEXT("Inactive while using a USB radio"));
        else OnOff(A::InputAssist,TEXT("Keyboard assist"),C.assist);
        Button(A::Forget,S.bConfirmForget?TEXT("Confirm removal"):TEXT("Forget controller"),TEXT("Remove the saved mapping for this radio"));break;
    case Pg::Calibrate:Heading=TEXT("Calibration");
        Button(A::Confirm,TEXT("Capture position"),RedLineFPV::Prompts[FMath::Clamp(S.Radio.Stage,0,9)]);
        if(S.Radio.Stage==0){if(S.Radio.HasPreset())Button(A::Preset,TEXT("Use preset"),TEXT("Keep the throttle low and sticks centered"));
            Button(A::Bind,TEXT("Arm switch"),TEXT("Hold one switch while selecting"));
            Button(A::Switch,TEXT("Next controller"),S.Radio.Label());}break;
    case Pg::Controls:Heading=TEXT("Controls");
        Button(A::Next,TEXT("Next page"),FString::Printf(TEXT("Page %d of 3"),M.Sheet+1));
        Button(A::Previous,TEXT("Previous page"),TEXT("Review the last section"));break;
    case Pg::Exit:Heading=TEXT("Close RedLine?");
        Button(A::Back,TEXT("Cancel"),TEXT("Return to your setup"));
        if(M.Parent==Pg::Pause)Button(A::Return,TEXT("Quit to menu"),TEXT("Leave this flight"));
        Button(A::Quit,TEXT("Quit to desktop"),TEXT("End this session"));break;
    #include "DeskFields.inl"
    default:break;
    }
    Label(Heading,L,Home?133:126,432,Home?2.46f:1.92f,White);
    if(Home){
        Chip(A::Settings,TEXT("Settings"),L,637,216,70);
        Chip(A::Exit,TEXT("Quit to desktop"),L+228,637,203,70);
        Chip(A::Inspect,TEXT("Inspect"),R-172,710,172,64);
    }else if(!Pause&&M.View!=Pg::Settings&&M.View!=Pg::Exit){
        if(M.View!=Pg::Inspect)Chip(A::Back,TEXT("<   Back"),X,30,152);
        if(M.View!=Pg::Calibrate&&M.View!=Pg::Flight)Chip(A::Reset,TEXT("Reset to default"),R-206,30,206);
    }
    #include "DeskDetail.inl"
    return;
}
