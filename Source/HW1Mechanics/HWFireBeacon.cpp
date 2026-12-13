#include "HWFireBeacon.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "NavAreas/NavArea_Null.h"
#include "UObject/ConstructorHelpers.h"

AHWFireBeacon::AHWFireBeacon()
{
    Sanctuary = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Sanctuary"));
    SetRootComponent(Sanctuary);
    Sanctuary->SetMobility(EComponentMobility::Static);
    // Leave room for a ghost's capsule and for smoothing at corners of the NavMesh.
    Sanctuary->InitCapsuleSize(335.0f, 550.0f);
    Sanctuary->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sanctuary->SetGenerateOverlapEvents(false);
    Sanctuary->bDynamicObstacle = true;
    Sanctuary->SetAreaClassOverride(UNavArea_Null::StaticClass());
    Sanctuary->SetCanEverAffectNavigation(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ember(TEXT("/Game/HW3/Materials/M_Ember"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stone(
        TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02"));

    auto AddMesh = [this](FName Name, UStaticMesh* Mesh, UMaterialInterface* Material,
                          FVector Scale, float Height)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Sanctuary);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetStaticMesh(Mesh);
        Part->SetMaterial(0, Material);
        Part->SetRelativeScale3D(Scale);
        Part->SetRelativeLocation(FVector(0, 0, Height));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
    };
    AddMesh(TEXT("Foot"), Cylinder.Object, Stone.Object, FVector(0.65, 0.65, 0.16), 8);
    AddMesh(TEXT("Pillar"), Cylinder.Object, Stone.Object, FVector(0.31, 0.31, 0.63), 45);
    AddMesh(TEXT("Brazier"), Cylinder.Object, Stone.Object, FVector(0.75, 0.75, 0.15), 82);
    AddMesh(TEXT("Embers"), Sphere.Object, Ember.Object, FVector(0.53, 0.53, 0.17), 91);
    AddMesh(TEXT("Flame"), Sphere.Object, Ember.Object, FVector(0.20, 0.23, 0.44), 109);

    UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Firelight"));
    Light->SetupAttachment(Sanctuary);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation(FVector(0, 0, 142));
    Light->SetLightColor(FLinearColor(1.0f, 0.39f, 0.11f));
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(3200);
    Light->SetSourceRadius(15);
    Light->SetAttenuationRadius(600);
}

bool AHWFireBeacon::Shelters(const FVector& Location) const
{
    return FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(270.0f)
        && FMath::Abs(Location.Z - GetActorLocation().Z) <= 320.0;
}

const AHWFireBeacon* AHWFireBeacon::FindShelter(const AActor& Visitor)
{
    for (TActorIterator<AHWFireBeacon> It(Visitor.GetWorld()); It; ++It)
    {
        if (It->Shelters(Visitor.GetActorLocation())) { return *It; }
    }
    return nullptr;
}
