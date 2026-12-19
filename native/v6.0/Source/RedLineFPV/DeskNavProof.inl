// Calibrated, in-memory AETR on a 60 Hz virtual clock. No Poll(), Select(),
// WinMM slot, hardware identity, profile, clipboard or receiver log is used.
// The driver specifies only raw axes and checks the actual menu after each gesture.
if(M.Tick==1){
    if(!S.bProof||!M.Proof||S.Radio.Device!=INDEX_NONE||M.Beauty||M.Perf||S.bProofMenu)
        UE_LOG(LogTemp,Fatal,TEXT("Run radio menu proof in isolation"));
    S.Nav.clear();
    S.Radio.Axis[0]={2,-1.,1.,-1.};S.Radio.Axis[1]={0,0.,1.,-1.};
    S.Radio.Axis[2]={1,0.,1.,-1.};S.Radio.Axis[3]={3,0.,1.,-1.};
    S.Radio.Raw={};S.Radio.Raw[2]=-1.;
    S.Radio.bReady=true;Config.usb=true;S.bNeedsIdle=true;
    M.Timing=TEXT("step,gesture,view_before,focus_before,event_tick,events,virtual_hz\n");
}
struct FGesture {NavEvent Event;Pg Screen;int32 Focus;const TCHAR* Name=nullptr;};
// Noop is a deliberate right-yaw attempt at half throttle. It must not launch.
static const FGesture Gestures[]={
    {NavEvent::Enable,Pg::Home,A::Launch},
    {NavEvent::Noop,Pg::Home,A::Launch,TEXT("nav-enabled")},
    {NavEvent::Down,Pg::Home,A::Launch},
    {NavEvent::Down,Pg::Home,A::Levels},
    {NavEvent::Select,Pg::Home,A::Drone,TEXT("nav-home")},
    {NavEvent::Down,Pg::Drone,A::Quad0},
    {NavEvent::Down,Pg::Drone,A::Quad0+1},
    {NavEvent::Down,Pg::Drone,A::Quad0+2},
    {NavEvent::Down,Pg::Drone,A::Quad0+3},
    {NavEvent::Select,Pg::Drone,A::Payload,TEXT("nav-drone")},
    {NavEvent::Select,Pg::Payload,A::Mass,TEXT("nav-payload")},
    {NavEvent::Right,Pg::Edit,A::Delete},
    {NavEvent::Down,Pg::Edit,A::Delete},
    {NavEvent::Down,Pg::Edit,A::Add},
    {NavEvent::Select,Pg::Edit,A::Accept,TEXT("nav-grams")},
    {NavEvent::Back,Pg::Payload,A::Mass,TEXT("nav-changed")},
    {NavEvent::Down,Pg::Drone,A::Quad0},
    {NavEvent::Down,Pg::Drone,A::Quad0+1},
    {NavEvent::Select,Pg::Drone,A::Quad0+2},
    {NavEvent::Down,Pg::Drone,A::Quad0+2},
    {NavEvent::Down,Pg::Drone,A::Quad0+3},
    {NavEvent::Select,Pg::Drone,A::Power},
    {NavEvent::Select,Pg::Power,A::Power0,TEXT("nav-power")},
    {NavEvent::Back,Pg::Power,A::Power0,TEXT("nav-freestyle")},
    {NavEvent::Back,Pg::Drone,A::Quad0},
    {NavEvent::Select,Pg::Home,A::Launch,TEXT("nav-ready")}
};
if(M.SpinAt<0){
    if(M.Stage>=int32(UE_ARRAY_COUNT(Gestures))){
        if(!S.bPlaying||S.bPaused||!Config.usb||Config.myQuad||Config.frame!=1||S.Payload!=36||
            S.Sim.activePower()!=0||S.Radio.Device!=INDEX_NONE||M.MouseX>=0)
            UE_LOG(LogTemp,Fatal,TEXT("Radio-only launch failed"));
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("MenuV2");
        IFileManager::Get().MakeDirectory(*Folder,true);
        if(!FFileHelper::SaveStringToFile(M.Timing,*(Folder/TEXT("nav.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            UE_LOG(LogTemp,Fatal,TEXT("Radio-only proof record failed"));
        M.Capture(TEXT("nav-flight"));M.NavProof=false;
        // Delay exit until the screenshot callback has returned.
        M.Stage=1000;M.Tick=140;
        return;
    }
    const auto& Cue=Gestures[M.Stage];
    const auto Gesture=Cue.Event;
    const int32 Duration=Gesture==NavEvent::Enable?69:Gesture==NavEvent::Back?26:
        Gesture==NavEvent::Select||Gesture==NavEvent::Noop?46:12;
    S.Radio.Raw={};S.Radio.Raw[2]=-1.;
    if(M.Tick>=90){
        if(M.NavFrame==0){
            if(!S.bPaused||M.View!=Cue.Screen||M.Focus()!=Cue.Focus||(M.Stage>0&&!S.Nav.active))
                UE_LOG(LogTemp,Fatal,TEXT("Radio menu diverged at gesture %d, page %d, control %d"),M.Stage,int32(M.View),M.Focus());
            if(Cue.Name)M.Capture(Cue.Name);
        }
        if(M.NavFrame<Duration){
            if(Gesture==NavEvent::Noop)S.Radio.Raw[2]=0.;
            if(Gesture==NavEvent::Noop||Gesture==NavEvent::Select)S.Radio.Raw[3]=1.;
            if(Gesture==NavEvent::Back||Gesture==NavEvent::Enable)S.Radio.Raw[3]=-1.;
            if(Gesture==NavEvent::Down)S.Radio.Raw[1]=-1.;
            if(Gesture==NavEvent::Right)S.Radio.Raw[0]=1.;
        }
    }
    const auto NavScreen=S.bPaused?NavPage::Menu:NavPage::Flight;
    RC=S.Nav.poll(NavScreen,S.Radio.Read(),M.Tick/60.);
    if(M.Tick>=90){
        if(RC!=NavEvent::Noop){
            ++M.NavFires;
            if(RC!=Gesture||M.NavFires!=1)
                UE_LOG(LogTemp,Fatal,TEXT("Radio gesture %d emitted %d"),M.Stage,int32(RC));
        }
        if(++M.NavFrame==Duration+20){
            if(M.NavFires!=int32(Gesture!=NavEvent::Noop))
                UE_LOG(LogTemp,Fatal,TEXT("Radio gesture %d did not complete"),M.Stage);
            M.Timing+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,60\n"),M.Stage,int32(Gesture),int32(Cue.Screen),Cue.Focus,M.Tick,M.NavFires);
            ++M.Stage;M.NavFrame=0;M.NavFires=0;
        }
    }
}
