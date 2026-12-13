#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HWEditorSetupLibrary.generated.h"

UCLASS()
class HW1MECHANICSEDITORTOOLS_API UHWEditorSetupLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "HW1 Setup")
    static bool AddInteractionPrint();

    UFUNCTION(BlueprintCallable, Category = "HW1 Setup")
    static bool AddSprintAnimation();

    UFUNCTION(BlueprintCallable, Category = "HW2 Setup")
    static bool SetupHW2Assets();

    UFUNCTION(BlueprintCallable, Category = "HW3 Setup")
    static bool BuildGhostTree();

    UFUNCTION(BlueprintCallable, Category = "HW2 Setup")
    static bool BuildHW2Navigation();
};
