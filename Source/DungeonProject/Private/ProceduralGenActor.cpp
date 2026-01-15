#include "ProceduralGenActor.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"

AProceduralGenActor::AProceduralGenActor()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    FloorInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FloorInstances"));
    FloorInstancedMesh->SetupAttachment(RootComponent);

    WallInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
    WallInstancedMesh->SetupAttachment(RootComponent);

    CeilingInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CeilingInstances"));
    CeilingInstancedMesh->SetupAttachment(RootComponent);
}

void AProceduralGenActor::GenerateDungeon()
{
    ClearAll();
    Grid.Init(ETileType::Empty, GridSizeX * GridSizeY);

    TArray<FIntPoint> RoomCenters;

    // 1. Создаем комнаты
    CreateRooms(RoomCenters);

    // 2. Создаем коридоры
    CreateCorridors(RoomCenters);

    // 3. Расставляем меши (пол, стены, потолок)
    SpawnGeometry();

    // 4. Перемещаем игрока в центр первой комнаты (если комнаты есть)
    if (RoomCenters.Num() > 0)
    {
        MovePlayerToStart(RoomCenters[0]);
    }
}

void AProceduralGenActor::ClearAll()
{
    Grid.Empty();
    FloorInstancedMesh->ClearInstances();
    WallInstancedMesh->ClearInstances();
    CeilingInstancedMesh->ClearInstances();
}

void AProceduralGenActor::CreateRooms(TArray<FIntPoint>& OutRoomCenters)
{
    for (int32 i = 0; i < RoomCount; i++)
    {
        int32 RoomW = FMath::RandRange(MinRoomSize, MaxRoomSize);
        int32 RoomH = FMath::RandRange(MinRoomSize, MaxRoomSize);

        int32 StartX = FMath::RandRange(1, GridSizeX - RoomW - 1);
        int32 StartY = FMath::RandRange(1, GridSizeY - RoomH - 1);

        for (int32 x = StartX; x < StartX + RoomW; x++)
        {
            for (int32 y = StartY; y < StartY + RoomH; y++)
            {
                Grid[GetIndex(x, y)] = ETileType::Floor;
            }
        }
        OutRoomCenters.Add(FIntPoint(StartX + RoomW / 2, StartY + RoomH / 2));
    }
}

void AProceduralGenActor::CreateCorridors(const TArray<FIntPoint>& RoomCenters)
{
    for (int32 i = 0; i < RoomCenters.Num() - 1; i++)
    {
        FIntPoint Start = RoomCenters[i];
        FIntPoint End = RoomCenters[i + 1];

        int32 DirX = (End.X > Start.X) ? 1 : -1;
        for (int32 x = Start.X; x != End.X; x += DirX)
        {
            Grid[GetIndex(x, Start.Y)] = ETileType::Floor;
        }

        int32 DirY = (End.Y > Start.Y) ? 1 : -1;
        for (int32 y = Start.Y; y != End.Y; y += DirY)
        {
            Grid[GetIndex(End.X, y)] = ETileType::Floor;
        }
    }
}

void AProceduralGenActor::SpawnGeometry()
{
    for (int32 x = 0; x < GridSizeX; x++)
    {
        for (int32 y = 0; y < GridSizeY; y++)
        {
            int32 Index = GetIndex(x, y);

            if (Grid[Index] == ETileType::Floor)
            {
                // -- ПОЛ --
                FTransform FloorTrans;
                FloorTrans.SetLocation(FVector(x * TileSize, y * TileSize, 0));
                FloorInstancedMesh->AddInstance(FloorTrans);

                // -- ПОТОЛОК (НОВОЕ) --
                FTransform CeilingTrans;
                CeilingTrans.SetLocation(FVector(x * TileSize, y * TileSize, WallHeight));
                // Поворачиваем потолок на 180 градусов, чтобы смотрел вниз
                CeilingTrans.SetRotation(FRotator(180, 0, 0).Quaternion());
                CeilingInstancedMesh->AddInstance(CeilingTrans);

                // -- СТЕНЫ --
                // Стена X+
                if (!IsInBounds(x + 1, y) || Grid[GetIndex(x + 1, y)] == ETileType::Empty)
                {
                    FTransform WallTrans;
                    WallTrans.SetLocation(FVector((x * TileSize) + (TileSize / 2), y * TileSize, 0));
                    WallTrans.SetRotation(FRotator(0, 0, 0).Quaternion());
                    WallInstancedMesh->AddInstance(WallTrans);
                }

                // Стена X-
                if (!IsInBounds(x - 1, y) || Grid[GetIndex(x - 1, y)] == ETileType::Empty)
                {
                    FTransform WallTrans;
                    WallTrans.SetLocation(FVector((x * TileSize) - (TileSize / 2), y * TileSize, 0));
                    WallTrans.SetRotation(FRotator(0, 180, 0).Quaternion());
                    WallInstancedMesh->AddInstance(WallTrans);
                }

                // Стена Y+
                if (!IsInBounds(x, y + 1) || Grid[GetIndex(x, y + 1)] == ETileType::Empty)
                {
                    FTransform WallTrans;
                    WallTrans.SetLocation(FVector(x * TileSize, (y * TileSize) + (TileSize / 2), 0));
                    WallTrans.SetRotation(FRotator(0, 90, 0).Quaternion());
                    WallInstancedMesh->AddInstance(WallTrans);
                }

                // Стена Y-
                if (!IsInBounds(x, y - 1) || Grid[GetIndex(x, y - 1)] == ETileType::Empty)
                {
                    FTransform WallTrans;
                    WallTrans.SetLocation(FVector(x * TileSize, (y * TileSize) - (TileSize / 2), 0));
                    WallTrans.SetRotation(FRotator(0, -90, 0).Quaternion());
                    WallInstancedMesh->AddInstance(WallTrans);
                }
            }
        }
    }
}

void AProceduralGenActor::MovePlayerToStart(FIntPoint StartLocation)
{
    // Получаем координаты в мире
    FVector WorldLocation = FVector(StartLocation.X * TileSize, StartLocation.Y * TileSize, 100.0f);

    // Ищем игрока в мире
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (PlayerPawn)
    {
        // Перемещаем его
        PlayerPawn->SetActorLocation(WorldLocation);
    }
}

int32 AProceduralGenActor::GetIndex(int32 X, int32 Y)
{
    return X + (Y * GridSizeX);
}

bool AProceduralGenActor::IsInBounds(int32 X, int32 Y)
{
    return X >= 0 && X < GridSizeX && Y >= 0 && Y < GridSizeY;
}