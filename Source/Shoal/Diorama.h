// Контейнер объёмного окружения. Загружает локальные модели и перемещает их вокруг сетки.
#pragma once
#include "CoreMinimal.h"
#include "Scene.h"
#include "SteppeSwing.h"
#include "Diorama.generated.h"

/// Управляет временем жизни геометрии выбранного биома и преобразованиями её частей.
UCLASS()
class UShoalDiorama : public UObject
{
    GENERATED_BODY()
public:
    /// Загружает ресурсы при смене темы и обновляет их положение для текущей партии.
    void Update(AActor *owner, const Shoal::Scene &scene);

    /// Добавляет к общему буферу движущиеся фрагменты корпусов сработавших мин.
    void AppendShards(Shoal::Mesh &fx, const Shoal::Scene &scene) const;

private:
    FIntPoint LastFieldSize = FIntPoint::ZeroValue;
    TArray<int32> ShardFaces[8];
    struct Placement
    {
        FVector location;
        float yaw;
        uint32 motion;
    };
    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Objects;
    UPROPERTY()
    TArray<TObjectPtr<class UPointLightComponent>> Lanterns;
    TArray<Placement> Poses;
    Shoal::SteppeSwing Swing;
    Shoal::Mesh DetailedMine, CompactMine;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Alloy;
    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Mines;
    Shoal::Mesh Barrel, SmallBarrel;
    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Cargo;
    void ClearCargo();
    void UpdateCargo(AActor *owner, const Shoal::Scene &scene);
    void ClearMines();
    void UpdateMines(AActor *owner, const Shoal::Scene &scene);
    TOptional<Shoal::Biome> Theme;
    void Load(AActor *owner, Shoal::Biome biome);
};
