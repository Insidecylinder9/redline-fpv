// Presented-frame A/B at 1080p. Hide only backdrop actors in B.
// Camera loops are identical in both groups. Discard transitions entirely.
static bool bStartedCost=false,bFinalCost=false;
static TArray<AActor*> Backdrops;
static int32 IndexCost=-240;
if(bFinalCost)return;
if(!bStartedCost){
    auto* MetricViewport=GetWorld()->GetGameViewport();
    const FIntPoint MetricSize=MetricViewport->Viewport->GetSizeXY();
    const bool InWindow=MetricViewport->GetWindow().IsValid() && MetricViewport->GetWindow()->GetWindowMode()==EWindowMode::Windowed;
    const auto* Pct=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("width=%d height=%d windowed=%d screen_pct=%.1f\n"),MetricSize.X,MetricSize.Y,int(InWindow),Pct?Pct->GetFloat():0.f),*(FPaths::ProjectSavedDir()/TEXT("scenery-view.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    if(!S.Route.Display.Start())UE_LOG(LogTemp,Fatal,TEXT("No native display for backdrop measurement"));
    TArray<AActor*> Pool;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(),TEXT("RailVerge"),Pool);
    FString AssetList;
    for(auto* Actor:Pool){
        Backdrops.Add(Actor);
        AssetList+=FString(TEXT("verge,meadow\n"));
    }
    if(Backdrops.Num()!=7)UE_LOG(LogTemp,Fatal,TEXT("Wrong meadow count"));
    FFileHelper::SaveStringToFile(AssetList,*(FPaths::ProjectSavedDir()/TEXT("backdrop.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    bStartedCost=true;
}
const int32 Loop=520,PassCost=IndexCost<0?-1:IndexCost/Loop;
const int32 K=IndexCost<0?0:IndexCost%Loop;
if(PassCost>=4){
    bFinalCost=true;
    const bool GoodCost=S.Route.Display.Save();
    if(!GoodCost)UE_LOG(LogTemp,Warning,TEXT("Present pairing failed"));
    FPlatformMisc::RequestExit(false);
    return;
}
if(!FParse::Param(FCommandLine::Get(),TEXT("RedLineGrassContinuous"))&&PassCost>=0&&K==0)for(auto* A:Backdrops)A->SetActorHiddenInGame(PassCost==1||PassCost==2);
const double Angle=360.*FMath::Max(0,K-139)/380.;
const FVector ViewOrigin=S.bCorvid?FVector(-16300.,14000.,300.):S.bGarage?FVector(-12400.,3700.,296.):FVector(-13600.,-5100.,296.);
SetActorLocationAndRotation(ViewOrigin,FRotator(-14.,Angle,0.));
S.Route.Display.Record(K>=140?PassCost:-1,K,0,0.,0.,0.);
++IndexCost;
