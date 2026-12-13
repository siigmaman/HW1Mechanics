#include "HWCharacter.h"

#include "EnhancedInputComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HWAICharacter.h"
#include "HWFireBeacon.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "InputAction.h"

AHWCharacter::AHWCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    TorchGrip = CreateDefaultSubobject<USceneComponent>(TEXT("TorchGrip"));
    TorchGrip->SetupAttachment(GetRootComponent());
    TorchGrip->SetRelativeLocation(FVector(15, 35, 3));
    TorchGrip->SetAbsolute(false, true, false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ember(TEXT("/Game/HW3/Materials/M_Ember"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Action(TEXT("/Game/Input/Actions/IA_Torch"));
    TorchAction = Action.Object;

    UStaticMeshComponent* Shaft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchShaft"));
    Shaft->SetupAttachment(TorchGrip);
    Shaft->SetStaticMesh(Cylinder.Object);
    Shaft->SetRelativeLocation(FVector(0, 0, 9));
    Shaft->SetRelativeScale3D(FVector(0.055, 0.055, 0.44));
    Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shaft->SetCanEverAffectNavigation(false);

    TorchTip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchTip"));
    TorchTip->SetupAttachment(TorchGrip);
    TorchTip->SetStaticMesh(Sphere.Object);
    TorchTip->SetRelativeLocation(FVector(0, 0, 32));
    TorchTip->SetRelativeScale3D(FVector(0.12, 0.12, 0.21));
    TorchTip->SetMaterial(0, Ember.Object);
    TorchTip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TorchTip->SetCanEverAffectNavigation(false);
    TorchTip->SetCastShadow(false);

    TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
    TorchLight->SetupAttachment(TorchGrip);
    TorchLight->SetRelativeLocation(FVector(0, 0, 44));
    TorchLight->SetLightColor(FLinearColor(1.0f, 0.54f, 0.21f));
    TorchLight->SetIntensityUnits(ELightUnits::Lumens);
    TorchLight->SetSourceRadius(5.0f);
    TorchLight->SetVisibility(false);
}

void AHWCharacter::BeginPlay()
{
    Super::BeginPlay();

    TInlineComponentArray<USkeletalMeshComponent*> Meshes(this);
    for (USkeletalMeshComponent* Mesh : Meshes)
    {
        if (Mesh->GetSkeletalMeshAsset() && Mesh->DoesSocketExist(TEXT("hand_r")) && Mesh->IsVisible())
        {
            TorchGrip->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
            TorchGrip->SetWorldRotation(FRotator::ZeroRotator);
            break;
        }
    }

    EmberMaterial = TorchTip->CreateDynamicMaterialInstance(0);
    UpdateTorchLight();
    OnInteractionTriggered.AddDynamic(this, &AHWCharacter::RefuelAtBeacon);
    WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
    Stamina = MaxStamina;
    OnInteractionTriggered.AddDynamic(this, &AHWCharacter::RelayInteractionToBlueprint);
}

void AHWCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (TorchAction)
        {
            Input->BindAction(TorchAction, ETriggerEvent::Started, this, &AHWCharacter::ToggleTorch);
        }

        if (SprintAction)
        {
            Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AHWCharacter::StartSprint);
            Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHWCharacter::StopSprint);
            Input->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AHWCharacter::StopSprint);
        }

        if (InteractAction)
        {
            Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AHWCharacter::Interact);
        }
    }
}

void AHWCharacter::ToggleTorch()
{
    bTorchLit = !bTorchLit && Fuel > 0;
    UpdateTorchLight();
}

void AHWCharacter::UpdateTorchLight()
{
    const float Fraction = Fuel / FuelCapacity;
    TorchLight->SetVisibility(bTorchLit);
    TorchLight->SetIntensity(bTorchLit ? FMath::Lerp(180.0f, 1450.0f, Fraction) : 0.0f);
    TorchLight->SetAttenuationRadius(FMath::Lerp(300.0f, 650.0f, Fraction));
    if (EmberMaterial)
    {
        EmberMaterial->SetScalarParameterValue(TEXT("Glow"), bTorchLit ? 3.0f + 12.0f * Fraction : 0.04f);
    }
}

bool AHWCharacter::Illuminates(const AActor& Target) const
{
    const FVector Origin = TorchLight->GetComponentLocation();
    const FVector End = Target.GetActorLocation();
    if (!bTorchLit || FVector::DistSquared(Origin, End) > FMath::Square(TorchLight->AttenuationRadius))
    {
        return false;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TorchVisibility), false, this);
    Query.AddIgnoredActor(&Target);
    return !GetWorld()->LineTraceTestByChannel(Origin, End, ECC_Visibility, Query);
}

void AHWCharacter::RefuelAtBeacon()
{
    if (AHWFireBeacon::FindShelter(*this))
    {
        Fuel = FuelCapacity;
        UpdateTorchLight();
    }
}

void AHWCharacter::StartSprint()
{
    if (!bExhausted && Stamina > 0.0f)
    {
        SetSprinting(true);
    }
}

void AHWCharacter::StopSprint()
{
    SetSprinting(false);
}

void AHWCharacter::SetSprinting(bool bEnabled)
{
    bIsSprinting = bEnabled;
    GetCharacterMovement()->MaxWalkSpeed = bEnabled ? SprintSpeed : WalkSpeed;
}

void AHWCharacter::Interact()
{
    TryInteract();
}

bool AHWCharacter::IsWithinInteractionRange(const AActor* Target) const
{
    return IsValid(Target) && FVector::DistSquared(GetActorLocation(), Target->GetActorLocation())
        <= FMath::Square(InteractionRange);
}

bool AHWCharacter::CanInteract() const
{
    if (!GetWorld()) { return false; }
    if (AHWFireBeacon::FindShelter(*this)) { return true; }
    for (TActorIterator<AHWAICharacter> Enemy(GetWorld()); Enemy; ++Enemy)
    {
        if (IsWithinInteractionRange(*Enemy)) { return true; }
    }
    return false;
}

bool AHWCharacter::TryInteract()
{
    if (!CanInteract())
    {
        if (IsLocallyControlled() && GEngine)
        {
            GEngine->AddOnScreenDebugMessage(41233, 1.5f, FColor::Silver,
                FString::Printf(TEXT("Approach a fire or a ghost (ghost range: %.0f m)"), InteractionRange / 100.0f));
        }
        return false;
    }
    OnInteractionTriggered.Broadcast();
    return true;
}

void AHWCharacter::RelayInteractionToBlueprint()
{
    OnInteractionTriggeredInBlueprint();
}

void AHWCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bTorchLit)
    {
        Fuel = FMath::Max(0.0f, Fuel - DeltaSeconds);
        bTorchLit = Fuel > 0.0f;
        UpdateTorchLight();
    }

    if (bIsSprinting)
    {
        Stamina = FMath::Max(0.0f, Stamina - StaminaDrainPerSecond * DeltaSeconds);
        if (Stamina <= 0.0f)
        {
            bExhausted = true;
            SetSprinting(false);
        }
    }
    else
    {
        Stamina = FMath::Min(MaxStamina, Stamina + StaminaRecoveryPerSecond * DeltaSeconds);
        if (Stamina >= RecoveryThreshold)
        {
            bExhausted = false;
        }
    }

    if (IsLocallyControlled() && GEngine)
    {
        GEngine->AddOnScreenDebugMessage(41234, 0.0f, FColor::Orange,
            FString::Printf(TEXT("F - Torch %s | Fuel %.0f / %.0f s"), bTorchLit ? TEXT("ON") : TEXT("OFF"), Fuel, FuelCapacity));
        if (AHWFireBeacon::FindShelter(*this))
        {
            GEngine->AddOnScreenDebugMessage(41232, 0.0f, FColor::Green, TEXT("Sanctuary | E - Refuel torch"));
        }
        else if (CanInteract())
        {
            GEngine->AddOnScreenDebugMessage(41232, 0.0f, FColor::Green, TEXT("E - Scare AI"));
        }
        else
        {
            GEngine->RemoveOnScreenDebugMessage(41232);
        }
        GEngine->AddOnScreenDebugMessage(
            41231, 0.0f, FColor::Yellow,
            FString::Printf(TEXT("Stamina: %.0f / %.0f"), Stamina, MaxStamina));
    }
}
