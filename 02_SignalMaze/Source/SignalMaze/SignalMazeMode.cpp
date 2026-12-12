#include "SignalMazeMode.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"

ASignalMazeMode::ASignalMazeMode()
{
    PrimaryActorTick.bCanEverTick = true;
    HUDClass = ASignalMazeHUD::StaticClass();
    DefaultPawnClass = nullptr;

    auto* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Board"));
    SetRootComponent(Root);
}

UInstancedStaticMeshComponent* ASignalMazeMode::NewMesh(
    const TCHAR* Label, FLinearColor Color)
{
    auto* Mesh = NewObject<UInstancedStaticMeshComponent>(
        this, FName(Label));

    AddInstanceComponent(Mesh);
    Mesh->SetupAttachment(GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);

    Mesh->SetStaticMesh(
        LoadObject<UStaticMesh>(
            nullptr,
            TEXT("/Engine/BasicShapes/Cube.Cube")));

    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    auto* Material = LoadObject<UMaterialInterface>(
        nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    if (Material)
    {
        auto* Tint = UMaterialInstanceDynamic::Create(Material, Mesh);
        Tint->SetVectorParameterValue(TEXT("Color"), Color);
        Mesh->SetMaterial(0, Tint);
    }

    Mesh->RegisterComponent();
    return Mesh;
}

void ASignalMazeMode::BeginPlay()
{
    Super::BeginPlay();

    // Разрешаем отображение игровых объектов
    SetActorHiddenInGame(false);

    BoardCamera = GetWorld()->SpawnActor<ACameraActor>(
        FVector(0, 0, 3500),
        FRotator(-90, -90, 0));

    if (BoardCamera)
    {
        auto* Camera = BoardCamera->GetCameraComponent();

        Camera->SetProjectionMode(
            ECameraProjectionMode::Orthographic);

        Camera->SetConstraintAspectRatio(true);
        Camera->SetAspectRatio(16.0f / 10.0f);
    }

    auto* Light = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector::ZeroVector,
        FRotator(-61, -32, 0));

    if (Light)
    {
        Light->GetLightComponent()->SetMobility(
            EComponentMobility::Movable);

        Light->GetLightComponent()->SetIntensity(4.0f);
    }

    Floor = NewMesh(
        TEXT("Floor"),
        FLinearColor(0.055f, 0.105f, 0.13f));

    Walls = NewMesh(
        TEXT("Walls"),
        FLinearColor(0.16f, 0.34f, 0.47f));

    Robot = NewMesh(
        TEXT("Robot"),
        FLinearColor(0.12f, 0.73f, 0.95f));

    Markers = NewMesh(
        TEXT("Beacons"),
        FLinearColor(1.0f, 0.62f, 0.08f));

    Closed = NewMesh(
        TEXT("LockedGate"),
        FLinearColor(0.84f, 0.13f, 0.13f));

    ExitOpen = NewMesh(
        TEXT("OpenGate"),
        FLinearColor(0.14f, 0.88f, 0.45f));

    SetSector(0);
}

FVector ASignalMazeMode::CellCenter(MazeCell Cell, float Z) const
{
    return FVector(
        (Cell.X - (Maze.Width - 1) * 0.5) * 100.0,
        (Cell.Y - (Maze.Height - 1) * 0.5) * 100.0,
        Z);
}

void ASignalMazeMode::AddTile(
    UInstancedStaticMeshComponent* Mesh,
    MazeCell Cell,
    float Z,
    FVector Scale)
{
    Mesh->AddInstance(
        FTransform(FQuat::Identity, CellCenter(Cell, Z), Scale));
}

void ASignalMazeMode::SetSector(int32 NewSector)
{
    Sector = NewSector;
    NextSectorDelay = 0.0f;

    Maze.Generate(Sector);

    Walls->ClearInstances();
    Floor->ClearInstances();

    AddTile(
        Floor,
        { Maze.Width / 2, Maze.Height / 2 },
        -14,
        FVector(Maze.Width, Maze.Height, 0.22));

    for (int Y = 0; Y < Maze.Height; ++Y)
    {
        for (int X = 0; X < Maze.Width; ++X)
        {
            if (!Maze.Walkable({ X, Y }))
            {
                AddTile(
                    Walls,
                    { X, Y },
                    24,
                    FVector(0.96, 0.96, 0.54));
            }
        }
    }

    if (BoardCamera)
    {
        BoardCamera->GetCameraComponent()->SetOrthoWidth(
            (Maze.Height + 4) * 160.0f);
    }

    UpdateTokens();
}

void ASignalMazeMode::UpdateTokens()
{
    Robot->ClearInstances();
    Markers->ClearInstances();
    Closed->ClearInstances();
    ExitOpen->ClearInstances();

    AddTile(
        Robot,
        Maze.Player,
        20,
        FVector(0.55, 0.55, 0.40));

    for (const MazeCell Cell : Maze.Beacons)
    {
        AddTile(
            Markers,
            Cell,
            17,
            FVector(0.30, 0.30, 0.34));
    }

    AddTile(
        Maze.Beacons.empty() ? ExitOpen.Get() : Closed.Get(),
        Maze.Exit,
        7,
        FVector(0.72, 0.72, 0.14));
}

void ASignalMazeMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    APlayerController* PC =
        GetWorld()->GetFirstPlayerController();

    if (!PC)
        return;

    if (BoardCamera && PC->GetViewTarget() != BoardCamera.Get())
    {
        PC->SetViewTarget(BoardCamera.Get());
    }

    if (PC->WasInputKeyJustPressed(EKeys::R) ||
        (State != ERun::Running &&
            PC->WasInputKeyJustPressed(EKeys::Enter)))
    {
        State = ERun::Running;
        Seconds = 180.0f;
        MoveCooldown = 0.0f;

        SetSector(0);
    }

    if (State != ERun::Running)
        return;

    Seconds = FMath::Max(0.0f, Seconds - DeltaSeconds);

    if (Seconds <= 0.0f)
    {
        State = ERun::Timeout;
        return;
    }

    if (NextSectorDelay > 0.0f)
    {
        NextSectorDelay -= DeltaSeconds;

        if (NextSectorDelay <= 0.0f)
            SetSector(Sector + 1);

        return;
    }

    MoveCooldown -= DeltaSeconds;

    if (MoveCooldown > 0.0f)
        return;

    const auto Held = [PC](const FKey& First, const FKey& Second)
        {
            return PC->IsInputKeyDown(First) ||
                PC->IsInputKeyDown(Second);
        };

    MazeCell Dir{ 0, 0 };

    if (Held(EKeys::W, EKeys::Up))
        Dir = { 0, -1 };
    else if (Held(EKeys::S, EKeys::Down))
        Dir = { 0, 1 };
    else if (Held(EKeys::A, EKeys::Left))
        Dir = { -1, 0 };
    else if (Held(EKeys::D, EKeys::Right))
        Dir = { 1, 0 };
    else
        return;

    MoveCooldown = 0.115f;

    if (!Maze.Step(Dir))
        return;

    UpdateTokens();

    if (Maze.Complete())
    {
        if (Sector == 2)
            State = ERun::Escaped;
        else
            NextSectorDelay = 0.7f;
    }
}

void ASignalMazeHUD::DrawHUD()
{
    Super::DrawHUD();

    const auto* Mode =
        GetWorld()->GetAuthGameMode<ASignalMazeMode>();

    if (!Canvas || !Mode || !GEngine)
        return;

    const float Width = Canvas->ClipX;
    const float Height = Canvas->ClipY;

    if (Width < 1.f || Height < 1.f)
        return;

    const FLinearColor Ink(0.90f, 0.98f, 1.0f);
    const FLinearColor Muted(0.57f, 0.76f, 0.84f);
    const FLinearColor Panel(0.022f, 0.041f, 0.064f, 0.94f);

    const float TextScale =
        FMath::Clamp(Width / 1150.0f, 0.65f, 1.25f);

    // Метки различаются и формой. Размер в пикселях зависит от масштаба камеры.
    const FVector Start = Project(Mode->CellCenter({0, 0}));
    const float Tile = FVector::Dist2D(Start, Project(Mode->CellCenter({1, 0})));
    if (Tile > 1.f)
    {
        const auto Square = [this, Tile](FVector Center, float Size, FLinearColor Color)
        {
            const float Side = Tile * Size;
            DrawRect(Color, Center.X - Side / 2, Center.Y - Side / 2, Side, Side);
        };
        const FVector Gate = Project(Mode->CellCenter(Mode->Maze.Exit));
        const FLinearColor GateColor = Mode->Maze.Beacons.empty()
            ? FLinearColor(0.10f, 0.95f, 0.38f) : FLinearColor(1.f, 0.09f, 0.06f);
        Square(Gate, 0.92f, Panel);
        Square(Gate, 0.82f, GateColor);
        Square(Gate, 0.64f, Panel);
        const FLinearColor Amber(1.f, 0.62f, 0.06f);
        for (const MazeCell Beacon : Mode->Maze.Beacons)
        {
            const FVector P = Project(Mode->CellCenter(Beacon));
            const float Radius = Tile * 0.23f;
            DrawLine(P.X, P.Y - Radius, P.X + Radius, P.Y, Amber, Tile * 0.13f);
            DrawLine(P.X + Radius, P.Y, P.X, P.Y + Radius, Amber, Tile * 0.13f);
            DrawLine(P.X, P.Y + Radius, P.X - Radius, P.Y, Amber, Tile * 0.13f);
            DrawLine(P.X - Radius, P.Y, P.X, P.Y - Radius, Amber, Tile * 0.13f);
        }
        const FVector Player = Project(Mode->CellCenter(Mode->Maze.Player));
        Square(Player, 0.61f, Panel);
        Square(Player, 0.49f, FLinearColor(0.05f, 0.78f, 1.f));
    }

    // Верхняя информационная панель
    DrawRect(
        Panel, 0, 0, Width, 72 * TextScale);

    DrawText(
        TEXT("СИГНАЛЬНЫЙ ЛАБИРИНТ"),
        Ink,
        18,
        8,
        GEngine->GetLargeFont(),
        TextScale);

    const int32 Left = FMath::CeilToInt(Mode->Seconds);

    DrawText(
        FString::Printf(
            TEXT("Сектор %d/3     Маяки %d/%d     %02d:%02d"),
            Mode->Sector + 1,
            Mode->Maze.InitialBeacons -
            static_cast<int32>(Mode->Maze.Beacons.size()),
            Mode->Maze.InitialBeacons,
            Left / 60,
            Left % 60),
        Muted,
        18,
        42 * TextScale,
        GEngine->GetMediumFont(),
        TextScale);

    // Нижняя панель управления
    DrawRect(
        Panel,
        0,
        Height - 38 * TextScale,
        Width,
        38 * TextScale);

    DrawText(
        TEXT("WASD / стрелки: ход    R: заново    Голубой: робот    Янтарный: маяк    Зелёный: выход"),
        Ink,
        18,
        Height - 29 * TextScale,
        GEngine->GetSmallFont(),
        TextScale);

    if (Mode->State == ASignalMazeMode::ERun::Running)
        return;

    FString Heading;

    switch (Mode->State)
    {
    case ASignalMazeMode::ERun::Ready:
        Heading = TEXT("Соберите все маяки и найдите выход");
        break;

    case ASignalMazeMode::ERun::Escaped:
        Heading = TEXT("Победа! Все три сектора пройдены");
        break;

    default:
        Heading = TEXT("Время вышло!");
        break;
    }

    DrawRect(
        Panel,
        0,
        Height * 0.42f,
        Width,
        102 * TextScale);

    DrawText(
        Heading,
        Ink,
        18,
        Height * 0.42f + 12 * TextScale,
        GEngine->GetLargeFont(),
        TextScale);

    DrawText(
        TEXT("Нажмите Enter для начала новой игры"),
        Muted,
        18,
        Height * 0.42f + 58 * TextScale,
        GEngine->GetMediumFont(),
        TextScale);
}
