// Paused pilot only. Shared scale with the flight menu, including hit regions.
if(S.Tuning.bOpen && S.Radio.Stage<0)
{
    const auto& T=S.Tuning;
    const auto& Data=T.Data();
    const auto& Rates=Data.rates[Data.rate];
    const auto& Feel=Data.feels[Data.feel];
    const auto& V=Feel.feel;
    const auto& A=Rates.rates.axis[T.Axis];
    const auto Type=Rates.rates.kind;
    const bool Actual=Type==FTunePanel::FKind::Actual, BF=Type==FTunePanel::FKind::Betaflight;
    const float X=(W/U-1100.f)*.5f,Y=(H/U-742.f)*.5f;
    const bool Radio=S.Radio.bReady && !S.bProof;
    T.Buttons.Reset();
    Box(0,0,W/U,H/U,FLinearColor(.002f,.003f,.005f,.47f));
    Box(X,Y,1100,742,Deep);Box(X,Y,1100,4,Red);
    auto Label=[&](const FString& Title,float Left,float Top,float Width,float Scale,FLinearColor Color,bool RightJust=false){
        Fit(Title,X+Left,Y+Top,Width,Scale,Color,RightJust);
    };
    auto Tap=[&](int32 Id,const FString& Title,float Left,float Top,float Width,float Height,bool Active=false){
        FTunePanel::FAction B{(X+Left)*U,(Y+Top)*U,Width*U,Height*U,Id};
        const bool Hot=!T.bName&&MX>=B.X&&MX<B.X+B.W&&MY>=B.Y&&MY<B.Y+B.H;
        T.Buttons.Add(B);
        Box(X+Left,Y+Top,Width,Height,Active?Red:Hot?Hover:Chip);
        if(T.bStickNav && T.Focus()==Id){
            Box(X+Left,Y+Top,Width,3,White);
            Box(X+Left,Y+Top,4,Height,White);
        }
        Label(Title,Left+12,Top+Height*.5f,Width-24,1.085f,White);
    };
    const auto Percent=[](int32 N){return FString::Printf(TEXT("%d %%"),N);};
    const auto DPS=[](double N){return FString::Printf(TEXT("%.0f deg/s"),N);};
    const auto Decimal=[](int32 N){return FString::Printf(TEXT("%.2f"),N*.01);};
    int32 LineIndex=0;
    auto Field=[&](const TCHAR* Key,const FString& Value){
        const int32 I=LineIndex++,Id=100+3*I;
        const float Top=153+I*51;
        const bool Sel=I==T.Row && (!T.bStickNav||T.Command==0);
        if(Sel){Box(X+25,Y+Top,498,46,Chip);Box(X+25,Y+Top,3,46,Orange);}
        T.Buttons.Add(FTunePanel::FAction{(X+28)*U,(Y+Top)*U,401*U,46*U,Id+1});
        Label(Key,40,Top+23,176,1.11f,Sel?Paper:Muted);
        Label(Value,215,Top+23,204,1.16f,White,true);
        Tap(Id,TEXT("-"),435,Top+4,38,38);
        Tap(Id+2,TEXT("+"),479,Top+4,38,38);
    };
    static const TCHAR* Axes[]={TEXT("Roll"),TEXT("Pitch"),TEXT("Yaw")};
    Label(TEXT("RedLine FPV    /    FLIGHT TUNING"),28,40,535,1.60f,Paper);
    Label(FString::Printf(TEXT("%s     /     %s"),RedLineFPV::Builds[T.Quad],Mode),565,40,507,1.13f,Muted,true);
    Tap(1,TEXT("1     RATES"),26,78,169,47,T.Page==0);
    Tap(2,TEXT("2     FEEL"),200,78,140,47,T.Page==1);
    Tap(3,TEXT("3     THROTTLE + POWER"),345,78,262,47,T.Page==2);
    Tap(24,TEXT("F6   V5.1 Classic rates"),634,78,244,47);
    Tap(25,T.bStickNav?TEXT("J   Stick nav on"):Radio?TEXT("J   Stick nav off"):TEXT("USB inactive"),885,78,188,47,T.bStickNav);
    Field(T.Page?TEXT("Feel profile"):TEXT("Rate profile"),FString::Printf(TEXT("%d   %s"),1+(T.Page?Data.feel:Data.rate),*FTunePanel::Label(T.Page?Feel.name:Rates.name)));
    if(T.Page==0){
        Field(TEXT("Rate type"),Rates.legacy?TEXT("V5.1 Classic"):Actual?TEXT("Actual"):BF?TEXT("Betaflight"):TEXT("Quick"));
        if(!Rates.legacy){
            Field(TEXT("Axis"),Axes[T.Axis]);
            Field(Actual?TEXT("Center sensitivity"):TEXT("RC rate"),Actual?DPS(A.rc*10.):Decimal(A.rc));
            Field(BF?TEXT("Super rate"):TEXT("Max rate"),BF?Decimal(A.max):DPS(A.max*10.));
            Field(BF?TEXT("RC expo"):TEXT("Expo"),Decimal(A.expo));
            Field(TEXT("Rate limit"),DPS(A.limit));
            if(!Actual&&!BF)Field(TEXT("Quick RC expo"),Rates.rates.quickExpo?TEXT("On"):TEXT("Off"));
        }
        else{
            Label(TEXT("Original V5.1 roll, pitch and yaw."),40,316,460,1.19f,Paper);
            Label(TEXT("Select a different type to edit this slot."),40,352,460,1.06f,Muted);
        }
    }else if(T.Page==1){
        Field(TEXT("Feedforward"),V.classic?TEXT("Classic"):FString::FromInt(V.ff));
        Field(TEXT("RC smoothing"),V.classic?TEXT("Off"):V.hz?FString::Printf(TEXT("%d Hz"),V.hz):TEXT("Auto"));
        Field(TEXT("Throttle boost"),V.boost?FString::FromInt(V.boost):TEXT("Off"));
        Field(TEXT("Boost cutoff"),FString::Printf(TEXT("%d Hz"),V.boostHz));
        Label(TEXT("Boost sharpens brief throttle moves above hover."),40,442,470,1.09f,Paper);
        const double Hz=Radio?S.Radio.ReportHz():0.;
        Label(Hz>0?FString::Printf(TEXT("USB reports    %.0f Hz"),Hz):
            TEXT("Auto uses 120 Hz until the USB rate is known."),40,474,470,1.06f,Muted);
        Label(TEXT("Lower filter cutoffs add delay."),40,506,470,1.06f,Muted);
    }else{
        Field(TEXT("Throttle mid"),Percent(V.mid));Field(TEXT("Throttle expo"),Percent(V.expo));
        Field(TEXT("Throttle limit"),Percent(V.limit));Field(TEXT("Limit mode"),V.clip?TEXT("Clip"):TEXT("Scale"));
        Field(TEXT("Motor idle"),Decimal(V.idle)+TEXT(" %"));
        Field(TEXT("Motors"),FTunePanel::PowerLabel(Data.power));
        Label(TEXT("Same airframe and battery. Different motors."),40,535,465,1.04f,Muted);
    }
    const bool Power=T.Page==2;
    const float Left=576,Top=213,Dx=469,Dy=236;
    auto Preview=F;
    if(Power){
        Preview.cfg.tuning=rl::tune::selected(Data);
        Preview.refreshThrust();
    }
    const auto ValueAt=[&](double Stick){
        if(Power)return 100.*Preview.staticThrust(rl::tune::throttle(V,Stick))/Preview.staticThrust(1.);
        if(Rates.legacy)return rl::stickRate(Stick,T.Axis==2)/rl::DegreesToRadians;
        return rl::tune::dps(Rates.rates,T.Axis,Stick);
    };
    const double Limit=ValueAt(1.), Span=Power?100.:FMath::Max(1.,Limit);
    auto Plot=[&](double Stick){
        const float Px=Left+Dx*(Power?Stick:.5+.5*Stick);
        const float Py=Top+Dy*(Power?1.-ValueAt(Stick)/Span:.5-.5*ValueAt(Stick)/Span);
        return FVector2D(Px,Py);
    };
    Label(Power?TEXT("Static thrust"):FString(Axes[T.Axis])+TEXT("   /   Target rate"),Left,175,260,1.29f,Paper);
    Label(Power?Percent(FMath::RoundToInt(Limit)):DPS(Limit),Left+263,175,Dx-263,1.37f,Orange,true);
    Box(X+Left,Y+Top,Dx,Dy,FLinearColor(.011f,.016f,.024f));
    for(int32 I=0;I<5;++I){
        Box(X+Left+I*Dx/4,Y+Top,1,Dy,I==2?Rule:Chip);
        Box(X+Left,Y+Top+I*Dy/4,Dx,1,I==2?Rule:Chip);
    }
    auto Prev=Plot(Power?0.:-1.);
    for(int32 J=1;J<=120;++J){
        auto Pnt=Plot(Power?J/120.:J/60.-1.);
        DrawLine((X+Prev.X)*U,(Y+Prev.Y)*U,(X+Pnt.X)*U,(Y+Pnt.Y)*U,Orange,2.4f*U);
        Prev=Pnt;
    }
    const auto Live=Radio?S.Radio.Read():rl::Sticks{};
    const double Stick=Radio?(Power?Live.throttle:T.Axis==0?Live.roll:T.Axis==1?Live.pitch:Live.yaw):
        (PlayerOwner->IsInputKeyDown(EKeys::D)?1.:(!Power&&PlayerOwner->IsInputKeyDown(EKeys::A)?-1.:0.));
    const auto Dot=Plot(Stick);
    Box(X+Dot.X-6,Y+Dot.Y-6,12,12,White);Box(X+Dot.X-3,Y+Dot.Y-3,6,6,Red);
    Label(FString::Printf(TEXT("%s     %.0f %%"),Radio?TEXT("Live stick"):TEXT("A / D preview"),100.*Stick),Left,475,260,1.1f,Muted);
    Label(Power?Percent(FMath::RoundToInt(ValueAt(Stick))):DPS(ValueAt(Stick)),Left+273,475,Dx-273,1.18f,White,true);
    if(!T.Page){Tap(22,TEXT("Ctrl V    Paste rate lines"),Left,506,227,42);Tap(23,TEXT("Ctrl C    Copy rate lines"),Left+234,506,235,42);}
    else if(Power)Label(FString::Printf(TEXT("%s   /   %.0f g   /   %.1f N before voltage sag"),
        FTunePanel::PowerLabel(Data.power),1000.*Preview.mass,4.*Preview.staticThrust(1.)),Left,527,469,1.11f,Muted);
    else Label(TEXT("This graph shows the rate before filtering."),Left,527,469,1.11f,Muted);
    Box(X+26,Y+573,1047,1,Rule);
    Tap(19,TEXT("F3   Rename"),26,593,143,42);Tap(20,T.Pending==20?TEXT("F4   Confirm copy"):TEXT("F4   Copy to next"),176,593,179,42);
    Tap(21,T.Pending==21?TEXT("F5   Confirm"):TEXT("F5   Reset slot"),362,593,161,42);
    if(Radio){
        Label(T.bStickNav?TEXT("Pitch selects rows and tabs. Roll changes values or tabs."):
            TEXT("Idle throttle, center sticks, then hold yaw left 1 s."),545,601,525,1.f,Muted,true);
        Label(!T.bStickNav?TEXT("Arrows edit    /    Tab changes page    /    Shift x10"):
            !S.Nav.idle?TEXT("Lower throttle and center sticks to continue."):
            S.Nav.pending!=RedLineNav::Action::Noop?TEXT("Center both sticks to confirm."):
            TEXT("Hold yaw right to select or left to discard, then center."),
            545,629,525,1.f,Orange,true);
        Box(X+550,Y+644,520*S.Nav.progress,3,Orange);
    }else Label(TEXT("Arrows select and edit    /    Shift x10    /    Tab changes page"),555,615,516,1.f,Muted,true);
    Label(T.Info.IsEmpty()?TEXT("Apply saves this quad's settings and returns it to the pad."):T.Info,27,686,559,1.08f,T.Info.IsEmpty()?Muted:Orange);
    Tap(12,TEXT("Esc    Discard"),608,658,176,56);Tap(11,TEXT("Enter    Apply and return"),792,658,281,56,true);
    if(T.bName){
        Box(X,Y,1100,742,FLinearColor(0,0,0,.7f));Box(X+141,Y+61,818,620,Deep);
        Label(TEXT("Rename profile"),173,103,470,1.45f,White);
        Label(FString::Printf(TEXT("%d / 18"),T.Name.Len()),715,104,206,1.13f,Muted,true);
        Label(T.Name+TEXT("_"),175,161,710,1.63f,Orange);
        for(int32 I=0;I<70;++I){
            const float LX=175+I%10*75,LY=205+I/10*51;
            Box(X+LX,Y+LY,69,45,I==T.Letter&&T.bStickNav?Red:Chip);
            Label(FTunePanel::KeyText(I),LX+10,LY+22,51,1.16f,Paper);
        }
        Label(T.bStickNav?TEXT("Pitch and roll move. Hold yaw right, then center to choose. Yaw left cancels."):
              TEXT("Type a name. Enter keeps it and Escape cancels."),175,593,740,1.08f,Paper);
        Label(!T.Info.IsEmpty()?T.Info:!T.bStickNav&&Radio?TEXT("Hold yaw left with throttle low for 1 s to navigate."):
              T.bStickNav&&!S.Nav.idle?TEXT("Lower throttle to navigate."):
              TEXT("Use letters, numbers, spaces, periods or hyphens."),175,632,743,1.f,Muted);
        Box(X+175,Y+652,743*S.Nav.progress,3,Orange);
    }
    return;
}
