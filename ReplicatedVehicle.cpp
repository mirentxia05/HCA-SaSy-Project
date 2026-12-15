#include "ReplicatedVehicle.h"
#include "Net/UnrealNetwork.h"
#include "WheeledVehicleMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"

static FVector GLastClientLocation = FVector::ZeroVector;
static float GMeasuredClientSpeedKmh = 0.0f;

AReplicatedVehicle::AReplicatedVehicle()
{
    PrimaryActorTick.bCanEverTick = true;

    // Obligatorio para que Unreal replique el actor y su fisica por red
    bReplicates = true;
    SetReplicateMovement(true);

    ServerSendTime = 0.0;
    ServerAuthoritativeLocation = FVector::ZeroVector;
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
        GLastClientLocation = GetActorLocation();
        GMeasuredClientSpeedKmh = 0.0f;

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
    else if (DeltaTime > 0.0f)
    {
        // En el cliente medimos el desplazamiento real en cada frame (adelante o marcha atras)
        FVector CurrentLoc = GetActorLocation();
        float DistCm = FVector::Dist(CurrentLoc, GLastClientLocation);
        GMeasuredClientSpeedKmh = (DistCm / DeltaTime) * 0.036f;
        GLastClientLocation = CurrentLoc;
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

    FString Line = FString::Printf(TEXT("%d,%.6f,%.6f,%.3f,%.2f,%.1f,%d,%.2f\n"),
        PacketCounter, SendTime, ReceiveTime, LatencyMs, PosErrorCm, CurrentFPS, PacketSizeBytes, GMeasuredClientSpeedKmh);

    FFileHelper::SaveStringToFile(Line, *CsvFilePath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
}
