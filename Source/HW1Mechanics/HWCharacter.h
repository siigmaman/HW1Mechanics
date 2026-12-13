#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HWCharacter.generated.h"

class UInputAction;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractionTriggered);

UCLASS()
class HW1MECHANICS_API AHWCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHWCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    bool TryInteract();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool CanInteract() const;

    UFUNCTION(BlueprintCallable, Category = "Torch")
    void ToggleTorch();

    bool Illuminates(const AActor& Target) const;
    float GetFuel() const { return Fuel; }
    bool IsTorchLit() const { return bTorchLit; }

    bool IsWithinInteractionRange(const AActor* Target) const;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionTriggered OnInteractionTriggered;

    UFUNCTION(BlueprintImplementableEvent, Category = "Interaction")
    void OnInteractionTriggeredInBlueprint();

    UPROPERTY(BlueprintReadOnly, Category = "Sprint")
    bool bIsSprinting = false;

    UPROPERTY(BlueprintReadOnly, Category = "Sprint")
    float Stamina = 100.0f;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0", Units = "cm"))
    float InteractionRange = 300.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint")
    float SprintSpeed = 900.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint")
    float MaxStamina = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint")
    float StaminaDrainPerSecond = 25.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint")
    float StaminaRecoveryPerSecond = 15.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint")
    float RecoveryThreshold = 25.0f;

private:
    UPROPERTY(VisibleAnywhere, Category = "Torch")
    TObjectPtr<USceneComponent> TorchGrip;

    UPROPERTY(VisibleAnywhere, Category = "Torch")
    TObjectPtr<UStaticMeshComponent> TorchTip;

    UPROPERTY(VisibleAnywhere, Category = "Torch")
    TObjectPtr<UPointLightComponent> TorchLight;

    UPROPERTY()
    TObjectPtr<UInputAction> TorchAction;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> EmberMaterial;

    static constexpr float FuelCapacity = 60.0f;
    float Fuel = FuelCapacity;
    bool bTorchLit = false;

    void UpdateTorchLight();

    UFUNCTION()
    void RefuelAtBeacon();

    float WalkSpeed = 0.0f;
    bool bExhausted = false;

    void StartSprint();
    void StopSprint();
    void Interact();
    void SetSprinting(bool bEnabled);

    UFUNCTION()
    void RelayInteractionToBlueprint();
};
