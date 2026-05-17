// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Teleport.generated.h"

class UBoxComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTextRenderComponent;
class UTextureRenderTarget2D;
class ATeleport;

UENUM(BlueprintType)
enum class ETeleportationType : uint8
{
    Disabled UMETA(DisplayName = "Disabled"),
    SingleUse UMETA(DisplayName = "Single Use"),
    MultipleUse UMETA(DisplayName = "Multiple Use"),
    Infinite UMETA(DisplayName = "Infinite")
};

UCLASS()
class LAB_1_API ATeleport : public AActor
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    ATeleport();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport")
    TWeakObjectPtr<ATeleport> DestinationTeleport;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport")
    ETeleportationType TeleportType = ETeleportationType::SingleUse;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport",
              meta = (UIMin = 0, ClampMin = 1, Units = "times",
                      EditCondition = "TeleportType == ETeleportationType::MultipleUse", EditConditionHides))
    int32 MaxUses = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport")
    float TeleportCooldown = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport")
    FName TeleportName;

    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
    UBoxComponent* Trigger;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
    UStaticMeshComponent* DoorMesh;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
    UStaticMeshComponent* PortalMesh;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
    USceneCaptureComponent2D* PortalView;

    UPROPERTY(BlueprintReadWrite, Category = "Render Target")
    UTextureRenderTarget2D* PortalCapture;

    UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Teleport")
    UTextRenderComponent* StatusText;

    UFUNCTION(BlueprintGetter)
    int32 GetCurrentUses() const { return CurrentUses; };

    UFUNCTION(BlueprintGetter)
    FName GetLastArrivalFromName() const { return LastArrivalFrom; }

#if WITH_EDITORONLY_DATA
    UPROPERTY(VisibleDefaultsOnly, Category = "Components")
    class UArrowComponent* DoorArrow;
#endif

private:
    FORCEINLINE bool CanPerformTeleportation(const AActor* OtherActor) const;
    bool IsTeleportationAllowed() const;
    bool CanActorBeTeleported(const AActor* OtherActor) const;

    void PerformTeleport(AActor* ActorToTeleport);

    void ClearCooldown(const AActor* OtherActor);
    void UpdateStatusText();

    TSet<AActor*> RecentlyTeleported;

    UPROPERTY(BlueprintGetter = GetCurrentUses)
    int32 CurrentUses = 0;

    UPROPERTY(BlueprintGetter = GetLastArrivalFromName)
    FName LastArrivalFrom = FName();
};
