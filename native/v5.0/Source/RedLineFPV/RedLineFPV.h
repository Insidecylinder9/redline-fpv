#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RedLineFPV.generated.h"

struct FRedLineFPVState;

UCLASS()
class ARedLineFPVMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARedLineFPVMode();
};

UCLASS()
class ARedLineFPVPilot : public APawn
{
    GENERATED_BODY()
public:
    ARedLineFPVPilot();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    const FRedLineFPVState* GetPilotState() const { return Pilot.Get(); }
private:
    TSharedPtr<FRedLineFPVState> Pilot;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> FlightSpeaker;
    UPROPERTY(Transient) TObjectPtr<class USoundWaveProcedural> FlightWave;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UCameraComponent> Camera;
};

UCLASS()
class ARedLineFPVHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
