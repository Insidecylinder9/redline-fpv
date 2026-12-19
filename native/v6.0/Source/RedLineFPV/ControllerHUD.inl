// Controller configuration is modal. No underlying menu hit boxes are added.
if(S.bControllers && S.Radio.Stage<0)
{
    const float X=(W/U-742.f)*.5f,Y=(H/U-674.f)*.5f;
    Box(0,0,W/U,H/U,FLinearColor(.002f,.003f,.005f,.54f));
    Box(X,Y,742,674,Deep);Box(X,Y,742,4,Red);
    Fit(TEXT("SETTINGS     /     CONTROLLERS"),X+35,Y+47,476,1.53f,Paper);
    Fit(FString::Printf(TEXT("%d CONNECTED"),S.Radio.ControllerCount),X+518,Y+47,189,1.f,Orange,true);
    Box(X+35,Y+83,672,1,Rule);
    const bool Attached=S.Radio.Device!=INDEX_NONE;
    Fit(Attached?S.Radio.Label():FString(TEXT("No USB controller detected")),X+35,Y+117,346,1.27f,White);
    const double Hz=S.Radio.ReportHz();
    if(Hz>0.)Fit(FString::Printf(TEXT("Radio: %.0f updates per second"),Hz),X+386,Y+117,321,1.12f,Muted,true);
    Fit(!Attached?TEXT("Connect a data cable and choose USB Joystick on the transmitter."):
        !S.Radio.bReady?TEXT("Calibrate or confirm the suggested mapping to use this controller."):
        S.Radio.bPersistent?TEXT("The pilot profile is saved on this PC. Quick Fly recalls the last launch."):
        TEXT("No stable identity available. This mapping lasts for this connection."),
        X+35,Y+153,672,1.04f,Muted);
    auto Choice=[&](int32 RowID,FKey Key,const TCHAR* Hint,const FString& Caption){
        const float Top=Y+185+RowID*64;
        Button(Key,Hint,*Caption,X+35,Top,672,RowID==S.ControllerRow);
    };
    Choice(0,EKeys::Tab,TEXT("TAB"),TEXT("Select next connected controller"));
    Choice(1,EKeys::C,TEXT("C"),TEXT("Run calibration"));
    Choice(2,EKeys::B,TEXT("B"),S.Radio.ArmButton?
        FString::Printf(TEXT("Bind simulator arm    /    Button %d"),S.Radio.ArmButton):FString(TEXT("Bind simulator arm    /    Menu only")));
    Choice(3,EKeys::F9,TEXT("F9"),S.bConfirmForget?TEXT("Confirm forget    /    Clear this device's saved profile"):TEXT("Forget this controller"));
    Choice(4,EKeys::BackSpace,TEXT("ESC"),TEXT("Return to flight menu"));
    Fit(TEXT("To bind, hold one USB button and choose Bind. Release all buttons to clear."),X+35,Y+525,672,1.02f,Paper);
    Fit(TEXT("Only simulator launch is affected. The transmitter settings stay unchanged."),X+35,Y+556,672,1.f,Muted);
    Box(X+35,Y+585,672,1,Rule);
    Fit(S.Until>FPlatformTime::Seconds()?S.Notice:FString(TEXT("Pitch to browse, yaw right to choose   /   Arrows and Enter")),
        X+35,Y+625,672,1.11f,Orange);
    return;
}
