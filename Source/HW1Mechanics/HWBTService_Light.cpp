#include "HWBTService_Light.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "HWAIController.h"

UHWBTService_Light::UHWBTService_Light()
{
    NodeName = TEXT("Sense torch and sanctuaries");
    Interval = 0.1f;
    RandomDeviation = 0.0f;
    bNotifyTick = true;
}

void UHWBTService_Light::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
    if (AHWAIController* AI = Cast<AHWAIController>(OwnerComp.GetAIOwner()))
    {
        AI->SenseLight(DeltaSeconds);
    }
}
