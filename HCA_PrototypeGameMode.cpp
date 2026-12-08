// Copyright Epic Games, Inc. All Rights Reserved.

#include "HCA_PrototypeGameMode.h"
#include "HCA_PrototypePawn.h"
#include "ReplicatedVehicle.h"
#include "ReplicatedVehicle.h"
#include "HCA_PrototypeHud.h"

AHCA_PrototypeGameMode::AHCA_PrototypeGameMode()
{
	DefaultPawnClass = AReplicatedVehicle::StaticClass();
	HUDClass = AHCA_PrototypeHud::StaticClass();
}
