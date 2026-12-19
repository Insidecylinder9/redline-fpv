#pragma once
#include "CoreMinimal.h"
#include "FlightCore.h"
#include "RadioCalibration.h"

// Only a completed mapping for a uniquely identified transmitter is reusable.
struct FRotorRadio
{
    using FAxis = RedLineRadio::Axis;
    using FPositions = RedLineRadio::Positions;
    struct FDevice
    {
        int32 Id = INDEX_NONE;
        FString Profile, Connection;
        FPositions Positions{};
        bool bPersistent = false, bPocket = false;
    };
    FPositions Raw{}, Rest{};
    std::vector<FDevice> Candidates;
    RedLineRadio::Axes Axis{};
    int32 Device = INDEX_NONE;
    int32 Stage = -1;
    bool bReady = false, bAmbiguous = false, bPersistent = false, bPocket = false;
    FString Hardware, Connection, Preferred, Status;
    FString Label() const;
    bool Poll(bool bRescan = true);
    bool NeedsCalibration() const {return Device!=INDEX_NONE && !bReady && Stage<0;}
    void BeginCalibration();
    void Capture();
    void Disconnect();
    bool Save() const;
    bool Load();
    bool Valid() const;
    rl::Sticks Read() const;
private:
    void Select(const FDevice& Candidate);
};
