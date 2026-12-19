// Explicit timing run only. The normal Advance path consumes actual engine DeltaSeconds.
// Skip radio polling and all pilot writes. Keep fractional step debt between resets.
static double Start=-1.,LastTime=0.;
static int32 Warmup=240,DropCount=0,DoneCount=0;
static uint64 Total=0;
static FString Timing;
const auto Size=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
if(Warmup-->0)return;
if(Start<0.){
    Timing=TEXT("wall_s,frame_s,engine_s,sim_s,drop,complete,y,width,height,fixed,dilation,rate,tilt,detail,blur,angle\n");
    Timing.Reserve(2300000);
    Start=LastTime=Now;
    return;
}
const double Elapsed=Now-Start;
if(Elapsed>=DropCount*20. && DropCount<3){
    const double Carry=S.TimeDebt;
    if(FParse::Param(FCommandLine::Get(),TEXT("RedLineLoadedClock")))rl::useMyQuad(Config,35);
    Config.usb=true;Config.god=true;Config.assist=false;
    S.Pad=0;S.Reset();S.TimeDebt=Carry;
    S.Sim.pos[1]=31.5;
    S.bPaused=false;S.bPlaying=true;
    ++DropCount;
}
const auto PrevSteps=S.Sim.steps;
S.Advance(DeltaSeconds,{});
Total+=S.Sim.steps-PrevSteps;
if(S.Sim.pos[1]<=1.5)DoneCount=DropCount;
Timing+=FString::Printf(TEXT("%.7f,%.7f,%.7f,%.7f,%d,%d,%.5f,%d,%d,%d,%.7f,%d,%.2f,%d,%d,%.2f\n"),
  Elapsed,Now-LastTime,double(DeltaSeconds),Total*rl::Tick,DropCount,DoneCount,S.Sim.pos[1],Size.X,Size.Y,
  int32(FApp::UseFixedTimeStep()),double(UGameplayStatics::GetGlobalTimeDilation(this)),S.Sim.activePower(),S.Sim.tilt(),RedLineFPV::Detail,S.Blur,S.ViewAngle);
LastTime=Now;
SetActorLocationAndRotation(RedLineFPV::Position(S.Sim.pos),RedLineFPV::Attitude(S.Sim));
if(Elapsed>=60.){
    if(!FFileHelper::SaveStringToFile(Timing,*(FPaths::ProjectSavedDir()/TEXT("clock.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Fatal,TEXT("Fall clock write failed"));
    FPlatformMisc::RequestExit(false);
}
