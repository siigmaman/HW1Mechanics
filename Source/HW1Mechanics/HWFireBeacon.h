#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HWFireBeacon.generated.h"

class UCapsuleComponent;

UCLASS()
class HW1MECHANICS_API AHWFireBeacon : public AActor
{
    GENERATED_BODY()

public:
    AHWFireBeacon();
    bool Shelters(const FVector& Location) const;
    static const AHWFireBeacon* FindShelter(const AActor& Visitor);

private:
    UPROPERTY(VisibleAnywhere, Category = "Sanctuary")
    TObjectPtr<UCapsuleComponent> Sanctuary;
};
