// Fill out your copyright notice in the Description page of Project Settings.

#include "Props/Teleport.h"

#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/TextRenderComponent.h"
#if WITH_EDITORONLY_DATA
#include "Components/ArrowComponent.h"
#endif

#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

#include "GameFramework/Character.h"

#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#pragma region DEFAULT
ATeleport::ATeleport()
{
    PrimaryActorTick.bCanEverTick = true;

    USceneComponent* TeleportDestinationRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Platform root"));
    RootComponent = TeleportDestinationRoot;

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    DoorMesh->SetupAttachment(RootComponent);

    PortalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Portal"));
    PortalMesh->SetupAttachment(RootComponent);

    PortalView = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PortalView"));
    PortalView->SetupAttachment(RootComponent);

    StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
    StatusText->SetupAttachment(RootComponent);
    StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 250.0f));
    StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
    StatusText->SetHorizontalAlignment(EHTA_Center);
    StatusText->SetVerticalAlignment(EVRTA_TextCenter);
    StatusText->SetWorldSize(32.0f);
    StatusText->SetTextRenderColor(FColor::White);
    StatusText->SetText(FText::FromString(TEXT("Uses: 0\nLast: None")));
    StatusText->SetCastShadow(false);

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceTrigger"));
    Trigger->SetupAttachment(RootComponent);
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &ATeleport::OnOverlapBegin);

#if WITH_EDITORONLY_DATA
    DoorArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("TeleportDirection"));
    DoorArrow->SetupAttachment(RootComponent);
    DoorArrow->SetArrowColor(FLinearColor::Yellow);
    DoorArrow->ArrowSize = 1.5f;
#endif
}

void ATeleport::BeginPlay()
{
    Super::BeginPlay();
    UpdateStatusText();

    /*// In educational purposes only. This is forbidden magic (c++ materials creation)
    * // I did the same thing in Blueprint in BeginPlay
    *
    * // We have to save our RT to a variable to save it from GC.
    * // Try to past object directly, without variable and look, what will happen
    * PortalCapture = NewObject<UTextureRenderTarget2D>(this, FName("PortalCaptureRenderTarget"));
    * if (PortalCapture)
    * {
    *     PortalCapture->InitAutoFormat(1920, 1080);
    *     PortalCapture->ClearColor = FLinearColor::Black;
    * }
    * PortalView->TextureTarget = PortalCapture;
    *
    * // Do on next tick. This node is necessary, because BeginPlay is called the same Tick when object is created.
    * // This leads to the first created portal not having valid link to destination. This is also a reason, why this cannot
    * // be called in construction script or cpp constructor 
    * FTimerManager& TimerManager = GetWorld()->GetTimerManager();
    * TimerManager.SetTimerForNextTick(
    *    [&]()
    *    {
    *        auto BaseMaterial = PortalMesh->GetMaterial(0);
    *        UMaterialInstanceDynamic* DynamicMaterialInstance =
    *            UMaterialInstanceDynamic::Create(BaseMaterial, this, FName("DynamicTeleportMaterial"));
    *        DynamicMaterialInstance->SetTextureParameterValue(FName("PortalCaptureRenderTarget"), PortalCapture);
    *        PortalMesh->SetMaterial(0, DynamicMaterialInstance);
    *});
    */
}

void ATeleport::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!DestinationTeleport.IsValid())
    {
        return;
    }
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    USceneComponent* TransformComponent = PlayerController->PlayerCameraManager->GetTransformComponent();
    FVector TeleportLocation = this->GetActorLocation();
    FRotator TeleportRotation = this->GetActorRotation();
    FVector TeleportScale = this->GetActorScale();
    TeleportScale = FVector(TeleportScale.X * -1, TeleportScale.Y * -1, TeleportScale.Z);
    
    PortalView->SetWorldLocationAndRotation(this->GetActorLocation() - DestinationTeleport->GetActorLocation() +
                                                TransformComponent->GetComponentLocation(),
                                            TransformComponent->GetComponentRotation());
}

#pragma endregion

#pragma region SYSTEM
bool ATeleport::CanPerformTeleportation(const AActor* OtherActor) const
{
    return OtherActor && OtherActor != this && IsTeleportationAllowed() && DestinationTeleport.IsValid() &&
           DestinationTeleport->CanActorBeTeleported(OtherActor);
}

bool ATeleport::IsTeleportationAllowed() const
{
    switch (TeleportType)
    {
        case ETeleportationType::SingleUse:
            return CurrentUses == 0;
        case ETeleportationType::MultipleUse:
            return CurrentUses < MaxUses;
        case ETeleportationType::Infinite:
            return true;
        case ETeleportationType::Disabled:
            [[fallthrough]];
        default:
            return false;
    }
}

bool ATeleport::CanActorBeTeleported(const AActor* OtherActor) const
{
    return !RecentlyTeleported.Contains(OtherActor);
}
#pragma endregion

#pragma region COLLISION_PROCESSING
void ATeleport::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                               int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!CanPerformTeleportation(OtherActor))
    {
        return;
    }
    PerformTeleport(OtherActor);
    CurrentUses++;
    UpdateStatusText();
}

void ATeleport::PerformTeleport(AActor* ActorToTeleport)
{
    if (!DestinationTeleport.IsValid())
    {
        return;
    }

    RecentlyTeleported.Add(ActorToTeleport);

    FVector Destination =
        DestinationTeleport->GetActorLocation() - GetActorLocation() + ActorToTeleport->GetActorLocation();
    FRotator DestinationRotation = ActorToTeleport->GetActorRotation();

    if (ACharacter* Character = Cast<ACharacter>(ActorToTeleport))
    {
        FVector Velocity = Character->GetVelocity();
        Character->TeleportTo(Destination, DestinationRotation);
        Character->LaunchCharacter(Velocity, true, true);
    }
    else
    {
        ActorToTeleport->SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
    }

    FTimerHandle TimerHandle;
    GetWorld()->GetTimerManager().SetTimer(
        TimerHandle,
        [&, ActorToTeleport]() { ClearCooldown(ActorToTeleport); },
        TeleportCooldown,
        false);
    DestinationTeleport->LastArrivalFrom = TeleportName;
    DestinationTeleport->UpdateStatusText();
}

void ATeleport::ClearCooldown(const AActor* OtherActor)
{
    RecentlyTeleported.Remove(OtherActor);
}

void ATeleport::UpdateStatusText()
{
    if (!StatusText)
    {
        return;
    }

    const FString LastArrivalDisplay = LastArrivalFrom.IsNone() ? TEXT("None") : LastArrivalFrom.ToString();
    StatusText->SetText(FText::FromString(FString::Printf(
        TEXT("Uses: %d\nLast: %s"),
        CurrentUses,
        *LastArrivalDisplay)));
}

#pragma endregion
