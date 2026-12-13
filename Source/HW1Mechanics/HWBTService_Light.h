#pragma once

#include "BehaviorTree/BTService.h"
#include "HWBTService_Light.generated.h"

UCLASS()
class HW1MECHANICS_API UHWBTService_Light : public UBTService
{
    GENERATED_BODY()

public:
    UHWBTService_Light();

protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
