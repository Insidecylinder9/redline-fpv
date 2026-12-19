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
    UGameplayStatics::GetAllActorsOfClass(GetWorld(),AStaticMeshActor::StaticClass(),Pool);
    FString AssetList;
    for(auto* Actor:Pool){
        const auto* C=CastChecked<AStaticMeshActor>(Actor)->GetStaticMeshComponent();
        const UStaticMesh* Mesh=C->GetStaticMesh();
        if(!Mesh||!C->GetMaterial(0)||Actor->IsHidden()||!C->IsVisible())continue;
        const FString Name=Mesh->GetName(),Mat=C->GetMaterial(0)->GetName();
        const bool Scenic=Mat.Contains(TEXT("M_Corvid_Bank"))||Mat.Contains(TEXT("M_Corvid_Canopy"))||
            Mat.Contains(TEXT("M_Corvid_Town"))||Mat.Contains(TEXT("M_Corvid_Saltmarsh"))||
            Name.StartsWith(TEXT("grignyhill"))||
            Name.Equals(TEXT("meridianmesh212"))||Name.Equals(TEXT("grignyGeo558"))||
            Name.Contains(TEXT("Outer"))||Mat.Contains(TEXT("Outer"))||Mat.Contains(TEXT("Horizon"))||
            Mat.Contains(TEXT("Distant"))||Mat.Contains(TEXT("Backdrop"))||Mat.Contains(TEXT("Ridge"))||
            Mat.Contains(TEXT("Photo"))||Actor->ActorHasTag(TEXT("PhotoBackground"));
        if(Scenic){
            Backdrops.Add(Actor);
            AssetList+=Name+TEXT(",")+Mat+TEXT("\n");
        }
    }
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
if(PassCost>=0&&K==0)for(auto* A:Backdrops)A->SetActorHiddenInGame(PassCost==1||PassCost==2);
const double Angle=360.*FMath::Max(0,K-139)/380.;
const FVector ViewOrigin=S.bCorvid?FVector(11500.,7500.,11000.):FVector(0.,0.,11000.);
SetActorLocationAndRotation(ViewOrigin,FRotator(-7.,Angle,0.));
S.Route.Display.Record(K>=140?PassCost:-1,K,0,0.,0.,0.);
++IndexCost;
