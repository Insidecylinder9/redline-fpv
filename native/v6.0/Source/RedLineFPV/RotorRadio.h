#pragma once
#include "CoreMinimal.h"
#include "FlightCore.h"
#include "RadioCalibration.h"
#include "RadioMemory.h"
#include <memory>

struct FRedLineReportReader;

// Connection is temporary. Hardware is the digest of a validated USB identity.
// A WinMM slot number is a sample address only.
struct FRotorRadio
{
    using FAxis = RedLineRadio::Axis;
    using FPositions = RedLineRadio::Positions;
    struct FDevice
    {
        int32 Id = INDEX_NONE;
        FString Profile, Connection, Legacy, Product, Path, ContainerKey;
        FPositions Positions{};
        uint32 Buttons=0;
        RedLineRadio::Preset Preset=RedLineRadio::Preset::None;
        bool bPersistent = false, bPocket = false;
    };
    FPositions Raw{}, Rest{};
    std::vector<FDevice> Candidates;
    RedLineRadio::Axes Axis{};
    RedLineRadio::LastFlight Quick{};
    int32 Device = INDEX_NONE, Stage = -1, ControllerCount=0, ArmButton=0;
    bool bReady = false, bAmbiguous = false, bPersistent = false, bPocket = false;
    bool bLoaded=false, bRecovered=false;
    FString Hardware, Connection, Preferred, Status;
    FString Label() const;
    bool Poll(bool bRescan = true);
    bool NeedsCalibration() const {return Device!=INDEX_NONE && !bReady && Stage<0;}
    void BeginCalibration();
    void Capture();
    void Disconnect();
    void TestLink(bool bAttach);
    bool Save() const;
    bool Load();
    bool Valid() const;
    rl::Sticks Read() const;
    double ReportHz() const;
    bool Remember(int32 Frame,int32 Pad,int32 Rate,int32 Feel,int32 Power);
    bool Forget();
    bool NextController();
    bool HasPreset() const;
    bool ConfirmPreset();
    bool BindArm();
    bool Armed() const;
private:
    void Select(const FDevice& Candidate);
    bool Complete();
    FDevice Selected;
    FString Awaiting;
    uint32 Buttons=0;
    std::shared_ptr<FRedLineReportReader> Reports;
};
