#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGConveyorAttachmentHologram.h"
#include "TeleporterBeltHologram.generated.h"

class AFGBuildable;

UCLASS()
class STORAGETELEPORTERREDUX_API ATeleporterBeltHologram
    : public AFGConveyorAttachmentHologram
{
    GENERATED_BODY()

public:
    ATeleporterBeltHologram();

    virtual void BeginPlay() override;

    virtual void SetHologramLocationAndRotation(
        const FHitResult& HitResult
    ) override;

    virtual bool TrySnapToActor(
        const FHitResult& HitResult
    ) override;

    virtual float GetHologramHoverHeight() const override;

    virtual void ConfigureComponents(
        AFGBuildable* InBuildable
    ) const override;

protected:

    /*
        Higher number = teleporter sits LOWER on the belt.

        Start at 100 and adjust from there.
    */
    UPROPERTY(
        EditDefaultsOnly,
        Category = "Storage Teleporter|Belt Snap"
    )
    float BeltHeightOffset = 100.0f;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Storage Teleporter|Belt Snap"
    )
    float BeltYawOffset = -90.0f;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Storage Teleporter|Belt Snap"
    )
    float MinimumSplitDistance = 100.0f;
};