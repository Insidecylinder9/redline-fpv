case Pg::Options:{
    auto PickRow=[&](int32 I,const FString& Name,const TCHAR* Caption,int32 Current){
        Button(A::Option0+I,Name,Caption,I==Current);
    };
    switch(M.Option){
    case A::Source:Heading=TEXT("Input device");
        PickRow(0,TEXT("Keyboard"),TEXT("Fly without a radio"),int32(C.usb));
        PickRow(1,TEXT("USB radio"),S.Radio.bReady?TEXT("Use your calibrated transmitter"):TEXT("Connect and calibrate a controller"),int32(C.usb));break;
    case A::Quality:Heading=TEXT("Graphics quality");
        PickRow(0,TEXT("Low latency"),TEXT("Prioritize fast response"),RedLineFPV::Detail);
        PickRow(1,TEXT("Balanced"),TEXT("Balance detail and response"),RedLineFPV::Detail);
        PickRow(2,TEXT("Cinematic"),TEXT("Highest detail and native resolution"),RedLineFPV::Detail);break;
    case A::Day:Heading=TEXT("Daylight");
        PickRow(0,TEXT("Original"),TEXT("Use the level's original lighting"),S.Light.Look);
        PickRow(1,TEXT("Midday"),TEXT("Bright light and shorter shadows"),S.Light.Look);
        PickRow(2,TEXT("Late sun"),TEXT("Low sun and longer shadows"),S.Light.Look);break;
    case A::Blur:Heading=TEXT("Motion blur");
        PickRow(0,TEXT("Off"),TEXT("Keep fast movement sharp"),S.Blur);
        PickRow(1,TEXT("Light"),TEXT("Subtle blur through turns"),S.Blur);
        PickRow(2,TEXT("Film"),TEXT("Stronger motion streaks"),S.Blur);break;
    case A::Volume:Heading=TEXT("Motor volume");
        PickRow(0,TEXT("Muted"),TEXT("No motor sound"),S.Volume);
        PickRow(1,TEXT("Quiet"),TEXT("Low motor sound"),S.Volume);
        PickRow(2,TEXT("Normal"),TEXT("Default motor sound"),S.Volume);
        PickRow(3,TEXT("Loud"),TEXT("Full motor sound"),S.Volume);break;
    case A::Field0:Heading=T.Page==0?TEXT("Rate profile"):TEXT("Feel profile");
        for(int32 I=0;I<3;++I)PickRow(I,FTunePanel::Label(T.Page==0?D.rates[I].name:D.feels[I].name),
            TEXT("Select this slot in the draft"),T.Page==0?D.rate:D.feel);break;
    case A::Field0+1:{
        Heading=TEXT("Rate curve");
        const int32 Chosen=D.rates[D.rate].legacy?-1:int32(D.rates[D.rate].rates.kind);
        PickRow(0,TEXT("Actual"),TEXT("Center sensitivity and maximum rate"),Chosen);
        PickRow(1,TEXT("Betaflight"),TEXT("RC rate, super rate and expo"),Chosen);
        PickRow(2,TEXT("Quick"),TEXT("RC rate and maximum speed"),Chosen);break;}
    case A::Field0+2:Heading=TEXT("Rotation axis");
        PickRow(0,TEXT("Roll"),TEXT("Bank left and right"),T.Axis);
        PickRow(1,TEXT("Pitch"),TEXT("Tip forward and back"),T.Axis);
        PickRow(2,TEXT("Yaw"),TEXT("Turn left and right"),T.Axis);break;
    case A::Field0+6:Heading=TEXT("Power preset");
        PickRow(0,TEXT("Freestyle"),TEXT("Progressive power for tight lines"),D.power);
        PickRow(1,TEXT("Race"),TEXT("More pull at full throttle"),D.power);break;
    default:break;
    }
    break;}
case Pg::Tune:Heading=TEXT("Tuning draft");
    Button(A::Rates,TEXT("Rates"),TEXT("Angular speed and stick curves"));
    Button(A::Feel,TEXT("Stick feel"),TEXT("Response and smoothing"));
    Button(A::Throttle,TEXT("Throttle & motors"),TEXT("Curve, limiter, idle and power"));
    Button(A::More,TEXT("Profile tools"),TEXT("Rename, copy and exchange rates"));
    Button(A::Classic,TEXT("V5.1 Classic"),TEXT("Load the original response into the draft"));
    Button(A::Apply,TEXT("Apply tuning"),C.myQuad?TEXT("Switch to the separate five-inch profile"):TEXT("Save and restart on the selected pad"));break;
case Pg::Rates:{
    Heading=TEXT("Rates");
    const auto& RateDraft=D.rates[D.rate];const auto& V=RateDraft.rates.axis[T.Axis];
    const bool Actual=RateDraft.rates.kind==FTunePanel::FKind::Actual;
    const bool BF=RateDraft.rates.kind==FTunePanel::FKind::Betaflight;
    Field(0,TEXT("Profile"),FTunePanel::Label(RateDraft.name),TEXT("Choose a saved rate slot"));
    if(!M.Advanced)Field(1,TEXT("Curve"),RateDraft.legacy?TEXT("Classic"):Actual?TEXT("Actual"):BF?TEXT("Betaflight"):TEXT("Quick"),TEXT("Choose how stick travel becomes a turn rate"));
    if(!RateDraft.legacy){
        Field(2,TEXT("Axis"),T.Axis==0?TEXT("Roll"):T.Axis==1?TEXT("Pitch"):TEXT("Yaw"),TEXT("Select which rotation to edit"));
        if(!M.Advanced){
            Field(3,Actual?TEXT("Center"):TEXT("RC rate"),Dig(V.rc),Actual?TEXT("Center speed in tens of degrees per second"):TEXT("Base sensitivity in hundredths"));
            Field(4,BF?TEXT("Super rate"):TEXT("Max rate"),Dig(V.max),BF?TEXT("End-stick response in hundredths"):TEXT("Peak speed in tens of degrees per second"));
            Field(5,TEXT("Expo"),Dig(V.expo)+TEXT("%"),TEXT("Soften movements near the center"));
        }else{
            Field(6,TEXT("Limit"),Dig(V.limit),TEXT("Maximum degrees per second"));
            if(!Actual&&!BF)Field(7,TEXT("Quick expo"),Say(RateDraft.rates.quickExpo),TEXT("Apply expo to the RC input instead"));
        }
        Button(A::ShowAll,M.Advanced?TEXT("Basic settings"):TEXT("Advanced settings"),TEXT("Switch between response and limits"));
    }
    break;}
case Pg::Feel:case Pg::Throttle:{
    const auto& V=D.feels[D.feel].feel;
    Heading=T.Page==1?TEXT("Stick feel"):TEXT("Throttle & motors");
    Field(0,TEXT("Profile"),FTunePanel::Label(D.feels[D.feel].name),TEXT("Choose a saved feel and throttle slot"));
    if(T.Page==1){
        Field(1,TEXT("Feedforward"),Dig(V.ff),TEXT("Anticipate quick stick movements"));
        Field(2,TEXT("RC smoothing"),V.hz?Dig(V.hz):FString(TEXT("Auto")),TEXT("Filter frequency in Hz. Zero tracks the radio."));
        if(M.Advanced){
            Field(3,TEXT("Throttle boost"),Dig(V.boost),TEXT("Extra response to a sharp throttle increase"));
            Field(4,TEXT("Boost cutoff"),Dig(V.boostHz),TEXT("Filter frequency for throttle changes"));
        }
    }else if(!M.Advanced){
        Field(1,TEXT("Midpoint"),Dig(V.mid),TEXT("Center of the throttle curve in percent"));
        Field(2,TEXT("Expo"),Dig(V.expo),TEXT("Soften throttle response near the midpoint"));
        Field(3,TEXT("Limit"),Dig(V.limit),TEXT("Maximum throttle in percent"));
        Field(6,TEXT("Motors"),FTunePanel::PowerLabel(D.power),TEXT("Choose Freestyle or Race"));
    }else{
        Field(4,TEXT("Limiter"),V.clip?TEXT("Clip"):TEXT("Scale"),TEXT("Clip at the limit or scale the whole throw"));
        Field(5,TEXT("Motor idle"),Dig(V.idle),TEXT("Minimum speed in hundredths of a percent"));
    }
    Button(A::ShowAll,M.Advanced?TEXT("Basic settings"):TEXT("Advanced settings"),TEXT("Show or hide extra settings"));break;}
case Pg::More:Heading=TEXT("Profile tools");
    Button(A::Rename,TEXT("Rename"),TEXT("Change this draft slot’s name"));
    Button(A::Copy,TEXT("Duplicate"),TEXT("Copy the current profile to the next slot"));
    Button(A::Paste,TEXT("Paste rates"),TEXT("Import Betaflight rates from the clipboard"));
    Button(A::Export,TEXT("Copy rates"),TEXT("Copy compatible rate commands"));
    Button(A::Factory,TEXT("Restore slot"),TEXT("Restore this slot’s factory settings"));break;
case Pg::Edit:
    if(M.Field==A::Rename){
        Heading=TEXT("Profile name");
        Button(A::Previous,TEXT("Previous character"),TEXT("Move through letters and numbers"));
        Button(A::Next,TEXT("Next character"),TEXT("Move through letters and numbers"));
        Button(A::Add,TEXT("Add character"),FTunePanel::KeyText(M.Letter));
        Button(A::Delete,TEXT("Remove character"),TEXT("Delete the last character"));
    }else{
        Heading=M.Field==A::Mass?TEXT("Added grams"):M.Field==A::Tilt?TEXT("Camera tilt"):M.Field==A::Fov?TEXT("Field of view"):TEXT("Edit value");
        Button(A::Delete,TEXT("Decrease"),TEXT("One step down"));
        Button(A::Add,TEXT("Increase"),TEXT("One step up"));
    }
    Button(A::Accept,TEXT("Done"),TEXT("Keep this value"));break;
