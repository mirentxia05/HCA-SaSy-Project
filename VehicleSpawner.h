#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReplicatedVehicle.h"
#include "VehicleSpawner.generated.h"

UCLASS()
class HCA_PROTOTYPE_API AVehicleSpawner : public AActor
{
    GENERATED_BODY()

public:
    AVehicleSpawner();

    virtual void BeginPlay() override;

    // Clase de vehiculo (C++ o Blueprint hijo de AReplicatedVehicle) a instanciar
    UPROPERTY(EditAnywhere, Category = "HCA Test Config")
    TSubclassOf<AReplicatedVehicle> VehicleClassToSpawn;

    // Cantidad de actores replicados para la prueba de carga (ej. 1, 5, 10, 20)
    UPROPERTY(EditAnywhere, Category = "HCA Test Config")
    int32 NumberOfVehicles;

    // Separacion entre vehiculos al aparecer (en centimetros)
    UPROPERTY(EditAnywhere, Category = "HCA Test Config")
    float SpawnSpacingCm;

    // Si es true, los vehiculos aceleran automaticamente para generar trafico de red
    UPROPERTY(EditAnywhere, Category = "HCA Test Config")
    bool bAutoDriveTest;

    UFUNCTION(BlueprintCallable, Category = "HCA Test Config")
    void SpawnTestVehicles();

private:
    UPROPERTY()
    TArray<AReplicatedVehicle*> SpawnedVehicles;
};