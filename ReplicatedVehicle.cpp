#include "ReplicatedVehicle.h"
#include "Net/UnrealNetwork.h"
#include "WheeledVehicleMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"

AReplicatedVehicle::AReplicatedVehicle()
{
    PrimaryActorTick.bCanEverTick = true;

    // Obligatorio para que Unreal replique el actor y su fisica por red
    bReplicates = true;
    SetReplicateMovement(true);

    ServerSendTime = 0.0;
    ServerAuthoritativeLocation = FVector::ZeroVector;
    // Conduccion automatica en circulo para tener movimiento continuo en las pruebas
    ReplicatedThrottle = 0.6f;
    ReplicatedSteering = 0.35f;
    PacketCounter = 0;
}

void AReplicatedVehicle::BeginPlay()
{
    Super::BeginPlay();

    // Solo el Cliente (!HasAuthority()) crea y escribe el archivo CSV
    if (!HasAuthority())
    {
        FString TimestampStr = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        FString Dir = FPaths::ProjectSavedDir() + TEXT("Telemetry_CSV/");
        IFileManager::Get().MakeDirectory(*Dir, true);
        CsvFilePath = Dir + TEXT("Telemetry_") + GetName() + TEXT("_") + TimestampStr + TEXT(".csv");

        FString Header = TEXT("PacketID,ServerSendTime_s,ClientReceiveTime_s,Latency_ms,PositionError_cm,ClientFPS,PacketSize_Bytes,VehicleSpeed_kmh\n");
        FFileHelper::SaveStringToFile(Header, *CsvFilePath);
    }
}

void AReplicatedVehicle::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // En el servidor (HasAuthority()), aplicamos el acelerador DESPUES de Super::Tick
    // para que no lo pise el input vacio del teclado del Pawn padre
    if (HasAuthority())
    {
        if (UWheeledVehicleMovementComponent* MoveComp = GetVehicleMovementComponent())
        {
            MoveComp->SetHandbrakeInput(false);
            MoveComp->SetThrottleInput(ReplicatedThrottle);
            MoveComp->SetSteeringInput(ReplicatedSteering);
        }

        ServerSendTime = GetUtcTimeSeconds();
        ServerAuthoritativeLocation = GetActorLocation();
    }
}

void AReplicatedVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Registra las propiedades que Unreal debe enviar en cada paquete UDP
    DOREPLIFETIME(AReplicatedVehicle, ServerSendTime);
    DOREPLIFETIME(AReplicatedVehicle, ServerAuthoritativeLocation);
    DOREPLIFETIME(AReplicatedVehicle, ReplicatedThrottle);
    DOREPLIFETIME(AReplicatedVehicle, ReplicatedSteering);
}

void AReplicatedVehicle::SetDrivingInputs(float Throttle, float Steering)
{
    if (HasAuthority())
    {
        ReplicatedThrottle = Throttle;
        ReplicatedSteering = Steering;
    }
}

void AReplicatedVehicle::OnRep_ServerSendTime()
{
    // 1. Capturamos el instante exacto de llegada en el cliente
    double ClientReceiveTime = GetUtcTimeSeconds();
    PacketCounter++;

    // 2. Calculamos latencia unidireccional en milisegundos
    double LatencyMs = (ClientReceiveTime - ServerSendTime) * 1000.0;

    // 3. Calculamos error de posicion (distancia 3D en cm entre copia local y servidor)
    float PosErrorCm = FVector::Dist(GetActorLocation(), ServerAuthoritativeLocation);

    // 4. Calculamos FPS actuales del renderizado en el cliente
    float CurrentFPS = (GetWorld() && GetWorld()->GetDeltaSeconds() > 0.0f)
                       ? (1.0f / GetWorld()->GetDeltaSeconds())
                       : 0.0f;

    // 5. Guardamos la muestra en el CSV
    AppendTelemetryToCSV(ServerSendTime, ClientReceiveTime, LatencyMs, PosErrorCm, CurrentFPS);
}

double AReplicatedVehicle::GetUtcTimeSeconds() const
{
    // 1 tick de FDateTime equivale a 100 nanosegundos (10^7 ticks = 1 segundo)
    return static_cast<double>(FDateTime::UtcNow().GetTicks()) / 10000000.0;
}

void AReplicatedVehicle::AppendTelemetryToCSV(double SendTime, double ReceiveTime, double LatencyMs, float PosErrorCm, float CurrentFPS)
{
    int32 PacketSizeBytes = sizeof(ServerSendTime) + sizeof(ServerAuthoritativeLocation) +
                            sizeof(ReplicatedThrottle) + sizeof(ReplicatedSteering) + sizeof(FRepMovement);

    // Calcular velocidad real en km/h a partir del desplazamiento entre paquetes del servidor
    static FVector PrevServerPos = FVector::ZeroVector;
    static double PrevServerTime = 0.0;
    float VehicleSpeedKmh = 0.0f;

    if (PrevServerTime > 0.0 && SendTime > PrevServerTime)
    {
        double DeltaT = SendTime - PrevServerTime;
        float DistCm = FVector::Dist(ServerAuthoritativeLocation, PrevServerPos);
        VehicleSpeedKmh = (DistCm / static_cast<float>(DeltaT)) * 0.036f;
    }
    else if (GetVelocity().Size() > 0.0f)
    {
        VehicleSpeedKmh = GetVelocity().Size() * 0.036f;
    }

    PrevServerPos = ServerAuthoritativeLocation;
    PrevServerTime = SendTime;

    FString Line = FString::Printf(TEXT("%d,%.6f,%.6f,%.3f,%.2f,%.1f,%d,%.2f\n"),
        PacketCounter, SendTime, ReceiveTime, LatencyMs, PosErrorCm, CurrentFPS, PacketSizeBytes, VehicleSpeedKmh);

    FFileHelper::SaveStringToFile(Line, *CsvFilePath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
}
