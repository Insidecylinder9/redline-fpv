const auto SelectedId=M.Keyboard?M.Focus():M.Hot;
auto Image=[&](int32 Level,int32 Index,float PX,float PY,float DX,float DY){
    if(auto* Pic=M.Image(Level,Index)){
        const float Aspect=float(Pic->GetSizeX())/FMath::Max(1,Pic->GetSizeY());
        const float CropX=FMath::Min(1.f,DX/DY/Aspect),CropY=FMath::Min(1.f,Aspect*DY/DX);
        DrawTexture(Pic,PX*U,(PY+Y0)*U,DX*U,DY*U,(1-CropX)*.5f,(1-CropY)*.5f,CropX,CropY,FLinearColor::White,BLEND_Opaque);
    }
};
if(M.View==Pg::Settings){
    auto Group=[&](int32 I,int32 Id,const TCHAR* Name,const TCHAR* DetailText){
        const float PY=135+I*181.f;
        const bool Lit=Hit(Id,X,PY,Span,163);
        Plate(X,PY,Span,163,Lit);
        Rect(X,PY,5,163,Lit?White:Accent);
        Label(Name,X+32,PY+51,Span-112,2.05f,White);
        Label(DetailText,X+32,PY+111,Span-112,1.38f,Paper);
        Arrow(R-28,PY+81,Lit?White:Orange);
    };
    Label(TEXT("Settings"),X,71,Span,2.22f,White);
    Group(0,A::Flight,TEXT("Flight"),TEXT("FPV camera, practice, controls and tuning"));
    Group(1,A::Display,TEXT("Display"),TEXT("Window, motion blur, graphics and sound"));
    Group(2,A::Radio,TEXT("Radio"),TEXT("Input device, calibration and switches"));
    Chip(A::Back,M.Parent==Pg::Pause?TEXT("<   Back to pause"):TEXT("<   Back to home"),L,177,431,69);
    Label(TEXT("CURRENT SETUP"),L,308,430,1.09f,Dust);
    Label(Craft,L,356,430,1.77f,White);
    Label(FString::Printf(TEXT("%.0f g    /    %s"),F.mass*1000,Power),L,399,430,1.3f,Muted);
    Rect(L,496,431,1,Line);
    Label(FString::Printf(TEXT("%s   /   Blur %s"),RedLineFPV::QualityNames[RedLineFPV::Detail],
        S.Blur==0?TEXT("off"):S.Blur==1?TEXT("light"):TEXT("film")),L,438,431,1.23f,Paper);
    Label(FString::Printf(TEXT("Gravity   %.2f m/s²"),rl::Gravity),L,471,431,1.23f,Muted);
    Chip(A::Reset,TEXT("Reset display, camera and sound"),L,512,431,54);
    if(M.Parent==Pg::Home)Chip(A::ResetFlight,TEXT("Reset location and drone"),L,576,431,54);
    Chip(A::Exit,TEXT("Quit to desktop"),L,640,431,54);
}else if(M.Show){
    const float Y=Home?30.f:96.f;
    const float SizeY=M.View==Pg::Inspect?630.f:Home?656.f:470.f;
    M.Turn={0,X*U,(Y+Y0)*U,Span*U,SizeY*U};
    M.Hangar.Draw(Canvas,M.Turn.X,M.Turn.Y,M.Turn.W,M.Turn.H);
    if(Home){
        Rect(X,701,Span-193,1,Line);
        Label(TEXT("Drag to rotate     /     Scroll to zoom"),X,742,Span-207,1.42f,Paper);
    }else{
    const FString ModelTitle=FString::Printf(TEXT("%s    /    %s"),Craft,Power);
    float ModelW=0,ModelH=0;
    GetTextSize(ModelTitle,ModelW,ModelH,GEngine->GetMediumFont(),1.f);
    const float Plaque=FMath::Min(Span-24,ModelW*1.5f+34);
    Rect(X+12,Y+11,Plaque,44,FLinearColor(0,0,0,.78f));
    Rect(X+12,Y+11,3,44,Accent);
    Label(ModelTitle,X+29,Y+33,Plaque-34,1.5f,White);
    if(M.View!=Pg::Inspect){
        const auto& Parts=F.parts();
        const auto& Build=rl::detail::Layouts[C.frame];
        const double Weight=F.mass*rl::Gravity;
        const auto voltage=[&](double Drive){
            if(!C.sag)return 1.;
            double V=1.;
            for(int32 I=0;I<8;++I){
                const double L=Drive*V*V*V;
                const double Slope=L>Parts.hoverLoad?Parts.kPack:Parts.k0;
                V-=(V-1.+Parts.k0*FMath::Min(L,Parts.hoverLoad)+Parts.kPack*FMath::Max(0.,L-Parts.hoverLoad))/(1.+3.*Slope*Drive*V*V);
            }
            return V;
        };
        const double V=voltage(1.),Thrust=4.*Parts.peak*V*V;
        // Level equilibrium, using the same two body axes as the solver.
        // W tan(pitch) = aft drag at full forward airspeed. Balance the
        // remaining forces on the thrust axis with this pitch, in still air.
        double Lo=0,Hi=250;
        for(int32 I=0;I<24;++I){
            const double Trial=.5*(Lo+Hi);
            const auto Resistance=[&](int32 J){
                return Trial*(V*Parts.rotorDrag[J]+.5*1.225*Trial*Parts.cda[J]);
            };
            const double Forward=Resistance(2);
            const double Need=(Weight*Weight+Resistance(1)*Forward)/std::hypot(Weight,Forward);
            if(Need<Thrust)Lo=Trial;else Hi=Trial;
        }
        const double Speed=.5*(Lo+Hi);
        // The battery curve's knee stays fixed when adding payload. Actual
        // hover load instead follows the live mass and the motor bench point.
        const double RotorHover=std::sqrt(Weight/(4.*Parts.peak));
        const double Endurance=.8*Parts.battery*.06/(Parts.amps*RotorHover*RotorHover*RotorHover);
        auto Stat=[&](int32 I,const TCHAR* Name,const FString& Value){
            const float PX=X+(I%4)*Span/4,PY=595.f+(I/4)*76.f;
            Rect(PX,PY,Span*.25f-9,1,Line);
            Label(Name,PX,PY+18,Span*.25f-13,.98f,Dust);
            Label(Value,PX,PY+46,Span*.25f-13,1.4f,White);
        };
        Stat(0,TEXT("FLYING WEIGHT"),FString::Printf(TEXT("%.0f g"),F.mass*1000));
        Stat(1,TEXT("STATOR"),FString::Printf(TEXT("%.0f × %.1f mm"),Build.statorMM,Build.statorHeightMM));
        Stat(2,TEXT("PROPELLERS"),FString::Printf(TEXT("%.1f in"),Parts.prop));
        Stat(3,TEXT("BATTERY"),FString::Printf(TEXT("%.0fS  %.0f mAh"),Build.cells,Parts.battery));
        Stat(4,TEXT("THRUST / WEIGHT"),FString::Printf(TEXT("%.2f ×"),Thrust/Weight));
        Stat(5,TEXT("EST. TOP SPEED"),FString::Printf(TEXT("%.0f km/h"),Speed*3.6));
        Stat(6,TEXT("EST. HOVER"),FString::Printf(TEXT("%.1f min"),Endurance));
        Stat(7,TEXT("MOTOR SET"),Power);
        Label(TEXT("Still air at full power   /   Hover assumes 80% usable battery"),X,764,Span,1.05f,Dust);
    }else Label(TEXT("Drag to rotate     /     Scroll to zoom     /     Radio sticks rotate and zoom"),X,763,Span,1.12f,Paper);
    }
}else if(M.View==Pg::Levels||M.View==Pg::Pads){
    const bool Pads=M.View==Pg::Pads;
    const int32 Level=Pads?M.Target:SelectedId>=A::Site0&&SelectedId<A::Site0+3?SelectedId-A::Site0:M.Site;
    const int32 First=Pads?M.Sheet*5:0;
    const int32 End=Pads?FMath::Min(First+5,RLD::Count(Level)):3;
    int32 PadIndex=Level==M.Site?M.Pad:0;
    if(Pads)PadIndex=SelectedId>=A::Pad0&&SelectedId<A::Pad0+11?SelectedId-A::Pad0:FMath::Clamp(PadIndex,First,End-1);
    Image(Level,PadIndex,X,107,Span,431);
    Label(FString::Printf(TEXT("%s    /    %s"),RLD::Title(Level),RLD::PadName(Level,PadIndex)),X,572,Span,1.7f,White);
    for(int32 I=First;I<End;++I){
        const float DX=Span/(End-First),PX=X+(I-First)*DX;
        Image(Pads?Level:I,Pads?I:0,PX,616,DX-8,91);
        const bool Hot=Hit((Pads?A::Pad0:A::Site0)+I,PX,616,DX-8,136);
        Rect(PX,707,DX-8,3,Hot?Accent:Line);
        Label(Pads?RLD::PadName(Level,I):RLD::Title(I),PX,733,DX-10,1.11f,Hot?White:Dust);
    }
}else if(!Pause){
    Label(T.bOpen?TEXT("FLIGHT WORKSHOP"):Location,X,141,Span,1.53f,Paper);
    Rect(X,179,Span,1,Line);
    if(M.View==Pg::Radio||M.View==Pg::Calibrate){
        Label(S.Radio.Device==INDEX_NONE?FString(TEXT("Radio disconnected")):S.Radio.Label(),X,236,Span,2.14f,White);
        Label(S.Radio.ReportHz()>0?FString::Printf(TEXT("Radio   /   %.0f updates per second"),S.Radio.ReportHz()):FString(TEXT("Connect a USB joystick to read the update rate")),X,288,Span,1.22f,Dust);
        if(S.Radio.Stage>=0){
            Label(RedLineFPV::Prompts[FMath::Clamp(S.Radio.Stage,0,9)],X,383,Span,1.88f,White);
            Rect(X,429,Span,6,Line);Rect(X,429,Span*float(S.RadioSetup.progress),6,Orange);
            Label(S.Radio.Status,X,501,Span,1.22f,Paper);
            Label(S.RadioSetup.automatic?
                (S.Radio.Stage==9?TEXT("Hold the sticks centered and throttle low for 1.2 seconds."):TEXT("Hold each position steady for 0.8 seconds.")):
                (S.Radio.Stage==0?TEXT("Hands-free setup    /    Hold both sticks outward for 1.2 seconds, then center with throttle low."):
                    TEXT("Move only the indicated stick, then select Capture position.")),X,573,Span,1.23f,White);
        }else if(S.Radio.bReady){
            const auto Input=S.Radio.Read();
            const double Bars[]={Input.throttle,(1+Input.roll)*.5,(1+Input.pitch)*.5,(1+Input.yaw)*.5};
            const TCHAR* Labels[]={TEXT("Throttle"),TEXT("Roll"),TEXT("Pitch"),TEXT("Yaw")};
            for(int32 I=0;I<4;++I){
                const float Y=367.f+I*73.f;
                Label(Labels[I],X,Y,130,1.2f,White);
                Rect(X+146,Y-4,Span-173,8,Line);Rect(X+146,Y-4,float(Bars[I])*(Span-173),8,Orange);
            }
        }else if(S.Radio.Device==INDEX_NONE){
            Label(TEXT("Connect a radio"),X,388,Span,1.53f,White);
            Label(TEXT("Use a data cable and select USB Joystick on the transmitter."),X,438,Span,1.24f,Paper);
            Label(TEXT("Lower the throttle and center the other sticks."),X,482,Span,1.24f,Paper);
            Label(TEXT("A new controller opens calibration automatically."),X,526,Span,1.24f,Paper);
        }
    }else if(M.View==Pg::Controls){
        const TCHAR* Guides[][7]={
            {TEXT("Esc    Pause or go back      /      Enter    Fly or confirm"),TEXT("W / S    Throttle      /      A / D    Yaw"),TEXT("Arrows    Pitch and roll in flight"),TEXT("R    Restart      /      G    God mode      /      H    Display"),TEXT("B    Mark      /      F    Return      /      T    Rewind"),TEXT("V    Replay      /      Tab    Replay speed or next pad"),TEXT("F8    Start or save a local flight log")},
            {TEXT("F2    Tuning      /      F6    Classic profile"),TEXT("Q    Drone      /      K    Power      /      P    Rate profile"),TEXT("My quad     P / I    ±10 g      K / D    ±1 g"),TEXT("L    Quality      /      M    Blur      /      Y    Daylight"),TEXT("U    Volume      /      O    Battery sag      /      N    Level"),TEXT("F7    Controller      /      C    Calibrate      /      J    Input"),TEXT("A    Assist      /      X    Quit      /      Space    Resume")},
            {TEXT("Radio navigation"),TEXT("Lower the throttle and center both sticks."),TEXT("Hold full left yaw for a second to enable."),TEXT("Pitch moves focus. Roll adjusts the selection."),TEXT("Hold right yaw and center it to confirm."),TEXT("Hold left yaw to go back."),TEXT("Inspect    Right stick rotates. Gentle left yaw zooms.")}
        };
        for(int32 I=0;I<7;++I)Label(Guides[M.Sheet][I],X,228+I*65,Span,1.36f,I==0?White:Paper);
    }else if(M.View==Pg::Edit){
        if(M.Field==A::Rename)Label(T.Name+TEXT("_"),X,308,Span,2.66f,White);
        else{
            Label(M.Typed.IsEmpty()?Dig(M.Num):M.Typed,X,283,Span,3.72f,White);
            Label(TEXT("Drag the slider or type a number"),X,342,Span,1.18f,Dust);
            M.Track={0,X*U,(Y0+388)*U,Span*U,68*U};
            const float At=Span*(M.Num-M.Lower)/FMath::Max(1,M.Upper-M.Lower);
            Rect(X,419,Span,7,Line);Rect(X,419,At,7,Accent);Rect(X+At-6,403,12,39,White);
            Label(Dig(M.Lower),X,482,120,1.2f,Dust);Label(Dig(M.Upper),R-120,482,120,1.2f,Dust,true);
        }
    }else if(T.bOpen){
        const auto& Rate=D.rates[D.rate];
        Label(FTunePanel::Label(Rate.name),X,236,Span,2.2f,White);
        for(int32 I=0;I<5;++I)Rect(X,309+I*62,Span,1,Line);
        const FLinearColor Pens[]={Orange,Paper,FLinearColor(.35f,.60f,.94f)};
        double Peak=1.;
        auto Curve=[&](int32 AxisIndex,double V){return Rate.legacy?rl::stickRate(V,AxisIndex==2)/rl::DegreesToRadians:rl::tune::dps(Rate.rates,AxisIndex,V);};
        for(int32 J=0;J<3;++J)Peak=FMath::Max(Peak,Curve(J,1.));
        for(int32 J=2;J>=0;--J)for(int32 I=1;I<=120;++I)
            DrawLine((X+Span*(I-1)/120)*U,(Y0+557-248*Curve(J,(I-1)/120.)/Peak)*U,(X+Span*I/120)*U,(Y0+557-248*Curve(J,I/120.)/Peak)*U,Pens[J],2*U);
        const TCHAR* AxisLabel[]={TEXT("Roll"),TEXT("Pitch"),TEXT("Yaw")};
        for(int32 I=0;I<3;++I){
            const float PX=X+I*138.f;
            Rect(PX,597,14,5,Pens[I]);
            Label(FString::Printf(TEXT("%s %.0f"),AxisLabel[I],Curve(I,1.)),PX+23,600,109,1.21f,Pens[I]);
        }
        Label(TEXT("degrees per second"),X+421,600,Span-421,1.12f,Dust);
        Label(T.Info.IsEmpty()?Help:T.Info,X,662,Span,1.24f,Orange);
        if(C.myQuad)Label(TEXT("Applying this draft switches to the editable five-inch quad."),X,699,Span,1.09f,Dust);
    }else if(M.View==Pg::Exit){
        Label(TEXT("End this session?"),X,273,Span,2.35f,White);
        Label(TEXT("Quit to desktop closes the simulator. Cancel keeps your setup open."),X,339,Span,1.34f,Muted);
    }else{
        Image(M.Site,M.Pad,X,210,Span,376);
        Label(Help.IsEmpty()?Heading:Help,X,638,Span,1.42f,Paper);
    }
}
if(!Home&&!Pause&&M.View!=Pg::Inspect)Label(Location,L,706,431,1.12f,Paper);
if(Home)Label(S.Nav.active?TEXT("Radio navigation on"):TEXT("Esc   /   Exit"),L,764,294,1.15f,Dust);
else Label(M.NavProof?FString(TEXT("VIRTUAL RC")):MissingUSB?FString(TEXT("USB DISCONNECTED")):
    C.usb&&S.Radio.bReady?S.Radio.Label():FString(Mode),L,764,294,1.03f,MissingUSB?Orange:Dust);
Label(FString::Printf(TEXT("%.0f FPS"),1000.f/FMath::Max(1.f,S.FrameMs)),L+304,764,127,1.02f,Dust,true);
if(S.Nav.progress>0.)Rect(L,787,431*float(S.Nav.progress),5,Orange);
if(S.Until>FPlatformTime::Seconds()&&!M.ProofFile.Contains(TEXT("hangar"))){
    const float NoticeSpan=Home?Span-193.f:Span;
    Rect(X,701,NoticeSpan,80,Backdrop);Rect(X,701,5,80,Orange);
    Label(S.Notice,X+23,741,NoticeSpan-46,1.35f,White);
}
if(M.Proof&&M.MouseX>0&&!M.Perf){
    DrawLine(M.MouseX,M.MouseY,M.MouseX+9*U,M.MouseY+18*U,White,4*U);
    DrawLine(M.MouseX,M.MouseY,M.MouseX+15*U,M.MouseY+10*U,White,4*U);
}
