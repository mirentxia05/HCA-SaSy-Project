#include "VehicleSpawner.h"
#include "Engine/World.h"

AVehicleSpawner::AVehicleSpawner()
{
    PrimaryActorTick.bCanEverTick = false;

    NumberOfVehicles = 5;
    SpawnSpacingCm = 600.0f; // 6 metros entre coches
    bAutoDriveTest = true;
}

void AVehicleSpawner::BeginPlay()
{
    Super::BeginPlay();

    // Solo el servidor Ubuntu (Authority) instancia los vehiculos
    if (HasAuthority())
    {
        SpawnTestVehicles();
    }
}

void AVehicleSpawner::SpawnTestVehicles()
{
    if (!HasAuthority() || !VehicleClassToSpawn || !GetWorld())
    {
        return;
    }

    FVector BaseLocation = GetActorLocation();
    FRotator BaseRotation = GetActorRotation();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    for (int32 i = 0; i < NumberOfVehicles; ++i)
    {
        // Coloca los coches en fila separados por SpawnSpacingCm
        FVector SpawnLoc = BaseLocation + (GetActorForwardVector() * (i * SpawnSpacingCm));
        AReplicatedVehicle* NewVehicle = GetWorld()->SpawnActor<AReplicatedVehicle>(VehicleClassToSpawn, SpawnLoc, BaseRotation, SpawnParams);

        if (NewVehicle)
        {
            if (bAutoDriveTest)
            {
                // Acelerador constante del 40% para generar cambios continuos de posicion
                NewVehicle->SetDrivingInputs(0.4f, 0.05f);
            }
            SpawnedVehicles.Add(NewVehicle);
        }
    }
}