#include "HWAICharacter.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HWAIController.h"
#include "BrainComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHWAICharacter::AHWAICharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    Movement->MaxWalkSpeed = 450.0f;
    // ABP_Unarmed enters locomotion when both speed and acceleration are nonzero.
    Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;

    AIControllerClass = AHWAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    if (MeshFinder.Succeeded())
    {
        GetMesh()->SetSkeletalMeshAsset(MeshFinder.Object);
        GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -97.0f));
        GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    }

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghost(TEXT("/Game/HW3/Materials/M_Ghost"));
    for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot)
    {
        GetMesh()->SetMaterial(Slot, Ghost.Object);
    }

    static ConstructorHelpers::FClassFinder<UAnimInstance> AnimFinder(
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
    if (AnimFinder.Succeeded())
    {
        GetMesh()->SetAnimInstanceClass(AnimFinder.Class);
    }
}

void AHWAICharacter::BeginPlay()
{
    Super::BeginPlay();
    GhostMaterial = GetMesh()->CreateDynamicMaterialInstance(0);
    if (GhostMaterial)
    {
        for (int32 Slot = 1; Slot < GetMesh()->GetNumMaterials(); ++Slot)
        {
            GetMesh()->SetMaterial(Slot, GhostMaterial);
        }
    }
}

void AHWAICharacter::ApplyTorchDamage(float Seconds)
{
    if (Health <= 0.0f) { return; }
    Health = FMath::Max(0.0f, Health - DamagePerSecond * Seconds);
    if (GhostMaterial)
    {
        GhostMaterial->SetScalarParameterValue(TEXT("Damage"), 1.0f - Health / MaxHealth);
    }
    if (Health <= 0.0f)
    {
        if (AAIController* AI = Cast<AAIController>(GetController()))
        {
            AI->StopMovement();
            if (UBrainComponent* Brain = AI->GetBrainComponent())
            {
                Brain->StopLogic(TEXT("Banished by torch"));
            }
        }
        GetCharacterMovement()->DisableMovement();
        SetActorEnableCollision(false);
    }
}

void AHWAICharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Health > 0.0f) { return; }
    DissolveSeconds += DeltaSeconds;
    if (GhostMaterial)
    {
        GhostMaterial->SetScalarParameterValue(TEXT("Dissolve"), DissolveSeconds / DissolveDuration);
    }
    if (DissolveSeconds >= DissolveDuration) { Destroy(); }
}
