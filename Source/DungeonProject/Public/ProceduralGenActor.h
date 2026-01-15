#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralGenActor.generated.h"

enum class ETileType
{
    Empty,
    Floor,
    Wall
};

UCLASS()
class DUNGEONPROJECT_API AProceduralGenActor : public AActor
{
    GENERATED_BODY()

public:
    AProceduralGenActor();

    UFUNCTION(CallInEditor, Category = "Generator")
    void GenerateDungeon();

protected:
    // --- Настройки размеров ---
    UPROPERTY(EditAnywhere, Category = "Settings")
    int32 GridSizeX = 30;

    UPROPERTY(EditAnywhere, Category = "Settings")
    int32 GridSizeY = 30;

    UPROPERTY(EditAnywhere, Category = "Settings")
    float TileSize = 400.0f; // Размер одной плитки

    UPROPERTY(EditAnywhere, Category = "Settings")
    float WallHeight = 400.0f; // Высота потолка

    // --- Настройки комнат ---
    UPROPERTY(EditAnywhere, Category = "Settings")
    int32 RoomCount = 10;

    UPROPERTY(EditAnywhere, Category = "Settings")
    int32 MinRoomSize = 4;

    UPROPERTY(EditAnywhere, Category = "Settings")
    int32 MaxRoomSize = 8;

    // --- Визуальные компоненты ---
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
    UInstancedStaticMeshComponent* FloorInstancedMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
    UInstancedStaticMeshComponent* WallInstancedMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
    UInstancedStaticMeshComponent* CeilingInstancedMesh;

private:
    TArray<ETileType> Grid;

    // Функции логики
    void ClearAll();
    void CreateRooms(TArray<FIntPoint>& OutRoomCenters);
    void CreateCorridors(const TArray<FIntPoint>& RoomCenters);
    void SpawnGeometry();
    void MovePlayerToStart(FIntPoint StartLocation);

    // Утилиты
    int32 GetIndex(int32 X, int32 Y);
    bool IsInBounds(int32 X, int32 Y);
};