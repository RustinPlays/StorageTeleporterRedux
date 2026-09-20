#pragma once

#include "CoreMinimal.h"
#include "Buildables/FGBuildableFactory.h"
#include "StorageTeleporterBuildable.generated.h"

UCLASS(Blueprintable)
class STORAGETELEPORTERREDUX_API AStorageTeleporterBuildable
    : public AFGBuildableFactory
{
    GENERATED_BODY()

public:
    virtual void Dismantle_Implementation() override;
};