if(M.WaitRadio){
    if(M.View==Pg::Radio&&S.Radio.bReady&&Config.usb&&S.Radio.Stage<0){
        M.WaitRadio=false;S.bConfirmForget=false;Go(Pg::Ready);return;
    }
    if(M.View!=Pg::Radio&&M.View!=Pg::Calibrate&&M.View!=Pg::Options)M.WaitRadio=false;
}
if(M.View==Pg::Ready){
    // Require an observed OFF then ON at idle on the same connected radio.
    // A high switch at boot, reconnect, focus regain or after a failed attempt
    // is never enough. Any other input takes priority over the edge.
    const bool BoundRadio=Config.usb&&S.Radio.bReady&&S.Radio.ArmButton;
    const bool WatchArm=BoundRadio&&S.Radio.Stage<0&&S.Readiness.IsReady()&&!S.NeedsLowThrottle()&&M.HomeInput==1;
    if(BoundRadio&&Id==A::Launch){M.ArmLow=false;return;}
    if(!WatchArm)M.ArmLow=false;
    else if(!S.Radio.Armed()){
        M.ArmLow=true;M.ArmSlot=S.Radio.Device;M.ArmIdentity=S.Radio.Hardware;M.ArmLink=S.Radio.Connection;
    }else{
        if(M.ArmLow&&M.ArmSlot==S.Radio.Device&&M.ArmIdentity==S.Radio.Hardware&&M.ArmLink==S.Radio.Connection&&
            !Id&&!Move&&!Dir&&!Tap&&!Wheel&&RC==NavEvent::Noop)Id=A::Launch;
        M.ArmLow=false;
    }
}
auto Edit=[&](int32 Kind,int32 Value,int32 Lo,int32 Hi){
    M.Field=Kind;M.Num=Value;M.Lower=Lo;M.Upper=Hi;
    M.LastFocus=int32(M.View);Go(Pg::Edit);
};
auto TunePage=[&](int32 PageId){
    if(!T.bOpen)T.Open(Config.frame,S.Nav.active);
    T.Select(PageId);M.Advanced=false;
    Go(PageId==0?Pg::Rates:PageId==1?Pg::Feel:Pg::Throttle);
};
auto OpenTune=[&](){if(!T.bOpen)T.Open(Config.frame,S.Nav.active);Go(Pg::Tune);};
auto Options=[&](int32 Which){
    M.OptionsFrom=M.View;M.ReturnFocus=M.Selected;M.Option=Which;Go(Pg::Options);
};
auto CloseOptions=[&](){Go(M.OptionsFrom);M.Selected=M.ReturnFocus;};
if(M.View==Pg::Settings&&Id!=A::Back)M.CategoryFocus=M.Selected;
if(Id==A::Display||Id==A::Radio)M.CategoryFrom=M.View==Pg::Ready?Pg::Ready:M.View==Pg::Settings?Pg::Settings:M.Parent;
if(Id==A::Back){
    switch(M.View){
    case Pg::Ready:Go(Pg::Home);break;
    case Pg::Home:Go(Pg::Exit);break;
    case Pg::Pause:S.Play();break;
    case Pg::Exit:Go(M.Parent);break;
    case Pg::Radio:case Pg::Display:
        S.bConfirmForget=false;Go(M.CategoryFrom);
        if(M.View==Pg::Settings)M.Selected=M.CategoryFocus;
        break;
    case Pg::Options:CloseOptions();break;
    case Pg::Pads:Go(Pg::Levels);break;
    case Pg::Inspect:Go(M.InspectFrom);break;
    case Pg::Profiles:case Pg::Power:case Pg::Payload:Go(Pg::Drone);break;
    case Pg::Edit:Go(Pg(M.LastFocus));break;
    case Pg::Size:Go(Pg::Display);break;
    case Pg::Controls:case Pg::Lens:case Pg::Practice:Go(Pg::Flight);break;
    case Pg::Video:Go(Pg::Display);break;
    case Pg::Flight:Go(Pg::Settings);M.Selected=M.CategoryFocus;break;
    case Pg::More:case Pg::Rates:case Pg::Throttle:case Pg::Feel:Go(Pg::Tune);break;
    case Pg::Tune:T.bOpen=false;Go(M.TuneFromFlight?Pg::Flight:M.Parent==Pg::Home?Pg::Drone:Pg::Pause);break;
    default:Go(M.Parent);break;
    }
    return;
}
if(M.View==Pg::Options&&(Id==A::Reset||(Id>=A::Option0&&Id<A::Option0+4))){
    int32 Pick=Id-A::Option0;
    if(Id==A::Reset){
        Pick=M.Option==A::Volume?2:M.Option==A::Day||M.Option==A::Blur?1:0;
        if(M.Option==A::Source)Pick=S.Radio.bReady?1:0;
        if(M.Option==A::Field0+6)Pick=rl::tune::defaultsBook().frames[T.Quad].power;
    }
    switch(M.Option){
    case A::Source:
        if(Pick&&!S.Radio.bReady&&S.Radio.Device==INDEX_NONE){S.Tell(TEXT("Connect a USB joystick first."));return;}
        if(Id==A::Reset&&!Pick&&!S.bKeyboardSelected){S.Tell(TEXT("Choose Keyboard or connect a radio."));return;}
        if(!Pick&&Id!=A::Reset)S.bKeyboardSelected=true;
        if((Pick!=0)!=Config.usb)Activated=EKeys::J;
        break;
    case A::Quality:RedLineFPV::Detail=Pick;RedLineFPV::ApplyDetail();break;
    case A::Volume:S.Volume=Pick;break;
    case A::Day:S.Light.Set(GetWorld(),Pick);break;
    case A::Blur:S.Blur=Pick;if(Pick)M.LastBlur=Pick;break;
    case A::Field0:
        if(T.Page==0)D.rate=Pick;else D.feel=Pick;
        M.Advanced=false;T.Pending=0;T.Info.Reset();break;
    case A::Field0+1:{
        auto& DraftRate=D.rates[D.rate];
        if(DraftRate.legacy||int32(DraftRate.rates.kind)!=Pick){
            DraftRate.legacy=false;DraftRate.rates=rl::tune::defaults(FTunePanel::FKind(Pick));
            T.Info=TEXT("Curve changed. Starting values loaded for each axis.");
        }
        T.Pending=0;break;
    }
    case A::Field0+2:T.Axis=Pick;break;
    case A::Field0+6:D.power=Pick;break;
    default:return;
    }
    CloseOptions();
    if(M.View==Pg::Video){S.SavePractice();S.bCut=true;}
    if(Activated!=EKeys::J)return;
    // Source changes still use the receiver's normal calibration and idle gates below.
    Id=A::SwitchSource;
}
if(Id==A::Reset){
    switch(M.View){
    case Pg::Size:case Pg::Display:M.SetWindow(GetWorld(),0);break;
    case Pg::Video:S.Blur=1;S.Volume=2;S.Light.Set(GetWorld(),1);RedLineFPV::Detail=0;RedLineFPV::ApplyDetail();break;
    case Pg::Lens:Config.tilt=10;S.ViewAngle=110;Camera->SetFieldOfView(110);break;
    case Pg::Practice:Config.god=true;S.bOverlay=true;Config.sag=true;break;
    case Pg::Levels:case Pg::Pads:
        M.Site=M.Target=M.Parent==Pg::Pause?M.Here:0;M.Pad=M.Selected=M.Sheet=0;M.Dirty=true;
        if(M.Parent==Pg::Pause){S.Pad=0;S.Landing=INDEX_NONE;S.Reset();}
        break;
    case Pg::Radio:S.bConfirmForget=false;S.Nav.clear();break;
    case Pg::Controls:M.Sheet=0;break;
    case Pg::Edit:{
        M.Num=M.Field==A::Mass?35:M.Field==A::Tilt?30:110;
        if(M.Field>=A::Field0&&M.Field<A::Field0+8){
            const int32 Row=M.Field-A::Field0;
            const auto Factory=rl::tune::defaultsBook().frames[T.Quad];
            const auto& Feel=Factory.feels[D.feel].feel;
            const auto Kind=D.rates[D.rate].rates.kind;
            const auto& Rates=Factory.rates[D.rate].rates;
            const auto AxisDefault=(Rates.kind==Kind?Rates:rl::tune::defaults(Kind)).axis[T.Axis];
            const int32 Values[3][8]={{0,0,0,AxisDefault.rc,AxisDefault.max,AxisDefault.expo,AxisDefault.limit,0},
                {0,Feel.ff,Feel.hz,Feel.boost,Feel.boostHz},{0,Feel.mid,Feel.expo,Feel.limit,0,Feel.idle}};
            M.Num=FMath::Clamp(Values[T.Page][Row],M.Lower,M.Upper);
        }
        M.Typed.Reset();break;
    }
    case Pg::Inspect:M.Zoom=1;M.Pitch=M.Yaw=0;break;
    case Pg::Tune:case Pg::Rates:case Pg::Throttle:case Pg::Feel:case Pg::More:
        T.Confirm(21);break;
    case Pg::Drone:case Pg::Payload:S.Payload=35;Choose(0);break;
    case Pg::Power:case Pg::Profiles:{
        auto& Saved=T.Book.frames[Config.frame];
        const auto Factory=rl::tune::defaultsBook().frames[Config.frame];
        if(M.View==Pg::Power)Saved.power=Factory.power;
        else{Saved.rate=Factory.rate;Saved.feel=Factory.feel;}
        Commit();break;
    }
    case Pg::Ready:case Pg::Flight:return;
    case Pg::Settings:M.SetWindow(GetWorld(),0);S.Volume=2;S.Blur=1;S.ViewAngle=110;Config.tilt=10;Camera->SetFieldOfView(110);break;
    default:M.Site=M.Pad=0;S.Payload=35;Choose(0);break;
    }
    S.SavePractice();return;
}
if(Id>=A::Site0&&Id<A::Site0+3){M.Target=Id-A::Site0;Go(Pg::Pads);return;}
if(Id>=A::Pad0&&Id<A::Pad0+11){
    M.Site=M.Target;M.Pad=Id-A::Pad0;M.Dirty=true;
    if(M.Parent==Pg::Pause){M.Parent=Pg::Home;S.Landing=INDEX_NONE;S.Reset();}
    Go(Pg::Home);return;
}
if(Id>=A::Quad0&&Id<A::Quad0+4){Choose(Id-A::Quad0);return;}
if(Id>=A::Power0&&Id<A::Power0+2){T.Book.frames[Config.frame].power=Id-A::Power0;Commit();return;}
if(Id>=A::Slot0&&Id<A::Slot0+3){
    if(M.View==Pg::Profiles){
        auto& B=T.Book.frames[Config.frame];B.rate=B.feel=Id-A::Slot0;Commit();
    }else{T.Row=0;T.Edit(1,1);}
    return;
}
if(Id>=A::Mode0&&Id<A::Mode0+3){M.SetWindow(GetWorld(),Id-A::Mode0);return;}
if(Id>=A::Size0&&Id<A::Size0+5){M.SetWindow(GetWorld(),0,Id-A::Size0);return;}
if(Id>=A::Field0&&Id<A::Field0+8){
    const int32 Row=Id-A::Field0;
    T.Row=Row;
    const auto& R=D.rates[D.rate].rates;
    const auto& AxisData=R.axis[T.Axis];
    const auto& Feel=D.feels[D.feel].feel;
    if(Row==0||(T.Page==0&&Row<=2)||(T.Page==2&&Row==6)){
        if(Dir)T.Edit(Dir<0?-1:1,1);
        else Options(Id);
    }
    else if((T.Page==0&&Row==7)||(T.Page==2&&Row==4))T.Edit(Dir<0?-1:1,1);
    else if(T.Page==0){
        const int32 Values[]={AxisData.rc,AxisData.max,AxisData.expo,AxisData.limit};
        const int32 Lows[]={1,0,0,200},Highs[]={rl::tune::rate_detail::rcMax(R.kind),rl::tune::rate_detail::peakMax(R.kind),100,1998};
        Edit(Id,Values[Row-3],Lows[Row-3],Highs[Row-3]);
    }else if(T.Page==1){
        const int32 Values[]={Feel.ff,Feel.hz,Feel.boost,Feel.boostHz};
        const int32 Highs[]={250,255,100,50};
        Edit(Id,Values[Row-1],Row==4?5:0,Highs[Row-1]);
    }else{
        const int32 Values[]={Feel.mid,Feel.expo,Feel.limit,0,Feel.idle};
        Edit(Id,Values[Row-1],Row==3?1:0,Row==5?2000:100);
    }
    return;
}
if(Id==A::Accept){
    const int32 Value=M.Num;
    if(M.Field==A::Mass){S.Payload=Value;Commit();}
    else if(M.Field==A::Tilt){Config.tilt=Value-20.;S.bCut=true;S.SavePractice();}
    else if(M.Field==A::Fov){S.ViewAngle=Value;Camera->SetFieldOfView(S.ViewAngle);S.bCut=true;S.SavePractice();}
    else{
        const int32 Row=M.Field-A::Field0;
        auto& V=D.feels[D.feel].feel;
        auto& Rate=D.rates[D.rate].rates.axis[T.Axis];
        if(T.Page==0){int* Values[]={&Rate.rc,&Rate.max,&Rate.expo,&Rate.limit};*Values[Row-3]=Value;}
        if(T.Page==1){int* Values[]={&V.ff,&V.hz,&V.boost,&V.boostHz};*Values[Row-1]=Value;V.classic=false;}
        if(T.Page==2){int* Values[]={&V.mid,&V.expo,&V.limit,nullptr,&V.idle};*Values[Row-1]=Value;V.classic=false;}
    }
    Go(Pg(M.LastFocus));return;
}
switch(Id){
case A::Exit:Go(Pg::Exit);return;
case A::Quit:if(!GIsEditor&&!S.bProof){M.RememberWindow(GetWorld());FPlatformMisc::RequestExit(false);}return;
case A::Launch:{
    // Never turn an Enter/Space shortcut, radio event or an old USB hit
    // target into consent to fly with the keyboard after a source change.
    const int32 CurrentHomeInput=Config.usb?1:S.RequiresInputChoice()?0:2;
    const bool StartPage=M.View==Pg::Home||M.View==Pg::Ready;
    if(StartPage&&M.HomeInput!=CurrentHomeInput){
        S.Tell(TEXT("Input changed. Check Controller, then select Fly again."));return;
    }
    if(CurrentHomeInput==0){
        if(!StartPage||!Tap||M.Hot!=A::Launch){
            S.Tell(TEXT("Connect your radio in USB Joystick mode, or select keyboard."));return;
        }
        if(!S.Readiness.IsReady()||S.NeedsLowThrottle()){
            S.Tell(TEXT("Wait for the flight area and release the climb key."));return;
        }
        S.bKeyboardSelected=true;
    }
    if(M.View==Pg::Ready&&M.Site==M.Here&&M.Pad==S.Pad){
        S.Play();M.InFlight=!S.bPaused;return;
    }
    Fly();return;}
case A::ResetFlight:
    if(M.View==Pg::Settings&&M.Parent==Pg::Home){
        M.Site=M.Target=M.Pad=0;S.Payload=35;Choose(0);
        S.Tell(TEXT("La Rotonde, Traverse and My quad restored."));
    }
    return;
case A::Resume:S.Play();return;
case A::Restart:
    if(Config.usb)S.bNeedsIdle=true;
    if(!S.CanStart())return;
    S.Landing=INDEX_NONE;S.Reset();S.Play();return;
case A::Return:M.Parent=Pg::Home;S.Landing=INDEX_NONE;S.Reset();Go(Pg::Home);return;
case A::Levels:Go(Pg::Levels);M.Target=M.Site;return;
case A::Drone:Go(Pg::Drone);return;
case A::Power:Go(Pg::Power);return;
case A::Inspect:M.InspectFrom=M.View;Go(Pg::Inspect);return;
case A::Payload:Go(Pg::Payload);return;
case A::Mass:Edit(A::Mass,S.Payload,0,rl::MaxCameraGrams);return;
case A::Profiles:Go(Pg::Profiles);return;
case A::Settings:M.CategoryFocus=0;Go(Pg::Settings);return;
case A::Display:Go(Pg::Display);return;
case A::Flight:Go(Pg::Flight);return;
case A::BlurToggle:
    if(S.Blur){M.LastBlur=S.Blur;S.Blur=0;}else S.Blur=M.LastBlur;
    S.SavePractice();S.bCut=true;return;
case A::Size:Go(Pg::Size);return;
case A::Lens:Go(Pg::Lens);return;
case A::Video:Go(Pg::Video);return;
case A::Practice:Go(Pg::Practice);return;
case A::Controls:Go(Pg::Controls);return;
case A::Next:case A::Previous:M.Sheet=FTunePanel::Cycle(M.Sheet,Id==A::Next?1:-1,M.View==Pg::Pads?(RLD::Count(M.Target)+4)/5:3);M.Selected=0;return;
case A::Tilt:Edit(Id,int32(Config.tilt)+20,10,45);return;
case A::Fov:Edit(Id,int32(S.ViewAngle),80,135);return;
case A::Radio:M.WaitRadio=M.View==Pg::Ready&&!S.Radio.bReady;Go(Pg::Radio);S.bConfirmForget=false;return;
case A::Switch:if(!S.bProof&&S.Radio.NextController()){
        S.Nav.clear();S.PreviousRadio.Reset();S.bKeyboardSelected=false;Config.usb=false;S.bNeedsIdle=true;
        if(M.Parent==Pg::Home)M.Dirty=false;
        S.Reset();
    }
    else S.Tell(TEXT("No other controller is connected."));return;
case A::Bind:
    if(S.bProof||!S.Radio.bReady){S.Tell(TEXT("Connect and calibrate a radio first."));return;}
    S.bNeedsIdle=true;
    S.Tell(S.Radio.BindArm()?TEXT("Arming preference saved."):TEXT("Hold a single switch on a calibrated radio."));return;
case A::Forget:{
    if(S.bProof||!S.Radio.bReady||S.Radio.Device==INDEX_NONE){S.Tell(TEXT("Connect and calibrate a radio first."));return;}
    if(!S.bConfirmForget||M.ForgetHash!=S.Radio.Hardware){M.ForgetHash=S.Radio.Hardware;S.bConfirmForget=true;return;}
    const FString Forgotten=RLD::Desk::Section(S.Radio,true);
    if(S.Radio.Forget()){
        RLD::Desk::ClearQuick(Forgotten);S.Nav.clear();S.PreviousRadio.Reset();Config.usb=false;
        S.Reset();S.bKeyboardSelected=false;S.bNeedsIdle=true;S.Tell(TEXT("Controller forgotten. Calibrate to use it again."));
    }
    else S.Tell(TEXT("The saved controller mapping could not be removed."));
    S.bConfirmForget=false;return;}
case A::Nav:
    if(!S.Radio.bReady){S.Tell(TEXT("Connect and calibrate a radio first."));return;}
    S.Nav.active=!S.Nav.active;S.Nav.stop();M.Keyboard=S.Nav.active;return;
case A::Setup:Activated=EKeys::C;break;
case A::Source:Options(Id);return;
case A::SwitchSource:
    if((M.View==Pg::Ready||M.View==Pg::Home)&&Activated!=EKeys::J){
        if(!Config.usb||S.Radio.bReady||!Tap||M.Hot!=A::SwitchSource)return;
        Activated=EKeys::J;
    }
    break;
case A::InputAssist:
    if(Config.usb){S.Tell(TEXT("Choose Keyboard as the input device to adjust assist."));return;}
    Activated=EKeys::A;break;
case A::Record:Activated=EKeys::F8;break;
case A::Blur:case A::Quality:case A::Day:case A::Volume:Options(Id);return;
case A::Sag:Activated=EKeys::O;break;
case A::God:Activated=EKeys::G;break;
case A::Overlay:Activated=EKeys::H;break;
case A::Mark:if(!S.ZoneFor(S.Sim.pos).outside){S.Marker=S.Sim;S.bMarked=true;S.Tell(TEXT("Position saved."));}return;
case A::Recall:if(!S.bMarked){S.Tell(TEXT("Mark a location first."));return;}Activated=EKeys::F;break;
case A::Rewind:if(S.Memory.size()<=2){S.Tell(TEXT("Fly a line first."));return;}Activated=EKeys::T;break;
case A::Replay:if(S.Memory.size()<=2){S.Tell(TEXT("Fly a line first."));return;}Activated=EKeys::V;break;
case A::Tune:M.TuneFromFlight=M.View==Pg::Flight;OpenTune();return;
case A::Rates:case A::Feel:case A::Throttle:TunePage(Id-A::Rates);return;
case A::More:Go(Pg::More);return;
case A::ShowAll:M.Advanced=!M.Advanced;M.Selected=0;return;
case A::Rename:T.Rename();M.Field=A::Rename;Go(Pg::Edit);return;
case A::Copy:T.Confirm(20);return;
case A::Factory:T.Confirm(21);return;
case A::Classic:{
    if(!T.bOpen)OpenTune();
    const auto Fresh=rl::tune::defaultsBook().frames[T.Quad];
    auto& Loaded=T.Data();
    Loaded.rate=Loaded.feel=1;Loaded.rates[1]=Fresh.rates[1];Loaded.feels[1]=Fresh.feels[1];T.Info=TEXT("Classic selected in the draft.");return;
}
case A::Apply:
    if(!rl::tune::valid(T.Draft)||(!S.bProof&&!T.Write(T.Draft))){T.Info=TEXT("Could not save this profile.");return;}
    T.Book=T.Draft;T.bOpen=false;S.bPreferOwner=false;S.LoadTune();S.SavePractice();M.Dirty=true;
    S.Reset();Go(M.TuneFromFlight?Pg::Flight:M.Parent==Pg::Home?Pg::Drone:Pg::Pause);return;
case A::Paste:case A::Export:{
    if(S.bProof)return;
    auto& R=D.rates[D.rate];
    if(Id==A::Paste){
        FString Clip; FPlatformApplicationMisc::ClipboardPaste(Clip);
        if(Clip.Len()&&Clip.Len()<=16384&&rl::tune::importRates(R.rates,TCHAR_TO_UTF8(*Clip))){
            R.legacy=false;T.Info=TEXT("Imported into this draft.");
        }else T.Info=TEXT("No compatible rate commands.");
    }else if(!R.legacy){
        const auto Raw=rl::tune::exportRates(R.rates);FPlatformApplicationMisc::ClipboardCopy(UTF8_TO_TCHAR(Raw.c_str()));
        T.Info=TEXT("Rate commands copied.");
    }else T.Info=TEXT("Classic uses the original simulator curve.");
    return;
}
default:
    if(Move||Dir||T.bOpen||M.Proof||Tap||Wheel||M.Drag)return;
    if(Press(EKeys::Tab)){
        M.Pad=(M.Pad+1)%RLD::Count(M.Site);M.Dirty=true;
        if(M.Parent==Pg::Pause&&M.Site==M.Here){S.Pad=M.Pad;S.Landing=INDEX_NONE;S.Reset();}
        return;
    }
    break;
}
