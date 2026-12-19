#pragma once

#include "RadioCalibration.h"
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

namespace RedLineRadio
{
struct LastFlight
{
    int Frame=1, Pad=0, Rate=0, Feel=0, Power=1;
    bool Valid=false;
    bool InRange() const
    {
        return Frame>=0 && Frame<3 && Pad>=0 && Pad<256 && Rate>=0 && Rate<3 &&
            Feel>=0 && Feel<3 && Power>=0 && Power<3;
    }
    bool operator==(const LastFlight& Other)const
    {
        return Frame==Other.Frame && Pad==Other.Pad && Rate==Other.Rate &&
            Feel==Other.Feel && Power==Other.Power && Valid==Other.Valid;
    }
};

struct Profile
{
    Axes Map{};
    LastFlight Quick{};
    int ArmButton=0;
    bool Good()const{return Valid(Map) && Quick.InRange() && ArmButton>=0 && ArmButton<=32;}
};

// Templates are suggestions on first connection, never automatic calibration.
// USB mixes differ even among identical transmitters. An unknown layout always
// has the full manual sweep available. The Pocket layout uses measured AETR.
enum class Preset { None, Radio6, Radio4, Xbox, PlayStation };
inline Preset Model(std::wstring Name,unsigned Vendor,int AxesCount)
{
    for(auto& C:Name)if(C>=L'a'&&C<=L'z')C-=L'a'-L'A';
    const auto Is=[&](const wchar_t* Token){return Name.find(Token)!=std::wstring::npos;};
    if(Is(L"XBOX") || Is(L"XINPUT") || Vendor==0x045e)return Preset::Xbox;
    if(Is(L"PLAYSTATION") || Is(L"DUALSENSE") || Is(L"DUALSHOCK") || Vendor==0x054c)return Preset::PlayStation;
    if(Is(L"RADIOMASTER") || Is(L"POCKET") || Is(L"BOXER") || Is(L"TX16S") || Is(L"ZORRO") ||
       Is(L"TANGO") || Is(L"JUMPER") || Is(L"FRSKY") || Is(L"TARANIS") || Is(L"DJI") ||
       Is(L"EDGETX") || Is(L"OPENTX"))
        return AxesCount>=6?Preset::Radio6:Preset::Radio4;
    return Preset::None;
}

inline Axes TemplateAxes(Preset Type)
{
    switch(Type)
    {
        case Preset::Radio6: return {{{2,-1,1,-1},{0,0,1,-1},{1,0,1,-1},{5,0,1,-1}}};
        case Preset::Radio4: return {{{2,-1,1,-1},{0,0,1,-1},{1,0,1,-1},{3,0,1,-1}}};
        case Preset::Xbox: return {{{1,1,-1,1},{4,0,1,-1},{3,0,-1,1},{0,0,1,-1}}};
        case Preset::PlayStation: return {{{1,1,-1,1},{2,0,1,-1},{3,0,-1,1},{0,0,1,-1}}};
        default:return {};
    }
}

inline bool Confirm(Preset Type,const Positions& Raw,Axes& Out)
{
    auto Test=TemplateAxes(Type);
    if(Type==Preset::None || Record(9,Test,Raw,Raw)!=CaptureResult::Ok)return false;
    for(auto& A:Test)A.Center=Raw[A.Index];
    // Use the observed low endpoint, never map the remaining stick to idle.
    Test[0].Negative=Test[0].Center;
    if(!Valid(Test))return false;
    Out=Test;
    return true;
}

inline int SingleButton(std::uint32_t Buttons)
{
    if(!Buttons)return 0; // explicit clear
    if(Buttons&(Buttons-1))return -1; // ambiguous
    int Index=1;
    while((Buttons>>=1)!=0)++Index;
    return Index;
}
inline bool ArmActive(int Index,std::uint32_t Buttons)
{
    return Index==0 || (Index>0 && Index<=32 && (Buttons&(1u<<(Index-1)))!=0);
}

// When two devices are present, prefer the last selected *known* profile.
// Never key a file by the WinMM sample address. If a serial is shared,
// require disambiguation by container instead of swapping mappings.
template<class DeviceList,class Key,class Known>
inline std::size_t Choose(const DeviceList& Devices,const Key& Preferred,Known IsKnown)
{
    std::size_t Best=0;
    int Score=-1;
    for(std::size_t I=0;I<Devices.size();++I)
    {
        const auto& D=Devices[I];
        const int Rank=D.bPersistent?(IsKnown(D)?(D.Profile==Preferred?4:3):(D.Profile==Preferred?2:1)):0;
        if(Rank>Score){Score=Rank;Best=I;}
    }
    return Best;
}

// Reports can arrive multiple times per render frame. Measure report counts
// over real time, independently of rendering and whether the sticks changed.
// Reject undersampled windows and do not let one slow frame lower the estimate.
struct ReportMeter
{
    int Count=0, Windows=0;
    double Start=-1,Last=-1,Hz=0;
    void Observe(double Now,int Reports)
    {
        if(Reports<0 || Reports>=32 || Last<0 || Now<=Last || Now-Last>.075)
        {
            Start=Last=Now;Count=0;return;
        }
        Last=Now;
        Count+=Reports;
        if(Now-Start<.65)return;
        const double Measured=Count/(Now-Start);
        if(Measured>=30 && Measured<=2000)
        {
            if(!Windows || Measured>Hz*1.3 || Measured<Hz*.7)Hz=Measured;
            else Hz=.75*Hz+.25*Measured;
            ++Windows;
        }
        Start=Now;Count=0;
    }
};

// Only a digest is allowed in a filename or on disk. CRC catches incomplete
// writes and accidental edits. It is not a security or authentication scheme.
namespace memory
{
namespace fs=std::filesystem;
inline bool KeyValid(const std::string& Key)
{
    return Key.size()==32 && Key.find_first_not_of("0123456789abcdef")==std::string::npos;
}

inline std::uint32_t Check(std::string_view Data)
{
    std::uint32_t Result=0xffffffffu;
    for(unsigned char C:Data)
    {
        Result^=C;
        for(int I=0;I<8;++I)Result=(Result>>1)^((Result&1u)?0xedb88320u:0u);
    }
    return Result^0xffffffffu;
}
inline std::string Encode(const std::string& Key,const Profile& Source)
{
    if(!KeyValid(Key) || !Source.Good())return {};
    std::string Text="RL-RADIO-2|"+Key+"|";
    auto Put=[&](auto V)
    {
        char Buffer[64];
        const auto Result=std::to_chars(Buffer,Buffer+sizeof(Buffer),V);
        Text.append(Buffer,static_cast<std::size_t>(Result.ptr-Buffer));
        Text+='|';
    };
    for(const auto& A:Source.Map){Put(A.Index);Put(A.Center);Put(A.Positive);Put(A.Negative);}
    const auto& Q=Source.Quick;
    Put(Q.Valid?1:0);Put(Q.Frame);Put(Q.Pad);Put(Q.Rate);Put(Q.Feel);Put(Q.Power);Put(Source.ArmButton);
    Put(Check(Text));
    return Text;
}
inline bool Decode(const std::string& Key,const std::string& Text,Profile& Out)
{
    const std::string Prefix="RL-RADIO-2|"+Key+"|";
    if(!KeyValid(Key) || Text.compare(0,Prefix.size(),Prefix)!=0)return false;
    const char* Start=Text.data()+Prefix.size();
    const char* End=Text.data()+Text.size();
    auto Get=[&](auto& V)
    {
        const auto Result=std::from_chars(Start,End,V);
        if(Result.ec!=std::errc{} || Result.ptr>=End || *Result.ptr!='|')return false;
        Start=Result.ptr+1;
        return true;
    };
    Profile Temp{};
    for(auto& A:Temp.Map)if(!Get(A.Index)||!Get(A.Center)||!Get(A.Positive)||!Get(A.Negative))return false;
    int HasQuick=0;
    auto& Q=Temp.Quick;
    if(!Get(HasQuick) || (HasQuick!=0 && HasQuick!=1) || !Get(Q.Frame) || !Get(Q.Pad) ||
       !Get(Q.Rate) || !Get(Q.Feel) || !Get(Q.Power) || !Get(Temp.ArmButton))return false;
    Q.Valid=HasQuick!=0;
    const auto Expected=Check(std::string_view(Text.data(),static_cast<std::size_t>(Start-Text.data())));
    std::uint32_t Sum=0;
    if(!Get(Sum)||Start!=End||Sum!=Expected||!Temp.Good())return false;
    Out=Temp;
    return true;
}

inline std::string Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    if(!In)return {};
    const auto Size=static_cast<std::streamoff>(In.tellg());
    if(Size<1 || Size>2048)return {};
    std::string Buffer(static_cast<std::size_t>(Size),'\0');
    if(!In.seekg(0).read(Buffer.data(),Size))return {};
    return Buffer;
}
inline bool Write(const fs::path& File,const std::string& Text)
{
    if(Text.empty())return false;
    std::error_code EC;
    fs::create_directories(File.parent_path(),EC);
    if(EC)return false;
    auto Pending=File;
    Pending+=".tmp";
    std::ofstream Out(Pending,std::ios::binary|std::ios::trunc);
    if(!Out.write(Text.data(),static_cast<std::streamsize>(Text.size())))return false;
    Out.close();
    if(!Out || Read(Pending)!=Text)return false;
    fs::rename(Pending,File,EC);
    return !EC;
}

enum class Result { New, Current, Restored, Forgotten, Damaged };
struct Store
{
    fs::path Root;
    bool CanUse(const std::string& Key)const{return Root.is_absolute() && KeyValid(Key);}
    std::string Preferred()const
    {
        if(!Root.is_absolute())return {};
        auto Key=Read(Root/"last");
        return KeyValid(Key)?Key:std::string{};
    }
    bool Save(const std::string& Key,const Profile& Source)const
    {
        if(!CanUse(Key))return false;
        const auto Text=Encode(Key,Source);
        if(Text.empty())return false;
        // The backup mirrors the last successful write, including the first.
        if(!Write(Root/(Key+".profile"),Text) || !Write(Root/(Key+".bak"),Text))return false;
        if(Preferred()!=Key && !Write(Root/"last",Key))return false;
        return true;
    }
    bool Forget(const std::string& Key)const
    {
        if(!CanUse(Key))return false;
        // Both records are replaced, not just hidden. A marker keeps an old
        // read-only V22 entry from silently reimporting on the next launch.
        if(!Write(Root/(Key+".profile"),"RESET-2") || !Write(Root/(Key+".bak"),"RESET-2"))return false;
        if(Preferred()==Key)return Write(Root/"last","RESET-2");
        return true;
    }
    Result Load(const std::string& Key,Profile& Out,bool Repair=true)const
    {
        if(!CanUse(Key))return Result::Damaged;
        const auto File=Root/(Key+".profile"), Backup=Root/(Key+".bak");
        const auto Text=Read(File);
        if(Text=="RESET-2")return Result::Forgotten;
        if(Decode(Key,Text,Out))
        {
            if(Repair && Read(Backup)!=Text)Write(Backup,Text);
            return Result::Current;
        }
        const auto Mirror=Read(Backup);
        if(Mirror=="RESET-2")return Result::Forgotten;
        if(Decode(Key,Mirror,Out))
        {
            if(Repair)Write(File,Mirror);
            return Result::Restored;
        }
        std::error_code A,B;
        if(fs::exists(File,A)||fs::exists(Backup,B)||A||B)return Result::Damaged;
        return Result::New;
    }
};
}
}
