#pragma once
// Include within Unreal's Windows platform types scope, or after Windows.h
// in a standalone test. No window, hooks or HID output reports are used.
#include <mmsystem.h>
#include <hidsdi.h>
#include <cfgmgr32.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
#include <string>
#include <vector>
#include <array>
#include <cstdint>

namespace RedLineRadioWin
{
struct Endpoint
{
    HANDLE Handle=nullptr;
    WORD Vendor=0,Product=0;
};
inline std::vector<Endpoint> Joysticks()
{
    std::vector<Endpoint> Matches;
    UINT Count=0;
    if(GetRawInputDeviceList(nullptr,&Count,sizeof(RAWINPUTDEVICELIST))!=0 || !Count)return {};
    std::vector<RAWINPUTDEVICELIST> Devices(Count);
    const auto N=GetRawInputDeviceList(Devices.data(),&Count,sizeof(RAWINPUTDEVICELIST));
    if(N>Devices.size())return {};
    for(UINT I=0;I<N;++I)
    {
        if(Devices[I].dwType!=RIM_TYPEHID)continue;
        RID_DEVICE_INFO Info{};
        UINT Size=sizeof(Info);
        Info.cbSize=Size;
        if(GetRawInputDeviceInfoW(Devices[I].hDevice,RIDI_DEVICEINFO,&Info,&Size)!=sizeof(Info))continue;
        const auto& H=Info.hid;
        if(H.usUsagePage!=1 || !(H.usUsage==4||H.usUsage==5||H.usUsage==8))continue;
        Matches.push_back({Devices[I].hDevice,static_cast<WORD>(H.dwVendorId),static_cast<WORD>(H.dwProductId)});
    }
    return Matches;
}

inline std::wstring PathFor(HANDLE RawDevice)
{
    UINT Size=0;
    if(GetRawInputDeviceInfoW(RawDevice,RIDI_DEVICENAME,nullptr,&Size)!=0 || !Size || Size>4096)return {};
    std::vector<wchar_t> Buffer(Size+1,0);
    if(GetRawInputDeviceInfoW(RawDevice,RIDI_DEVICENAME,Buffer.data(),&Size)==static_cast<UINT>(-1))return {};
    return Buffer.data();
}

// Ask DirectInput for the ephemeral WinMM slot -> HID path join only if
// multiple physical devices share a VID/PID or no unique raw match exists.
// Never infer ordering from enumeration, acquire a device, or poll axes here.
struct SlotPaths
{
    std::array<std::wstring,16> Paths{};
    std::array<int,16> Seen{};
    bool Scanned=false;
    static BOOL CALLBACK Add(LPCDIDEVICEINSTANCEW Instance,LPVOID Context)
    {
        struct State& Scan=*static_cast<State*>(Context);
        IDirectInputDevice8W* Device=nullptr;
        if(FAILED(Scan.Input->CreateDevice(Instance->guidInstance,&Device,nullptr)))return DIENUM_CONTINUE;
        DIPROPDWORD Id{};
        DIPROPGUIDANDPATH Path{};
        Id.diph={sizeof(Id),sizeof(DIPROPHEADER),0,DIPH_DEVICE};
        Path.diph={sizeof(Path),sizeof(DIPROPHEADER),0,DIPH_DEVICE};
        if(SUCCEEDED(Device->GetProperty(DIPROP_JOYSTICKID,&Id.diph)) &&
           Id.dwData<Scan.Out->Paths.size() &&
           SUCCEEDED(Device->GetProperty(DIPROP_GUIDANDPATH,&Path.diph)) && Path.wszPath[0])
        {
            auto& Out=*Scan.Out;
            if(++Out.Seen[Id.dwData]==1)Out.Paths[Id.dwData]=Path.wszPath;
            else Out.Paths[Id.dwData].clear();
        }
        Device->Release();
        return DIENUM_CONTINUE;
    }
    struct State { IDirectInput8W* Input; SlotPaths* Out; };
    const std::wstring& Get(std::size_t Index)
    {
        if(!Scanned)
        {
            Scanned=true;
            IDirectInput8W* Input=nullptr;
            if(SUCCEEDED(DirectInput8Create(GetModuleHandleW(nullptr),0x0800,IID_IDirectInput8W,
                reinterpret_cast<void**>(&Input),nullptr)))
            {
                State Data{Input,this};
                Input->EnumDevices(DI8DEVCLASS_GAMECTRL,Add,&Data,DIEDFL_ATTACHEDONLY);
                Input->Release();
            }
        }
        return Paths[Index];
    }
};

inline std::wstring Container(const wchar_t* Path)
{
    // SDK DEVPKEY_Device_InstanceId and DEVPKEY_Device_ContainerId. Local
    // constants avoid defining all of devpkey.h's external keys in a UE unity TU.
    constexpr DEVPROPKEY InstanceKey={{0x78c34fc8,0x104a,0x4aca,{0x9e,0xa4,0x52,0x4d,0x52,0x99,0x6e,0x57}},256};
    constexpr DEVPROPKEY ContainerKey={{0x8c7ed206,0x3f8a,0x4827,{0xb3,0xab,0xae,0x9e,0x1f,0xae,0xfc,0x6c}},2};
    wchar_t Instance[MAX_DEVICE_ID_LEN]{};
    DEVPROPTYPE Type{};
    ULONG Size=sizeof(Instance);
    if(CM_Get_Device_Interface_PropertyW(Path,&InstanceKey,&Type,reinterpret_cast<PBYTE>(Instance),&Size,0)!=CR_SUCCESS ||
        Type!=DEVPROP_TYPE_STRING)return {};
    DEVINST Node{};
    if(CM_Locate_DevNodeW(&Node,Instance,CM_LOCATE_DEVNODE_NORMAL)!=CR_SUCCESS)return {};
    GUID Id{};
    Size=sizeof(Id);
    if(CM_Get_DevNode_PropertyW(Node,&ContainerKey,&Type,reinterpret_cast<PBYTE>(&Id),&Size,0)!=CR_SUCCESS ||
       Type!=DEVPROP_TYPE_GUID || Size!=sizeof(Id) || IsEqualGUID(Id,GUID{}))return {};
    std::wstring Key;
    constexpr wchar_t Hex[]=L"0123456789abcdef";
    for(std::size_t I=0;I<sizeof(Id);++I)
    {
        auto Byte=reinterpret_cast<const unsigned char*>(&Id)[I];
        Key+=Hex[Byte>>4];Key+=Hex[Byte&15];
    }
    return Key;
}

struct Identity
{
    std::wstring Name, Serial, ContainerId;
    bool Read(const std::wstring& Path,WORD Vendor,WORD Product)
    {
        if(Path.empty())return false;
        HANDLE Handle=CreateFileW(Path.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
        if(Handle==INVALID_HANDLE_VALUE)return false;
        HIDD_ATTRIBUTES Caps{};
        Caps.Size=sizeof(Caps);
        const bool Match=HidD_GetAttributes(Handle,&Caps) && Caps.VendorID==Vendor && Caps.ProductID==Product;
        if(Match)
        {
            wchar_t ProductName[256]{},SerialNumber[256]{};
            if(HidD_GetProductString(Handle,ProductName,sizeof(ProductName)))
            {
                ProductName[255]=0;Name=ProductName;
            }
            if(HidD_GetSerialNumberString(Handle,SerialNumber,sizeof(SerialNumber)))
            {
                SerialNumber[255]=0;Serial=SerialNumber;
            }
        }
        CloseHandle(Handle);
        if(Match)ContainerId=Container(Path.c_str());
        return Match;
    }
};

// A second, read-only handle counts HID completions without waiting on the
// simulation thread. Input values still come solely from WinMM. Only one
// read may be outstanding. No report bytes are persisted or forwarded.
struct ReportReader
{
    HANDLE File=INVALID_HANDLE_VALUE;
    OVERLAPPED Async{};
    std::vector<unsigned char> Buffer;
    bool Pending=false;
    explicit ReportReader(const wchar_t* Path)
    {
        if(!Path || !*Path)return;
        File=CreateFileW(Path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
        if(File==INVALID_HANDLE_VALUE)return;
        PHIDP_PREPARSED_DATA Data=nullptr;
        if(!HidD_GetPreparsedData(File,&Data)){Close();return;}
        HIDP_CAPS Caps{};
        const auto Result=HidP_GetCaps(Data,&Caps);
        HidD_FreePreparsedData(Data);
        if(Result!=HIDP_STATUS_SUCCESS || !Caps.InputReportByteLength || Caps.InputReportByteLength>4096)
        {Close();return;}
        Buffer.resize(Caps.InputReportByteLength);
        Async.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(!Async.hEvent)Close();
    }
    ReportReader(const ReportReader&)=delete;
    ReportReader& operator=(const ReportReader&)=delete;
    ~ReportReader(){Close();}
    void Close()
    {
        if(File!=INVALID_HANDLE_VALUE)
        {
            if(Pending)
            {
                CancelIoEx(File,&Async);
                DWORD Bytes=0;
                GetOverlappedResult(File,&Async,&Bytes,TRUE);
                Pending=false;
            }
            CloseHandle(File);File=INVALID_HANDLE_VALUE;
        }
        if(Async.hEvent){CloseHandle(Async.hEvent);Async.hEvent=nullptr;}
    }
    int Drain()
    {
        if(File==INVALID_HANDLE_VALUE)return -1;
        int Count=0;
        while(Count<64)
        {
            DWORD Bytes=0;
            if(Pending)
            {
                if(!GetOverlappedResult(File,&Async,&Bytes,FALSE))
                {
                    if(GetLastError()==ERROR_IO_INCOMPLETE)return Count;
                    Pending=false; Close();return -1;
                }
                Pending=false;
            }
            else
            {
                ResetEvent(Async.hEvent);
                if(!ReadFile(File,Buffer.data(),static_cast<DWORD>(Buffer.size()),&Bytes,&Async))
                {
                    if(GetLastError()==ERROR_IO_PENDING){Pending=true;return Count;}
                    Close();return -1;
                }
            }
            if(Bytes!=Buffer.size()){Close();return -1;}
            ++Count;
        }
        return Count;
    }
};
}
