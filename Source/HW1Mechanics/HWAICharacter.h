#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HWAICharacter.generated.h"

class UMaterialInstanceDynamic;

UCLASS()
class HW1MECHANICS_API AHWAICharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHWAICharacter();
    void ApplyTorchDamage(float Seconds);
    float GetHealth() const { return Health; }
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;

    static constexpr float MaxHealth = 100.0f;
    static constexpr float DamagePerSecond = 25.0f;
    static constexpr float DissolveDuration = 1.4f;
    float Health = MaxHealth;
    float DissolveSeconds = 0.0f;
};
