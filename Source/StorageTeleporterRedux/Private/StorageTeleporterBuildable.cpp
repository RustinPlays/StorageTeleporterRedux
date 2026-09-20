#include "StorageTeleporterBuildable.h"

#include "Buildables/FGBuildableConveyorBelt.h"
#include "FGFactoryConnectionComponent.h"


void AStorageTeleporterBuildable::Dismantle_Implementation()
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[StorageTeleporterRedux] Teleporter dismantle called.")
    );

    /*
        IMPORTANT:

        In / Out are the REAL external conveyor ports.

        Input1 / Output1 are internal inventory-backed connections
        used by the existing teleporter Blueprint logic.
    */

    UFGFactoryConnectionComponent* TeleporterInput = nullptr;
    UFGFactoryConnectionComponent* TeleporterOutput = nullptr;

    TArray<UFGFactoryConnectionComponent*> Connections;
    GetComponents<UFGFactoryConnectionComponent>(Connections);

    for (UFGFactoryConnectionComponent* Connection : Connections)
    {
        if (!Connection)
        {
            continue;
        }

        const FString Name =
            Connection->GetName();

        if (Name.Equals(TEXT("In")))
        {
            TeleporterInput = Connection;
        }
        else if (Name.Equals(TEXT("Out")))
        {
            TeleporterOutput = Connection;
        }
    }

    if (
        TeleporterInput &&
        TeleporterOutput &&
        TeleporterInput->GetConnection() &&
        TeleporterOutput->GetConnection()
    )
    {
        UFGFactoryConnectionComponent* InputBeltConnection =
            TeleporterInput->GetConnection();

        UFGFactoryConnectionComponent* OutputBeltConnection =
            TeleporterOutput->GetConnection();

        const FVector InputLocation =
            InputBeltConnection->GetConnectorLocation();

        const FVector OutputLocation =
            OutputBeltConnection->GetConnectorLocation();

        /*
            When inserted into an existing conveyor, the two split
            belt ends occupy the same original split position.
        */

        if (
            (InputLocation - OutputLocation)
                .IsNearlyZero(0.01f)
        )
        {
            AFGBuildableConveyorBelt* BeltA =
                Cast<AFGBuildableConveyorBelt>(
                    InputBeltConnection->GetOuterBuildable()
                );

            AFGBuildableConveyorBelt* BeltB =
                Cast<AFGBuildableConveyorBelt>(
                    OutputBeltConnection->GetOuterBuildable()
                );

            if (BeltA && BeltB)
            {
                auto BeltCustomizationData =
                    BeltA->Execute_GetCustomizationData(
                        BeltA
                    );

                /*
                    Disconnect the teleporter from both halves.
                */

                InputBeltConnection->ClearConnection();
                OutputBeltConnection->ClearConnection();

                /*
                    Restore belt-to-belt continuity.
                */

                InputBeltConnection->SetConnection(
                    OutputBeltConnection
                );

                /*
                    If both halves have the same speed, merge them
                    back into one conveyor.
                */

                if (
                    BeltA->GetSpeed() ==
                    BeltB->GetSpeed()
                )
                {
                    TArray<AFGBuildableConveyorBelt*>
                        BeltsToMerge;

                    BeltsToMerge.Add(BeltA);
                    BeltsToMerge.Add(BeltB);

                    AFGBuildableConveyorBelt* MergedBelt =
                        AFGBuildableConveyorBelt::Merge(
                            BeltsToMerge
                        );

                    if (MergedBelt)
                    {
                        if (
                            BeltCustomizationData
                                .IsInitialized()
                        )
                        {
                            MergedBelt
                                ->Execute_SetCustomizationData(
                                    MergedBelt,
                                    BeltCustomizationData
                                );
                        }

                        UE_LOG(
                            LogTemp,
                            Warning,
                            TEXT(
                                "[StorageTeleporterRedux] Conveyor restored and merged successfully."
                            )
                        );
                    }
                    else
                    {
                        UE_LOG(
                            LogTemp,
                            Error,
                            TEXT(
                                "[StorageTeleporterRedux] Conveyor Merge() failed."
                            )
                        );
                    }
                }
                else
                {
                    UE_LOG(
                        LogTemp,
                        Warning,
                        TEXT(
                            "[StorageTeleporterRedux] Belt speeds differed; conveyor ends reconnected without Merge()."
                        )
                    );
                }
            }
        }
    }

    Super::Dismantle_Implementation();
}