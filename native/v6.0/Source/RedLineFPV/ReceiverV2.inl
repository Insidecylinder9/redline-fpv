// Per-map initialization is not an unplug/replug. All maps share the process clock.
    bool bPilotRadioProbe=false,bBackdropTiming=false,bFirstMeter=true,bInputTest=false;
    FString MeterMap;
    bool CheckReceiver(double Time)
    {
        struct FSession {
            FString Name=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            double Origin=0.,LastMeter=0.;
            bool bConnected=false,bReady=false,bStarted=false;
            int32 Seq=0;
        };
        static FSession Clock;
        const bool Linked=Radio.Device!=INDEX_NONE;
        const bool Ready=Linked && Radio.bReady;
        const bool Entry=bFirstMeter;
        const bool Lost=!Entry && Clock.bConnected && !Linked;
        const bool Found=!Entry && !Clock.bConnected && Linked;
        const bool Acquired=Ready&&!Clock.bReady;
        const bool Drop=Lost&&(Sim.cfg.usb||Radio.Stage>=0);
        if(Drop){
            bNeedsIdle=true;bPaused=true;bReplay=false;TimeDebt=0;Sim.cfg.rcSampleHz=120;
            Tell(TEXT("Radio disconnected"));
        }
        if(Found&&Ready){
            bNeedsIdle=true;
            Tell(Radio.Label()+TEXT(" · profile loaded"));
        }
        if(!Clock.bStarted)Clock.Origin=Time;
        auto Row=[&](const TCHAR* Kind){
            if(!bPilotRadioProbe||GIsEditor||(bProof&&!bInputTest))return;
            const FString Line=FString::Printf(TEXT("%s,%d,%.4f,%s,%s,%d,%d,%d,%d,%.2f,%d,%d,%d,%d,%d,%d\n"),
                 *Clock.Name,++Clock.Seq,Time-Clock.Origin,*MeterMap,Kind,int(Linked),int(Ready),int(Radio.bLoaded),int(bPaused),
                 Linked?Radio.ReportHz():0.,Sim.cfg.frame,int(Sim.cfg.myQuad),Pad,Tuning.Book.frames[Sim.cfg.frame].rate,Sim.activePower(),int(bPlaying));
            if(!FFileHelper::SaveStringToFile(Line,*(FPaths::ProjectSavedDir()/TEXT("RadioCheckV2.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){
                bPilotRadioProbe=false;
                Tell(TEXT("Radio check unavailable · local log could not be written"));
            }
        };
        if(!Clock.bStarted){Row(TEXT("session")); Clock.bStarted=true;}
        if(Entry)Row(TEXT("map_entry"));
        if(Found)Row(TEXT("link_up"));
        if(Lost)Row(TEXT("link_down"));
        if(Ready && (Entry||Acquired))Row(TEXT("profile_ready"));
        if(!Ready&&Linked&&Clock.bReady&&!Entry)Row(TEXT("profile_waiting"));
        if(Linked && !Entry && !Found && Time-Clock.LastMeter>=5.)Row(TEXT("rate"));
        if(Entry||Found||Lost||Time-Clock.LastMeter>=5.)Clock.LastMeter=Time;
        Clock.bConnected=Linked;Clock.bReady=Ready;bFirstMeter=false;
        return Drop;
    }
    void SimulatedReceiverTest()
    {
        static int32 Step=0;
        if(FScreenshotRequest::IsScreenshotRequested())return;
        const int32 Frame=Step++;
        auto HardwareEvent=[&](bool Arrived){
            Radio.TestLink(Arrived);
            CheckReceiver(FPlatformTime::Seconds());
        };
        if(Frame==0){
            bInputTest=true;bPilotRadioProbe=true;
            CheckReceiver(FPlatformTime::Seconds());
            HardwareEvent(true);
            Sim.cfg.usb=true;bPlaying=false;bPaused=true;bNeedsIdle=false;
        }
        if(Frame==1||Frame==100||Frame==180){
            if(Frame!=1){bPlaying=true;bPaused=false;bNeedsIdle=false;}
            HardwareEvent(false);
            if(!bPaused || !bNeedsIdle || Radio.bReady || !Notice.Contains(TEXT("disconnected")))UE_LOG(LogTemp,Fatal,TEXT("Link removal failed to pause"));
            Menu.Go(bPlaying?RLD::Page::Pause:RLD::Page::Home);
        }
        if(Frame==26)Menu.Capture(TEXT("menu-down"));
        if(Frame==120)Menu.Capture(TEXT("radio-down"));
        if(Frame==44||Frame==134||Frame==211){
            HardwareEvent(true);
            if(!Radio.bReady||!Radio.Valid()||!bPaused||!bNeedsIdle||!Notice.Contains(TEXT("profile loaded")))UE_LOG(LogTemp,Fatal,TEXT("Radio recovery failed"));
            Radio.bLoaded=false;
        }
        if(Frame==68)Menu.Capture(TEXT("menu-up"));
        if(Frame==154)Menu.Capture(TEXT("radio-up"));
        if(Frame==245){
            bFirstMeter=true;MeterMap=TEXT("simulated_map_entry");CheckReceiver(FPlatformTime::Seconds());
            FPlatformMisc::RequestExit(false);
        }
    }
