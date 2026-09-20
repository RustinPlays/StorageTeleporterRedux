#include "TeleporterBeltHologram.h"

#include "Buildables/FGBuildableConveyorBelt.h"
#include "FGFactoryConnectionComponent.h"
#include "StorageTeleporterBuildable.h"


ATeleporterBeltHologram::ATeleporterBeltHologram()
{
    mBuildablePropertyNames.Empty();

    mBuildablePropertyNames.Add(
        FName(TEXT("In"))
    );

    mBuildablePropertyNames.Add(
        FName(TEXT("Out"))
    );
}


void ATeleporterBeltHologram::BeginPlay()
{
    Super::BeginPlay();

    /*
        Replace the standard conveyor attachment ports.

        Normal AFGConveyorAttachmentHologram expects
        Input1 / Output1.

        Our teleporter uses In / Out.
    */
    mBuildablePropertyNames.Empty();

    mBuildablePropertyNames.Add(
        FName(TEXT("In"))
    );

    mBuildablePropertyNames.Add(
        FName(TEXT("Out"))
    );

    /*
        Rebuild the hologram's connection list so only
        In and Out are considered conveyor connections.
    */
    mConnections.Empty();

    TArray<UFGFactoryConnectionComponent*> AllConnections;
    GetComponents<UFGFactoryConnectionComponent>(
        AllConnections
    );

    for (
        UFGFactoryConnectionComponent* Connection :
        AllConnections
    )
    {
        if (!Connection)
        {
            continue;
        }

        const FString Name =
            Connection->GetName();

        if (
            Name.Equals(TEXT("In")) ||
            Name.Equals(TEXT("Out"))
        )
        {
            mConnections.Add(
                Connection
            );
        }
    }
}

float ATeleporterBeltHologram::GetHologramHoverHeight() const
{
    /*
        Conveyor attachments normally hover above the floor.

        Our teleporter is a full-sized machine, so normal
        ground/foundation placement should sit directly on
        the surface.
    */
    return 0.0f;
}

void ATeleporterBeltHologram::SetHologramLocationAndRotation(
    const FHitResult& HitResult
)
{
    /*
        IMPORTANT:

        Do NOT use AFGConveyorAttachmentHologram's placement here.

        That parent class is designed around splitter/merger style
        conveyor attachments and was causing the teleporter to hover
        above foundations/ground.

        Instead use normal factory/building placement.

        If we later snap to a conveyor, TrySnapToActor() below will
        override this transform with the belt-specific transform.
    */
    AFGFactoryHologram::SetHologramLocationAndRotation(
        HitResult
    );
}


bool ATeleporterBeltHologram::TrySnapToActor(
    const FHitResult& HitResult
)
{
    /*
        If we're directly aiming anywhere on a conveyor belt,
        force that belt to become the snapped conveyor.

        This bypasses the normal conveyor-attachment restriction
        where only certain parts of the belt seem to register.
    */

    AFGBuildableConveyorBelt* Belt =
        Cast<AFGBuildableConveyorBelt>(
            HitResult.GetActor()
        );

    /*
        Extra fallback in case the hit came from a component
        whose owner is the conveyor.
    */
    if (!Belt && HitResult.GetComponent())
    {
        Belt =
            Cast<AFGBuildableConveyorBelt>(
                HitResult.GetComponent()->GetOwner()
            );
    }

    /*
        Not aiming at a belt.

        Let Satisfactory do its normal snapping for everything else.
    */
    if (!Belt)
    {
        return Super::TrySnapToActor(
            HitResult
        );
    }

    /*
        We are definitely aiming at a conveyor.
    */
    mSnappedConveyor =
        Belt;

    mSnappedConnection =
        nullptr;

    /*
        Find the closest point along the entire belt spline.
    */
    const float Offset =
        Belt->FindOffsetClosestToLocation(
            HitResult.ImpactPoint
        );

    mSnappedConveyorOffset =
        Offset;

    FVector BeltLocation;
    FVector BeltDirection;

    Belt->GetLocationAndDirectionAtOffset(
        Offset,
        BeltLocation,
        BeltDirection
    );

    /*
        Follow the belt's horizontal direction,
        but keep the teleporter upright.
    */
    BeltDirection.Z = 0.0f;

    if (!BeltDirection.Normalize())
    {
        return true;
    }

    FRotator NewRotation =
        BeltDirection.Rotation();

    NewRotation.Pitch = 0.0f;
    NewRotation.Roll = 0.0f;

    NewRotation.Yaw +=
        BeltYawOffset;

    /*
        Keep the working belt height.
    */
    FVector NewLocation =
        BeltLocation;

    NewLocation.Z -=
        BeltHeightOffset;

    SetActorLocationAndRotation(
        NewLocation,
        NewRotation
    );

    return true;
}


void ATeleporterBeltHologram::ConfigureComponents(
    AFGBuildable* InBuildable
) const
{
    Super::ConfigureComponents(
        InBuildable
    );

    if (
        !mSnappedConveyor ||
        !InBuildable
    )
    {
        return;
    }

    AStorageTeleporterBuildable* Teleporter =
        Cast<AStorageTeleporterBuildable>(
            InBuildable
        );

    if (!Teleporter)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "[StorageTeleporterRedux] Buildable is not AStorageTeleporterBuildable."
            )
        );

        return;
    }

    AFGBuildableConveyorBelt* SnappedBelt =
        Cast<AFGBuildableConveyorBelt>(
            mSnappedConveyor
        );

    if (!SnappedBelt)
    {
        return;
    }

    /*
        These are the REAL external conveyor ports.

        Manual belt placement proved Satisfactory connects to:

            In
            Out

        not Input1 / Output1.
    */

    UFGFactoryConnectionComponent* TeleporterInput =
        nullptr;

    UFGFactoryConnectionComponent* TeleporterOutput =
        nullptr;

    TArray<UFGFactoryConnectionComponent*>
        TeleporterConnections;

    InBuildable
        ->GetComponents<UFGFactoryConnectionComponent>(
            TeleporterConnections
        );

    for (
        UFGFactoryConnectionComponent* Connection :
        TeleporterConnections
    )
    {
        if (!Connection)
        {
            continue;
        }

        const FString Name =
            Connection->GetName();

        if (Name.Equals(TEXT("In")))
        {
            TeleporterInput =
                Connection;
        }
        else if (Name.Equals(TEXT("Out")))
        {
            TeleporterOutput =
                Connection;
        }
    }

    if (
        !TeleporterInput ||
        !TeleporterOutput
    )
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "[StorageTeleporterRedux] Could not find In / Out connections."
            )
        );

        return;
    }

    /*
        Split in the centre / at the cursor.

        This is the version that already works.
    */
    const float SplitOffset =
        mSnappedConveyorOffset;

    if (
        SplitOffset <=
            MinimumSplitDistance ||
        SplitOffset >=
            SnappedBelt->GetLength() -
                MinimumSplitDistance
    )
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[StorageTeleporterRedux] Too close to conveyor end to split."
            )
        );

        return;
    }

    /*
        Preserve the original belt's customization.
    */
    auto BeltCustomizationData =
        SnappedBelt->Execute_GetCustomizationData(
            SnappedBelt
        );

    /*
        Split the original belt into two pieces.

        false = don't connect the two pieces together.
    */
    TArray<AFGBuildableConveyorBelt*> Belts =
        AFGBuildableConveyorBelt::Split(
            SnappedBelt,
            SplitOffset,
            false
        );

    if (
        Belts.Num() != 2 ||
        !Belts[0] ||
        !Belts[1]
    )
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "[StorageTeleporterRedux] Conveyor Split() failed."
            )
        );

        return;
    }

    /*
        Connect:

        upstream belt OUTPUT
                ↓
               In

               Out
                ↓
        downstream belt INPUT
    */

    for (
        AFGBuildableConveyorBelt* Belt :
        Belts
    )
    {
        if (!Belt)
        {
            continue;
        }

        UFGFactoryConnectionComponent*
            BeltConnections[2] =
        {
            Belt->GetConnection0(),
            Belt->GetConnection1()
        };

        for (
            UFGFactoryConnectionComponent* BeltConnection :
            BeltConnections
        )
        {
            if (
                !BeltConnection ||
                BeltConnection->IsConnected()
            )
            {
                continue;
            }

            /*
                Upstream belt OUTPUT -> In
            */
            if (
                BeltConnection->GetDirection() ==
                    EFactoryConnectionDirection::FCD_OUTPUT &&
                !TeleporterInput->IsConnected()
            )
            {
                BeltConnection->SetConnection(
                    TeleporterInput
                );

                UE_LOG(
                    LogTemp,
                    Warning,
                    TEXT(
                        "[StorageTeleporterRedux] Connected upstream belt -> In."
                    )
                );
            }

            /*
                Out -> downstream belt INPUT
            */
            else if (
                BeltConnection->GetDirection() ==
                    EFactoryConnectionDirection::FCD_INPUT &&
                !TeleporterOutput->IsConnected()
            )
            {
                TeleporterOutput->SetConnection(
                    BeltConnection
                );

                UE_LOG(
                    LogTemp,
                    Warning,
                    TEXT(
                        "[StorageTeleporterRedux] Connected Out -> downstream belt."
                    )
                );
            }
        }

        /*
            Restore belt paint/material.
        */
        if (
            BeltCustomizationData.IsInitialized()
        )
        {
            Belt->Execute_SetCustomizationData(
                Belt,
                BeltCustomizationData
            );
        }
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT(
            "[StorageTeleporterRedux] Belt insertion finished. In=%d Out=%d"
        ),
        TeleporterInput->IsConnected()
            ? 1
            : 0,
        TeleporterOutput->IsConnected()
            ? 1
            : 0
    );
}