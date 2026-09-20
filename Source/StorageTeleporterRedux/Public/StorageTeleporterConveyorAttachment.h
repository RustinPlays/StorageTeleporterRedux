#pragma once

#include "CoreMinimal.h"
#include "Buildables/FGBuildableConveyorAttachment.h"
#include "StorageTeleporterConveyorAttachment.generated.h"

UCLASS(Blueprintable)
class STORAGETELEPORTERREDUX_API AStorageTeleporterConveyorAttachment
    : public AFGBuildableConveyorAttachment
{
    GENERATED_BODY()

public:
    AStorageTeleporterConveyorAttachment();
};