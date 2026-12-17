#pragma once
#include "CoreMinimal.h"
#include "FlightCore.h"

// A deliberately small joystick bridge. Calibration maps physical channels
// to Mode 2 pilot signs, independent of USB axis order or reversal.
struct FRotorRadio
{
    struct FAxis
    {
        int32 Index = INDEX_NONE;
        double Center = 0, Positive = 0, Negative = 0;
    };
    using FPositions = std::array<double,6>;
    struct FDevice
    {
        int32 Id = INDEX_NONE;
        FString Profile;
        FPositions Positions{};
    };
    FPositions Raw{}, Rest{};
    std::vector<FDevice> Candidates;
    FAxis Axis[4]{};
    int32 Device = INDEX_NONE;
    int32 Stage = -1;
    bool bReady = false, bAmbiguous = false;
    FString Hardware, Preferred, Status;
    FString Label() const;
    bool Poll(bool bRescan = true);
    void BeginCalibration();
    void Capture();
    void Disconnect();
    void Save() const;
    bool Load();
    bool Valid() const;
    rl::Sticks Read() const;
};
