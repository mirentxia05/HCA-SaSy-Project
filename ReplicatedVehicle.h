#pragma once

#include "CoreMinimal.h"
#include "HCA_PrototypePawn.h"
#include "ReplicatedVehicle.generated.h"

UCLASS()
class HCA_PROTOTYPE_API AReplicatedVehicle : public AHCA_PrototypePawn
{
    GENERATED_BODY()

public:
    AReplicatedVehicle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Permite aplicar controles (acelerador/giro) desde el servidor o spawner
    UFUNCTION(BlueprintCallable, Category = "Vehicle Control")
    void SetDrivingInputs(float Throttle, float Steering);

protected:
    // Timestamp UTC de envio desde el Host Ubuntu (dispara OnRep al llegar a Windows)
    UPROPERTY(ReplicatedUsing = OnRep_ServerSendTime)
    double ServerSendTime;

    // Coordenada real del vehiculo en Ubuntu para calcular el error de posicion
    UPROPERTY(Replicated)
    FVector ServerAuthoritativeLocation;

    // Variables de estado de conduccion replicadas
    UPROPERTY(Replicated)
    float ReplicatedThrottle;

    UPROPERTY(Replicated)
    float ReplicatedSteering;

    // Se ejecuta automaticamente en Windows cuando llega una actualizacion de red
    UFUNCTION()
    void OnRep_ServerSendTime();

private:
    FString CsvFilePath;
    int32 PacketCounter;

    // Devuelve el tiempo UTC actual en segundos (resolucion de 100 ns)
    double GetUtcTimeSeconds() const;

    // Escribe una fila de metricas en el archivo CSV del cliente
    void AppendTelemetryToCSV(double SendTime, double ReceiveTime, double LatencyMs, float PosErrorCm, float CurrentFPS);
};
