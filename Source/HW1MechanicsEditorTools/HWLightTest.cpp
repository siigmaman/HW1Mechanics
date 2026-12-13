#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Tests/AutomationEditorCommon.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "HWWaitForNavigation.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationSystem.h"
#include "../HW1Mechanics/HWAICharacter.h"
#include "../HW1Mechanics/HWAIController.h"
#include "../HW1Mechanics/HWCharacter.h"
#include "../HW1Mechanics/HWFireBeacon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHWLightTest, "HW3.Runtime.TorchAndSanctuary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
void Press(APlayerController* PC, const FKey& Key, EInputEvent Event)
{
    PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Released ? 0.f : 1.f));
}

void Place(AActor& Actor, const FVector& Position)
{
    Actor.SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
}

enum class EPhase { Start, Lit, Dark, Sanctuary, Burn, Dissolve, Empty, Refilled };

class FCheckTorch : public IAutomationLatentCommand
{
public:
    explicit FCheckTorch(FAutomationTestBase* InTest) : Test(InTest) {}

    virtual bool Update() override
    {
        if (FPlatformTime::Seconds() - Start > 120)
        {
            Test->AddError(FString::Printf(TEXT("Torch scenario timed out at phase %d"), int32(Phase)));
            return true;
        }
        UWorld* World = GEditor->PlayWorld;
        if (!World || World->GetTimeSeconds() < NextCheck) { return false; }
        APlayerController* PC = World->GetFirstPlayerController();
        AHWCharacter* Player = PC ? Cast<AHWCharacter>(PC->GetPawn()) : nullptr;
        if (!Player) { Test->AddError(TEXT("Player did not spawn")); return true; }
        UPointLightComponent* Light = Player->FindComponentByClass<UPointLightComponent>();
        if (!Light) { Test->AddError(TEXT("No player torch light")); return true; }

        AHWAICharacter* Ghost = Enemy.Get();
        if (Phase == EPhase::Start)
        {
            TActorIterator<AHWAICharacter> It(World);
            if (!It) { Test->AddError(TEXT("Missing HW2 ghost")); return true; }
            Ghost = *It;
            Enemy = Ghost;
            int32 Fires = 0;
            for (TActorIterator<AHWFireBeacon> Fire(World); Fire; ++Fire)
            {
                ++Fires;
                // Use the southern brazier on the open arena floor.
                if (Fire->GetActorLocation().Y < -1000) { Beacon = *Fire; }
            }
            Test->TestEqual(TEXT("Three braziers loaded from map"), Fires, 3);
            if (!Beacon.IsValid()) { Test->AddError(TEXT("Missing south brazier")); return true; }
        }
        AHWAIController* AI = Ghost ? Cast<AHWAIController>(Ghost->GetController()) : nullptr;
        UBlackboardComponent* BB = AI ? AI->GetBlackboardComponent() : nullptr;
        if (Phase <= EPhase::Burn && !BB) { Test->AddError(TEXT("Missing active AI")); return true; }
        UMaterialInstanceDynamic* Mat = Ghost ? Cast<UMaterialInstanceDynamic>(Ghost->GetMesh()->GetMaterial(0)) : nullptr;
        if (Phase <= EPhase::Dissolve && !Mat) { Test->AddError(TEXT("Missing ghost MID")); return true; }
        const float Now = World->GetTimeSeconds();
        switch (Phase)
        {
        case EPhase::Start:
        {
            UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
            FNavLocation Spot;
            if (!Nav || !Nav->ProjectPointToNavigation(FVector(0, 900, 90), Spot, FVector(80, 80, 200)))
            {
                return false;
            }
            Test->TestFalse(TEXT("Sanctuary has no walkable polygon at its centre"),
                Nav->ProjectPointToNavigation(Beacon->GetActorLocation(), Spot, FVector(20, 20, 150)));
            Test->TestFalse(TEXT("Torch starts off"), Player->IsTorchLit());
            Place(*Player, FVector(-320, 900, 98));
            Place(*Ghost, FVector(0, 900, 98));
            AI->StopMovement();
            AI->SetFocus(Player);
            Ghost->SetActorRotation((Player->GetActorLocation() - Ghost->GetActorLocation()).Rotation());
            Press(PC, EKeys::F, IE_Pressed);
            NextCheck = Now + 0.8f;
            Phase = EPhase::Lit;
            break;
        }
        case EPhase::Lit:
        {
            Press(PC, EKeys::F, IE_Released);
            Test->TestTrue(TEXT("Mapped F turns on point light"), Player->IsTorchLit() && Light->IsVisible());
            Test->TestTrue(TEXT("Lit torch consumes fuel"), Player->GetFuel() < 60 && Player->GetFuel() > 0);
            Test->TestTrue(TEXT("BT sees light"), BB->GetValueAsBool(TEXT("InTorchLight")));
            UBehaviorTreeComponent* Brain = Cast<UBehaviorTreeComponent>(AI->GetBrainComponent());
            const UBTNode* Active = Brain ? Brain->GetActiveNode() : nullptr;
            Test->TestTrue(TEXT("BT waits under light"), Active && Active->IsA<UBTTask_Wait>());
            Test->TestTrue(TEXT("Exposure reduces HP and changes the MID"),
                Ghost->GetHealth() < 100 && Mat->K2_GetScalarParameterValue(TEXT("Damage")) > 0);
            Ghost->SetActorRotation((Player->GetActorLocation() - Ghost->GetActorLocation()).Rotation());
            Player->ToggleTorch();
            SightDeadline = Now + 2.0f;
            NextCheck = Now + 0.45f;
            Phase = EPhase::Dark;
            break;
        }
        case EPhase::Dark:
        {
            if (BB->GetValueAsObject(TEXT("TargetActor")) != Player && Now < SightDeadline) { return false; }
            AI->ClearFocus(EAIFocusPriority::Gameplay);
            Test->TestFalse(TEXT("Light branch clears in darkness"), BB->GetValueAsBool(TEXT("InTorchLight")));
            Test->TestTrue(TEXT("Visible player becomes chase target"), BB->GetValueAsObject(TEXT("TargetActor")) == Player);
            Place(*Player, Beacon->GetActorLocation() + FVector(100, 0, 96));
            Place(*Ghost, Beacon->GetActorLocation() + FVector(550, 0, 96));
            Press(PC, EKeys::E, IE_Pressed);
            NextCheck = Now + 0.32f;
            Phase = EPhase::Sanctuary;
            break;
        }
        case EPhase::Sanctuary:
            Press(PC, EKeys::E, IE_Released);
            Test->TestEqual(TEXT("E refuels through interaction"), Player->GetFuel(), 60.f);
            Test->TestTrue(TEXT("BT retreats from sheltered player"), BB->GetValueAsBool(TEXT("IsFleeing")));
            Test->TestFalse(TEXT("Ghost stays outside sanctuary"), Beacon->Shelters(Ghost->GetActorLocation()));
            Place(*Player, FVector(-320, 900, 98));
            Place(*Ghost, FVector(0, 900, 98));
            Player->ToggleTorch();
            Phase = EPhase::Burn;
            break;
        case EPhase::Burn:
            if (Ghost->GetHealth() > 0) { return false; }
            Test->TestFalse(TEXT("Ghost stops colliding during dissolve"), Ghost->GetActorEnableCollision());
            NextCheck = Now + 0.5f;
            Phase = EPhase::Dissolve;
            break;
        case EPhase::Dissolve:
            Test->TestTrue(TEXT("Noise cutoff advances before destruction"),
                Mat->K2_GetScalarParameterValue(TEXT("Dissolve")) > 0.1f);
            Test->TestTrue(TEXT("Radius and intensity fade with fuel"),
                Light->AttenuationRadius < 645 && Light->Intensity < 1440);
            World->GetWorldSettings()->SetTimeDilation(8.f);
            Phase = EPhase::Empty;
            break;
        case EPhase::Empty:
            if (Player->GetFuel() > 0.f) { return false; }
            World->GetWorldSettings()->SetTimeDilation(1.f);
            Test->TestFalse(TEXT("Dissolved ghost removed from the world"), Enemy.IsValid());
            Test->TestFalse(TEXT("Empty torch goes dark"), Light->IsVisible());
            Player->ToggleTorch();
            Test->TestFalse(TEXT("Empty torch cannot ignite"), Player->IsTorchLit());
            Place(*Player, Beacon->GetActorLocation() + FVector(100, 0, 96));
            Press(PC, EKeys::E, IE_Pressed);
            NextCheck = Now + 0.2f;
            Phase = EPhase::Refilled;
            break;
        case EPhase::Refilled:
            Press(PC, EKeys::E, IE_Released);
            Test->TestEqual(TEXT("Empty torch refills at fire"), Player->GetFuel(), 60.f);
            Player->ToggleTorch();
            Test->TestTrue(TEXT("Refilled torch lights again"), Light->IsVisible());
            return true;
        }
        return false;
    }

private:
    FAutomationTestBase* Test;
    double Start = FPlatformTime::Seconds();
    EPhase Phase = EPhase::Start;
    float NextCheck = 2.0f;
    float SightDeadline = 0.0f;
    TWeakObjectPtr<AHWAICharacter> Enemy;
    TWeakObjectPtr<AHWFireBeacon> Beacon;
};
}

bool FHWLightTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson")));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FHWWaitForNavigation>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FCheckTorch>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
