#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GridMaze.h"
#include "SignalMazeMode.generated.h"

class ACameraActor;
class UInstancedStaticMeshComponent;

UCLASS()
class ASignalMazeMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASignalMazeMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    enum class ERun { Ready, Running, Escaped, Timeout };
    GridMaze Maze;
    ERun State = ERun::Ready;
    int32 Sector = 0;
    float Seconds = 180.0f;
    FVector CellCenter(MazeCell Cell, float Z = 0.f) const;

private:
    void SetSector(int32 NewSector);
    void UpdateTokens();
    void AddTile(UInstancedStaticMeshComponent* Mesh, MazeCell Cell, float Z, FVector Scale);
    UInstancedStaticMeshComponent* NewMesh(const TCHAR* Label, FLinearColor Color);
    UPROPERTY() TObjectPtr<ACameraActor> BoardCamera;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Walls;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Floor;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Robot;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Markers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Closed;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ExitOpen;
    float MoveCooldown = 0.0f;
    float NextSectorDelay = 0.0f;
};

UCLASS()
class ASignalMazeHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
