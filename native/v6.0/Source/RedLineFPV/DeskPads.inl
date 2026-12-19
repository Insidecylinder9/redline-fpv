inline int32 Count(int32 Site){return Site==1?11:8;}
inline const TCHAR* PadName(int32 Site,int32 Id){
    static const TCHAR* Names[3][11]={
        {TEXT("Traverse"), TEXT("West bay"), TEXT("Apron"), TEXT("Cab side"), TEXT("East bridge"), TEXT("North shaft"), TEXT("West gantry"), TEXT("Boiler house")},
        {TEXT("Pad C"), TEXT("Pad A"), TEXT("Approach"), TEXT("Bypass"), TEXT("Pad D"), TEXT("Pad E"), TEXT("Pad B"), TEXT("Rail door"), TEXT("Trestles"), TEXT("Gable"), TEXT("Boiler yard")},
        {TEXT("East apron"), TEXT("Stack base"), TEXT("Roof run"), TEXT("Transfer"), TEXT("West drop"), TEXT("Ramp line"), TEXT("Level four"), TEXT("Crane lot")}};
    return Names[FMath::Clamp(Site,0,2)][FMath::Clamp(Id,0,Count(Site)-1)];
}
