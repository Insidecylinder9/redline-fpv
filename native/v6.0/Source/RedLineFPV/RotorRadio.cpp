#include "RotorRadio.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include "RadioDeviceWin.h"
#include "Windows/HideWindowsPlatformTypes.h"
#endif

struct FRedLineReportReader
{
    RedLineRadio::ReportMeter Meter;
#if PLATFORM_WINDOWS
    RedLineRadioWin::ReportReader Reader;
    explicit FRedLineReportReader(const FString& Path):Reader(*Path){}
    void Update(){Meter.Observe(FPlatformTime::Seconds(),Reader.Drain());}
#else
    explicit FRedLineReportReader(const FString&){}
    void Update(){}
#endif
};

namespace
{
using FControllerStore=RedLineRadio::memory::Store;
using EProfileResult=RedLineRadio::memory::Result;
constexpr auto RadioSection=TEXT("RedLineFPV.Radio.V22");

FControllerStore ControllerStore()
{
    FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA"));
    FPaths::NormalizeDirectoryName(Root);
    if(Root.IsEmpty() || FPaths::IsRelative(Root) || Root.StartsWith(TEXT("//")) ||
        Root.Contains(TEXT("/OneDrive")))return {};
    Root/=TEXT("RedLineFPV/ControllerProfiles");
    return {std::filesystem::path(*Root)};
}
bool AllowProfileWrites()
{
    return !FParse::Param(FCommandLine::Get(),TEXT("RedLineProof")) &&
           !FParse::Param(FCommandLine::Get(),TEXT("Unattended"));
}
std::string ProfileKey(const FString& Value)
{
    return TCHAR_TO_UTF8(*Value);
}
FString Digest(const FString& Value)
{
    return FMD5::HashBytes(reinterpret_cast<const uint8*>(*Value),Value.Len()*sizeof(TCHAR));
}
bool SampleJoystick(int32 Id, FRotorRadio::FPositions& Positions, uint32& Buttons)
{
#if PLATFORM_WINDOWS
    JOYINFOEX Axes{};
    Axes.dwSize = sizeof(Axes);
    Axes.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(Id, &Axes) != JOYERR_NOERROR) return false;
    const unsigned long Values[6] = {Axes.dwXpos, Axes.dwYpos, Axes.dwZpos, Axes.dwRpos, Axes.dwUpos, Axes.dwVpos};
    for (int32 I=0; I<6; ++I) Positions[I] = Values[I]/32767.5 - 1.0;
    Buttons=Axes.dwButtons;
    return true;
#else
    return false;
#endif
}

#if PLATFORM_WINDOWS
bool UsefulSerial(const FString& Id)
{
    return Id.Len()>=6 && Id!=TEXT("123456") && Id!=TEXT("12345678") && Id!=TEXT("123456789") &&
           Id!=TEXT("0123456789") && Id!=TEXT("000000000001") && Id!=TEXT("00000000001A") &&
           Id!=TEXT("DEFAULT") && Id!=TEXT("UNKNOWN") && Id!=TEXT("SERIALNUMBER") &&
           Id!=FString::ChrN(Id.Len(),Id[0]);
}

FString OemLabel(const JOYCAPSW& Caps)
{
    WCHAR Product[256]={};
    DWORD Size=sizeof(Product);
    const FString Key=FString::Printf(
        TEXT("System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%04X&PID_%04X"),
        uint32(Caps.wMid),uint32(Caps.wPid));
    if(RegGetValueW(HKEY_CURRENT_USER,*Key,L"OEMName",RRF_RT_REG_SZ,nullptr,Product,&Size)==0)
        return FString(Product);
    return FString(Caps.szPname);
}

void Resolve(FRotorRadio::FDevice& Item,const JOYCAPSW& Caps,const FString& Model,const std::wstring& Path)
{
    RedLineRadioWin::Identity Identity;
    const bool HaveDevice=Identity.Read(Path,Caps.wMid,Caps.wPid);
    Item.Product=Identity.Name.empty()?OemLabel(Caps):FString(Identity.Name.c_str());
    Item.Product=Item.Product.TrimStartAndEnd();
    Item.bPocket=Item.Product.Contains(TEXT("RadioMaster Pocket"),ESearchCase::IgnoreCase);
    if(Item.bPocket)Item.Product=TEXT("RadioMaster Pocket");
    Item.Preset=RedLineRadio::Model(*Item.Product,Caps.wMid,Caps.wNumAxes);
    if(!HaveDevice || Item.Product.IsEmpty())return;
    Item.Path=Path.c_str();
    const FString Prefix=FString::Printf(TEXT("%04x:%04x|%s|"),
        uint32(Caps.wMid),uint32(Caps.wPid),*Item.Product.ToUpper());
    if(!Identity.ContainerId.empty())
        Item.ContainerKey=Digest(Prefix+TEXT("container|")+Identity.ContainerId.c_str()).ToLower();
    const FString Serial=FString(Identity.Serial.c_str()).TrimStartAndEnd().ToUpper();
    if(UsefulSerial(Serial))
    {
        Item.Profile=Digest(Prefix+TEXT("serial|")+Serial).ToLower();
        // The legacy key used the original, un-normalised product descriptor.
        Item.Legacy=FString(RadioSection)+TEXT(".")+Model+TEXT(".")+
            Digest(Serial+TEXT("|")+Identity.Name.c_str());
    }
    else Item.Profile=Item.ContainerKey;
    Item.bPersistent=!Item.Profile.IsEmpty();
}
#endif

std::vector<FRotorRadio::FDevice> FindJoysticks(const FRotorRadio::FDevice* Active=nullptr)
{
    std::vector<FRotorRadio::FDevice> Result;
#if PLATFORM_WINDOWS
    const int32 Count=FMath::Min(16,static_cast<int32>(joyGetNumDevs()));
    std::vector<JOYCAPSW> Slots;
    for (int32 Id=0; Id<Count; ++Id)
    {
        FRotorRadio::FDevice Candidate;
        if (!SampleJoystick(Id,Candidate.Positions,Candidate.Buttons)) continue;
        JOYCAPSW Caps{};
        if (joyGetDevCapsW(Id,&Caps,sizeof(Caps))!=JOYERR_NOERROR || Caps.wNumAxes<4) continue;
        Candidate.Id=Id;
        Result.push_back(Candidate);
        Slots.push_back(Caps);
    }
    if(Result.empty())return Result;
    const auto Hids=RedLineRadioWin::Joysticks();
    RedLineRadioWin::SlotPaths Lookup;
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
        if(Active && Active->Id==Item.Id && Active->Connection==Item.Connection && Num>0)
        {
            auto Data=*Active;
            Data.Positions=Item.Positions; Data.Buttons=Item.Buttons;
            Item=Data;
        }
        else
        {
            auto Path=Num==1 && Duplicates==1?RedLineRadioWin::PathFor(Match):Lookup.Get(Item.Id);
            Resolve(Item,Caps,Model,Path);
        }
    }
    // If devices report the same serial, identify each by its own container.
    // If the duplicate cannot be disambiguated, offer session-only setup.
    for(std::size_t I=0;I<Result.size();++I)
    {
        const auto Shared=Result[I].Profile;
        if(Shared.IsEmpty())continue;
        if(std::count_if(Result.begin(),Result.end(),[&](const auto& D){return Shared==D.Profile;})<2)continue;
        for(auto& D:Result)
        {
            if(D.Profile!=Shared)continue;
            D.Legacy.Reset();
            D.Profile=D.ContainerKey;
            if(std::count_if(Result.begin(),Result.end(),[&](const auto& Other){
                return Other.ContainerKey==D.ContainerKey;})>1)D.Profile.Reset();
            D.bPersistent=!D.Profile.IsEmpty();
        }
    }
#endif
    return Result;
}

FString RecordForAxis(const FRotorRadio::FAxis& A)
{
    return FString::Printf(TEXT("%d,%.7f,%.7f,%.7f"),A.Index,A.Center,A.Positive,A.Negative);
}
bool ReadV22(const FString& Section,RedLineRadio::Axes& Saved)
{
    if(!GConfig || Section.IsEmpty())return false;
    for (int32 I=0; I<4; ++I)
    {
        FString Record;
        const FString Key=FString::Printf(TEXT("Axis%d"),I);
        if(!GConfig->GetString(*Section,*Key,Record,GGameUserSettingsIni)) return false;
        TArray<FString> V;
        Record.ParseIntoArray(V,TEXT(","),false);
        if(V.Num()!=4 || V[0].Len()!=1 || V[0][0]<'0' || V[0][0]>'5') return false;
        Saved[I]={FCString::Atoi(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]),FCString::Atod(*V[3])};
        if(Record!=RecordForAxis(Saved[I]))return false;
    }
    return RedLineRadio::Valid(Saved);
}
}

FString FRotorRadio::Label() const
{
    if(Device==INDEX_NONE)return {};
    return Selected.Product.IsEmpty()?FString::Printf(TEXT("USB joystick %d"),Device+1):Selected.Product.Left(42);
}

void FRotorRadio::Select(const FDevice& Candidate)
{
    if(Device!=Candidate.Id || Connection!=Candidate.Connection)
    {
        Reports.reset();
        if(!Candidate.Path.IsEmpty())Reports=std::make_shared<FRedLineReportReader>(Candidate.Path);
    }
    Selected=Candidate;
    Hardware=Candidate.Profile;
    Connection=Candidate.Connection;
    bPersistent=Candidate.bPersistent;
    bPocket=Candidate.bPocket;
    Device=Candidate.Id;
    Raw=Candidate.Positions;
    Buttons=Candidate.Buttons;
}

void FRotorRadio::Disconnect()
{
    Reports.reset();
    bReady=false; Device=INDEX_NONE; Stage=-1;
    Hardware.Reset(); Connection.Reset(); Candidates.clear(); Status.Reset();
    bAmbiguous=false; bPersistent=false; bPocket=false;
    Axis={}; Raw={}; Rest={}; Selected={}; Quick={};
    Buttons=0; ArmButton=0; bLoaded=false; bRecovered=false; ControllerCount=0;
}

double FRotorRadio::ReportHz()const
{
    return Reports?Reports->Meter.Hz:0.;
}

bool FRotorRadio::Poll(bool bRescan)
{
    auto Lost=[this]()
    {
        if(bReady && !Hardware.IsEmpty())Awaiting=Hardware;
        Disconnect();return false;
    };
    if(Device!=INDEX_NONE && bRescan)
    {
        const auto Found=FindJoysticks(&Selected);
        ControllerCount=static_cast<int32>(Found.size());
        const auto Match=[&](const FDevice& Candidate)
        {
            return std::any_of(Found.begin(),Found.end(),[&](const auto& D){
                return D.Id==Candidate.Id && D.Connection==Candidate.Connection && D.Profile==Candidate.Profile;});
        };
        if(!Match(Selected))return Lost();
        if(Stage==1)for(const auto& D:Candidates)if(!Match(D))return Lost();
    }
    if(Reports)Reports->Update();
    if (Stage==1)
    {
        // Each setup starts on the deliberately selected controller. Ignore
        // all other devices' axes so a connected gamepad cannot steal a slot.
        if(Candidates.size()!=1 || !SampleJoystick(Device,Raw,Buttons))return Lost();
        Rest=Candidates[0].Positions;
        return true;
    }
    if(Device!=INDEX_NONE)
    {
        if(SampleJoystick(Device,Raw,Buttons))return true;
        return Lost();
    }
    if(!bRescan)return false;
    auto Found=FindJoysticks();
    ControllerCount=static_cast<int32>(Found.size());
    if(Found.empty())return false;
    const auto Disk=ControllerStore();
    if(Preferred.IsEmpty())
    {
        const auto Last=Disk.Preferred();
        Preferred=UTF8_TO_TCHAR(Last.c_str());
    }
    if(!Awaiting.IsEmpty())
    {
        // Reattach to the exact same device after input loss. A second
        // controller must not inherit an interrupted Acro session.
        const auto It=std::find_if(Found.begin(),Found.end(),[&](const auto& D){return D.Profile==Awaiting;});
        if(It==Found.end())return false;
        Select(*It); Awaiting.Reset();
    }
    else
    {
        auto Known=[&](const FDevice& D)
        {
            RedLineRadio::Profile Profile;
            auto Source=Disk.Load(ProfileKey(D.Profile),Profile,false);
            return Source==EProfileResult::Current || Source==EProfileResult::Restored ||
                (Source==EProfileResult::New && ReadV22(D.Legacy,Profile.Map));
        };
        Select(Found.size()==1?Found.front():Found[RedLineRadio::Choose(Found,Preferred,Known)]);
    }
    bReady=Load();
    return true;
}

bool FRotorRadio::Valid() const
{
    return RedLineRadio::Valid(Axis);
}

bool FRotorRadio::Load()
{
    if (!bPersistent || Hardware.IsEmpty())return false;
    RedLineRadio::Profile Saved;
    const auto Disk=ControllerStore();
    const auto Key=ProfileKey(Hardware);
    auto Source=Disk.Load(Key,Saved,AllowProfileWrites());
    if(Source==EProfileResult::New)
    {
        // An exact V22 key contains the matching serial hash. Never import
        // a default map by vendor/product alone. No writes to legacy files.
        if(!ReadV22(Selected.Legacy,Saved.Map))return false;
        if(AllowProfileWrites() && !Disk.Save(Key,Saved))bPersistent=false;
    }
    else if(Source!=EProfileResult::Current && Source!=EProfileResult::Restored)return false;
    Axis=Saved.Map;Quick=Saved.Quick;ArmButton=Saved.ArmButton;
    bLoaded=true;bRecovered=Source==EProfileResult::Restored;Preferred=Hardware;
    return true;
}

bool FRotorRadio::Save() const
{
    if(!AllowProfileWrites() || !bPersistent || !bReady || !Valid())return false;
    return ControllerStore().Save(ProfileKey(Hardware),{Axis,Quick,ArmButton});
}

bool FRotorRadio::Remember(int32 Frame,int32 Pad,int32 Rate,int32 Feel,int32 Power)
{
    const RedLineRadio::LastFlight Next{Frame,Pad,Rate,Feel,Power,true};
    if(!bReady || !Next.InRange())return false;
    if(Next==Quick)return bPersistent;
    const auto Old=Quick;
    Quick=Next;
    if(Save())return true;
    Quick=Old;return false;
}

bool FRotorRadio::Forget()
{
    if(Device==INDEX_NONE)return false;
    if(!Hardware.IsEmpty() && (!AllowProfileWrites() || !ControllerStore().Forget(ProfileKey(Hardware))))return false;
    if(Preferred==Hardware)Preferred.Reset();
    Quick={};ArmButton=0;bLoaded=bRecovered=false;
    BeginCalibration();
    return true;
}

bool FRotorRadio::NextController()
{
    auto Found=FindJoysticks();
    if(Found.empty() || (Found.size()==1 && Device==Found.front().Id && Connection==Found.front().Connection))
        return false;
    auto It=std::find_if(Found.begin(),Found.end(),[&](const auto& D){
        return D.Id==Device && D.Connection==Connection;});
    if(It==Found.end() || ++It==Found.end())It=Found.begin();
    Disconnect();Awaiting.Reset();
    ControllerCount=static_cast<int32>(Found.size());
    Select(*It);
    bReady=Load();
    if(bReady)Save();
    return true;
}

bool FRotorRadio::HasPreset()const
{
    return Device!=INDEX_NONE && Selected.Preset!=RedLineRadio::Preset::None;
}
bool FRotorRadio::ConfirmPreset()
{
    if(Stage!=0 || !HasPreset())return false;
    if(!RedLineRadio::Confirm(Selected.Preset,Raw,Axis))
    {Status=TEXT("Check idle and centres or use full setup");return false;}
    return Complete();
}

bool FRotorRadio::BindArm()
{
    if(Device==INDEX_NONE || (!bReady && Stage!=0))return false;
    const int Index=RedLineRadio::SingleButton(Buttons);
    if(Index<0){Status=TEXT("Hold one arm switch only");return false;}
    const int Old=ArmButton;
    ArmButton=Index;
    if(bReady && bPersistent && !Save()){ArmButton=Old;return false;}
    return true;
}
bool FRotorRadio::Armed()const
{
    return bReady && RedLineRadio::ArmActive(ArmButton,Buttons);
}

void FRotorRadio::BeginCalibration()
{
    if(Device==INDEX_NONE)return;
    bReady=false;bLoaded=false;bAmbiguous=false;bRecovered=false;
    Candidates.clear();Stage=0;Status.Reset();Axis={};
}

bool FRotorRadio::Complete()
{
    // Always re-read the hardware descriptor at the save boundary.
    const auto Found=FindJoysticks();
    const bool bSame=std::any_of(Found.begin(),Found.end(),[this](const FDevice& D){
        return D.Id==Device && D.Connection==Connection && D.Profile==Hardware;});
    if(!bSame){Disconnect();return false;}
    if(!Valid()){BeginCalibration();Status=TEXT("Retry setup");return false;}
    Stage=-1;bReady=true;Preferred=Hardware;
    if(!Save())bPersistent=false;
    return true;
}

void FRotorRadio::Capture()
{
    if(Stage<0 || Device==INDEX_NONE)return;
    Status.Reset();
    if(Stage==0)
    {
        auto Initial=Selected;
        Initial.Positions=Raw;
        Candidates={Initial}; Rest=Raw;
        ++Stage;
        return;
    }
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
    if(Stage==9){Complete();return;}
    ++Stage;
}

rl::Sticks FRotorRadio::Read() const
{
    if(!bReady)return {};
    const auto Signed=[this](int32 I){return RedLineRadio::Signed(Axis[I],Raw[Axis[I].Index]);};
    return {Signed(1),Signed(2),Signed(3),RedLineRadio::Throttle(Axis[0],Raw[Axis[0].Index])};
}

void FRotorRadio::TestLink(bool bAttach)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("RedLineProof"))||!FParse::Param(FCommandLine::Get(),TEXT("RedLineRadioV2")))return;
    if(!bAttach){Disconnect();return;}
    FDevice Fixture;
    Fixture.Id=19;Fixture.Profile=TEXT("isolated");Fixture.Product=TEXT("RadioMaster Pocket");Fixture.bPocket=true;
    Select(Fixture);
    Axis[0]={2,-1.,1.,-1.};Axis[1]={0,0.,1.,-1.};Axis[2]={1,0.,1.,-1.};Axis[3]={3,0.,1.,-1.};
    bReady=bLoaded=Valid();
}
