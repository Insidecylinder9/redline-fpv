#include "RotorRadio.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/SecureHash.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <mmsystem.h>
#include <hidsdi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
constexpr auto RadioSection=TEXT("RedLineFPV.Radio.V22");
bool SampleJoystick(int32 Id, FRotorRadio::FPositions& Positions)
{
#if PLATFORM_WINDOWS
    JOYINFOEX Axes{};
    Axes.dwSize = sizeof(Axes);
    Axes.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(Id, &Axes) != JOYERR_NOERROR) return false;
    const unsigned long Values[6] = {Axes.dwXpos, Axes.dwYpos, Axes.dwZpos, Axes.dwRpos, Axes.dwUpos, Axes.dwVpos};
    for (int32 I=0; I<6; ++I) Positions[I] = Values[I]/32767.5 - 1.0;
    return true;
#else
    return false;
#endif
}

#if PLATFORM_WINDOWS
// WinMM slot IDs and even VID/PID pairs can be shared across radios.
// Only join a slot with a HID identity if the match is unambiguous.
struct FJoystickHid { HANDLE Handle; WORD Vendor,Product; };
std::vector<FJoystickHid> JoystickHids()
{
    std::vector<FJoystickHid> Matches;
    unsigned int Count=0;
    if (GetRawInputDeviceList(nullptr,&Count,sizeof(RAWINPUTDEVICELIST))!=0 || !Count) return {};
    std::vector<RAWINPUTDEVICELIST> Devices(Count);
    const auto N=GetRawInputDeviceList(Devices.data(),&Count,sizeof(RAWINPUTDEVICELIST));
    if(N>Devices.size()) return {};
    for(unsigned int I=0;I<N;++I)
    {
        if(Devices[I].dwType!=RIM_TYPEHID) continue;
        RID_DEVICE_INFO Info{};
        unsigned int Size=sizeof(Info);
        Info.cbSize=Size;
        if(GetRawInputDeviceInfoW(Devices[I].hDevice,RIDI_DEVICEINFO,&Info,&Size)!=sizeof(Info)) continue;
        const auto& H=Info.hid;
        if(H.usUsagePage!=1 || !(H.usUsage==4||H.usUsage==5||H.usUsage==8)) continue;
        Matches.push_back({Devices[I].hDevice,static_cast<WORD>(H.dwVendorId),static_cast<WORD>(H.dwProductId)});
    }
    return Matches;
}

FString SerialKey(HANDLE RawDevice)
{
    unsigned int N=0;
    if(GetRawInputDeviceInfoW(RawDevice,RIDI_DEVICENAME,nullptr,&N)!=0 || !N || N>4096) return {};
    std::vector<WCHAR> Path(N+1,0);
    if(GetRawInputDeviceInfoW(RawDevice,RIDI_DEVICENAME,Path.data(),&N)==static_cast<unsigned int>(-1)) return {};
    // Zero access suffices for descriptor queries. Never read or write HID reports here.
    HANDLE File=CreateFileW(Path.data(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
    if(File==INVALID_HANDLE_VALUE) return {};
    WCHAR Serial[256]{},Product[256]{};
    const bool bRead=HidD_GetSerialNumberString(File,Serial,sizeof(Serial))!=0;
    HidD_GetProductString(File,Product,sizeof(Product));
    CloseHandle(File);
    Serial[255]=0;Product[255]=0;
    if(!bRead) return {};
    const FString Id=FString(Serial).TrimStartAndEnd().ToUpper();
    if(Id.Len()<6 || Id==TEXT("123456") || Id==TEXT("12345678") || Id==TEXT("123456789") ||
       Id==TEXT("0123456789") || Id==TEXT("000000000001") || Id==TEXT("00000000001A") ||
       Id==TEXT("DEFAULT") || Id==TEXT("UNKNOWN") || Id==TEXT("SERIALNUMBER") ||
       Id==FString::ChrN(Id.Len(),Id[0])) return {};
    const FString Key=Id+TEXT("|")+FString(Product);
    // The config needs a stable key, not a plain-text aircraft radio serial.
    return FMD5::HashBytes(reinterpret_cast<const uint8*>(*Key),Key.Len()*sizeof(TCHAR));
}

bool PocketLabel(const JOYCAPSW& Caps)
{
    if(Caps.wMid!=0x1209 || Caps.wPid!=0x4f54 || Caps.wNumAxes!=6) return false;
    WCHAR Product[256]={};
    DWORD Size=sizeof(Product);
    const auto Code=RegGetValueW(HKEY_CURRENT_USER,
        L"System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_1209&PID_4F54",
        L"OEMName",RRF_RT_REG_SZ,nullptr,Product,&Size);
    return Code==0 && FString(Product).Contains(TEXT("Radiomaster Pocket"),ESearchCase::IgnoreCase);
}
#endif

std::vector<FRotorRadio::FDevice> FindJoysticks(const FRotorRadio* Active=nullptr)
{
    std::vector<FRotorRadio::FDevice> Result;
#if PLATFORM_WINDOWS
    const int32 Count=FMath::Min(16,static_cast<int32>(joyGetNumDevs()));
    std::vector<JOYCAPSW> Slots;
    for (int32 Id=0; Id<Count; ++Id)
    {
        FRotorRadio::FDevice Candidate;
        if (!SampleJoystick(Id,Candidate.Positions)) continue;
        JOYCAPSW Caps{};
        if (joyGetDevCapsW(Id,&Caps,sizeof(Caps))!=JOYERR_NOERROR || Caps.wNumAxes<4) continue;
        Candidate.Id=Id;
        Candidate.bPocket=PocketLabel(Caps);
        Result.push_back(Candidate);
        Slots.push_back(Caps);
    }
    if(Result.empty())return Result;
    const auto Hids=JoystickHids();
    for (size_t I=0;I<Slots.size();++I)
    {
        auto& Item=Result[I];
        const auto& Caps=Slots[I];
        const FString Model=FString::Printf(TEXT("%u.%u.%u.%u"),static_cast<uint32>(Caps.wMid),
            static_cast<uint32>(Caps.wPid),static_cast<uint32>(Caps.wNumAxes),static_cast<uint32>(Caps.wCaps));
        const auto Same=[&](const JOYCAPSW& C){return C.wMid==Caps.wMid && C.wPid==Caps.wPid;};
        const auto Duplicates=std::count_if(Slots.begin(),Slots.end(),Same);
        Item.Connection=Model+FString::Printf(TEXT(".%d"),static_cast<int32>(Duplicates));
        HANDLE Match=nullptr;
        int Num=0;
        for (const auto& Hid:Hids)
        {
            if (Hid.Vendor!=Caps.wMid || Hid.Product!=Caps.wPid) continue;
            Match=Hid.Handle;
            Item.Connection+=FString::Printf(TEXT(".%p"),Match);
            ++Num;
        }
        // Avoid synchronous serial queries while flying. A matching RawInput
        // handle is valid only during this uninterrupted connection.
        if(Active && Active->Device==Item.Id && Active->Connection==Item.Connection)
        {
            Item.Profile=Active->Hardware; Item.bPersistent=Active->bPersistent;
        }
        else if(Num==1 && Duplicates==1)
        {
            const FString Key=SerialKey(Match);
            if(!Key.IsEmpty())
            {
                Item.Profile=FString(RadioSection)+TEXT(".")+Model+TEXT(".")+Key;
                Item.bPersistent=true;
            }
        }
    }
#endif
    return Result;
}

FString RecordForAxis(const FRotorRadio::FAxis& A)
{
    return FString::Printf(TEXT("%d,%.7f,%.7f,%.7f"),A.Index,A.Center,A.Positive,A.Negative);
}
}

FString FRotorRadio::Label() const
{
    if(Device==INDEX_NONE)return {};
    return bPocket ? FString(TEXT("RadioMaster Pocket")) : FString::Printf(TEXT("USB joystick %d"),Device+1);
}

void FRotorRadio::Select(const FDevice& Candidate)
{
    Hardware=Candidate.Profile;
    Connection=Candidate.Connection;
    bPersistent=Candidate.bPersistent;
    bPocket=Candidate.bPocket;
    Device=Candidate.Id;
    Raw=Candidate.Positions;
}

void FRotorRadio::Disconnect()
{
    bReady=false; Device=INDEX_NONE; Stage=-1;
    Hardware.Reset(); Connection.Reset(); Candidates.clear(); Status.Reset();
    bAmbiguous=false; bPersistent=false; bPocket=false;
    Axis={}; Raw={}; Rest={};
}

bool FRotorRadio::Poll(bool bRescan)
{
    if(Device!=INDEX_NONE && bRescan)
    {
        const auto Found=FindJoysticks(this);
        const auto Match=[&](int32 Id,const FString& Signature)
        {
            return std::any_of(Found.begin(),Found.end(),[&](const auto& D){return D.Id==Id && D.Connection==Signature;});
        };
        if(!Match(Device,Connection)) {Disconnect();return false;}
        if(Stage==1) for(const auto& D:Candidates)
            if(!Match(D.Id,D.Connection)) {Disconnect();return false;}
    }
    if (Stage==1)
    {
        // First full-throttle sweep chooses a transmitter even when other
        // joysticks are connected. Multiple moving devices block capture.
        double Best=-1;
        int32 Moving=0;
        for (const auto& Candidate:Candidates)
        {
            FPositions Current{};
            if(!SampleJoystick(Candidate.Id,Current)){Disconnect();return false;}
            double Travel=0;
            for(int32 J=0;J<6;++J)Travel=FMath::Max(Travel,FMath::Abs(Current[J]-Candidate.Positions[J]));
            if(Travel>=.75)++Moving;
            if(Travel<=Best)continue;
            Best=Travel; Select(Candidate); Raw=Current; Rest=Candidate.Positions;
        }
        bAmbiguous=Moving>1;
        if(Best>=0)return true;
    }
    else if(Device!=INDEX_NONE)
    {
        if(SampleJoystick(Device,Raw))return true;
    }
    else
    {
        if(Preferred.IsEmpty() && GConfig)
            GConfig->GetString(RadioSection,TEXT("Selected"),Preferred,GGameUserSettingsIni);
        auto Found=FindJoysticks();
        if(!Found.empty())
        {
            if(Found.size()>1)
            {
                const auto It=std::find_if(Found.begin(),Found.end(),[&](const auto& D)
                    {return D.bPersistent && D.Profile==Preferred;});
                if(It!=Found.end()) std::iter_swap(Found.begin(),It);
            }
            Select(Found.front());
            bReady=bPersistent && (Found.size()==1 || Hardware==Preferred) && Load();
            return true;
        }
    }
    Disconnect();
    return false;
}

bool FRotorRadio::Valid() const
{
    return RedLineRadio::Valid(Axis);
}

bool FRotorRadio::Load()
{
    if (!bPersistent || Hardware.IsEmpty() || !GConfig) return false;
    RedLineRadio::Axes Saved{};
    for (int32 I=0; I<4; ++I)
    {
        FString Record;
        const FString Key=FString::Printf(TEXT("Axis%d"),I);
        if(!GConfig->GetString(*Hardware,*Key,Record,GGameUserSettingsIni)) return false;
        TArray<FString> V;
        Record.ParseIntoArray(V,TEXT(","),false);
        if(V.Num()!=4 || V[0].Len()!=1 || V[0][0]<'0' || V[0][0]>'5') return false;
        Saved[I]={FCString::Atoi(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]),FCString::Atod(*V[3])};
        if(Record!=RecordForAxis(Saved[I]))return false;
    }
    if(!RedLineRadio::Valid(Saved))return false;
    Axis=Saved;
    return true;
}
bool FRotorRadio::Save() const
{
    if (!bPersistent || Hardware.IsEmpty() || !GConfig || !bReady || !Valid())return false;
    for (int32 I=0;I<4;++I)
    {
        const FString Key=FString::Printf(TEXT("Axis%d"),I);
        GConfig->SetString(*Hardware,*Key,*RecordForAxis(Axis[I]),GGameUserSettingsIni);
    }
    GConfig->SetString(RadioSection,TEXT("Selected"),*Hardware,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    return true;
}

void FRotorRadio::BeginCalibration()
{
    if(Device==INDEX_NONE)return;
    bReady=false; bAmbiguous=false;
    Candidates.clear(); Stage=0; Status.Reset(); Axis={};
}

void FRotorRadio::Capture()
{
    if(Stage<0 || Device==INDEX_NONE)return;
    Status.Reset();
    if(Stage==0)
    {
        Candidates=FindJoysticks();
        if(Candidates.empty()){Status=TEXT("Reconnect the transmitter");return;}
        ++Stage;
        return;
    }
    if(Stage==1 && bAmbiguous){Status=TEXT("Move only the radio throttle");return;}
    using Result=RedLineRadio::CaptureResult;
    switch(RedLineRadio::Record(Stage,Axis,Rest,Raw))
    {
        case Result::Multiple: Status=TEXT("Move one stick only, keep throttle low"); return;
        case Result::InUse: Status=TEXT("That axis is already in use"); return;
        case Result::Short: Status=TEXT("Move the stick to its limit"); return;
        case Result::Opposite: Status=TEXT("Move the same axis fully to the opposite side"); return;
        case Result::Idle: Status=TEXT("Throttle low, center the other sticks"); return;
        case Result::Invalid: BeginCalibration(); Status=TEXT("Mapping invalid. Retry one axis at a time."); return;
        case Result::Ok: break;
    }
    if(Stage==1)Candidates.clear();
    if(Stage==9)
    {
        // Recheck the actual identity at the save boundary, including serial.
        const auto Found=FindJoysticks();
        const bool bSame=std::any_of(Found.begin(),Found.end(),[this](const FDevice& D){
            return D.Id==Device && D.Connection==Connection && D.Profile==Hardware;});
        if(!bSame){Disconnect();return;}
        Stage=-1; bReady=true; Preferred=Hardware;
        if(!Save())bPersistent=false;
        return;
    }
    ++Stage;
}

rl::Sticks FRotorRadio::Read() const
{
    if(!bReady)return {};
    const auto Signed=[this](int32 I){return RedLineRadio::Signed(Axis[I],Raw[Axis[I].Index]);};
    return {Signed(1),Signed(2),Signed(3),RedLineRadio::Throttle(Axis[0],Raw[Axis[0].Index])};
}
