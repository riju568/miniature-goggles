#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/Engine.h"
#include "BikeGameAllInOne.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBikeBoostChanged, bool, bIsBoosting);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBikeLanded, float, ImpactSpeedKmh, float, AirTimeSeconds);

UCLASS()
class BIKEGAME_API ABikePawn : public AWheeledVehiclePawn
{
    GENERATED_BODY()

public:
    ABikePawn()
    {
        PrimaryActorTick.bCanEverTick = true;

        SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
        SpringArm->SetupAttachment(GetMesh());
        SpringArm->TargetArmLength = BaseArmLength;
        SpringArm->SocketOffset = FVector(0.0f, 0.0f, 125.0f);
        SpringArm->bUsePawnControlRotation = false;
        SpringArm->bEnableCameraLag = true;
        SpringArm->CameraLagSpeed = 12.0f;
        SpringArm->bEnableCameraRotationLag = true;
        SpringArm->CameraRotationLagSpeed = 10.0f;

        FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
        FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
        FollowCamera->FieldOfView = BaseFOV;

        EngineAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudioComp"));
        EngineAudioComp->SetupAttachment(GetMesh());
        EngineAudioComp->bAutoActivate = true;
    }

    UPROPERTY(BlueprintAssignable, Category = "Bike|Events")
    FOnBikeBoostChanged OnBoostStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "Bike|Events")
    FOnBikeLanded OnBikeLanded;

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetSpeedKmh() const
    {
        if (const UChaosVehicleMovementComponent* VM = GetVehicleMovementComponent())
        {
            return FMath::Abs(VM->GetForwardSpeed()) * 0.036f;
        }
        return 0.0f;
    }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetCurrentLeanAngle() const { return CurrentLeanAngle; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetAirTime() const { return CurrentAirTime; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    bool IsBoosting() const { return bIsBoosting; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    bool IsDrifting() const { return bIsHandbrakeActive && GetSpeedKmh() > 20.0f; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Actions")
    void RecoverBikeUpright()
    {
        USkeletalMeshComponent* BikeMesh = GetMesh();
        if (!BikeMesh) return;

        const FVector Location = GetActorLocation() + FVector(0.0f, 0.0f, 65.0f);
        const FRotator UprightRot(0.0f, GetActorRotation().Yaw, 0.0f);

        BikeMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        BikeMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        SetActorLocationAndRotation(Location, UprightRot, false, nullptr, ETeleportType::TeleportPhysics);
        CurrentLeanAngle = 0.0f;
        CurrentAirTime = 0.0f;
    }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USpringArmComponent> SpringArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UAudioComponent> EngineAudioComp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> BikeMappingContext;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> ThrottleAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> BrakeAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> SteerAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> HandbrakeAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> PitchAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> BoostAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> RecoverAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> GearUpAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> GearDownAction;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float MaxLeanAngle = 45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float LeanInterpSpeed = 8.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float UprightStabilizationStrength = 3200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float WheelieTorqueStrength = 2000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float DriftYawAssistStrength = 950.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float HighSpeedSteerMinScale = 0.45f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float HighSpeedSteerThreshold = 220.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float AngularDampingFactor = 3.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float MaxSafeRollBeforeAssist = 72.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float BoostForceCmPerSec2 = 1550.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float BoostDuration = 2.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float BoostCooldown = 3.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float BaseFOV = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxFOV = 116.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float BaseArmLength = 365.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxArmLength = 430.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float CameraLeanRollScale = 0.18f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxSpeedForFOV = 270.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Audio")
    float IdleRPM = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Audio")
    float RedlineRPM = 13500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|HUD")
    bool bShowDebugTelemetry = true;

private:
    float CurrentSteerInput = 0.0f;
    float SmoothedSteerInput = 0.0f;
    float CurrentPitchInput = 0.0f;
    float CurrentLeanAngle = 0.0f;

    bool bIsHandbrakeActive = false;
    bool bIsBoosting = false;
    float BoostRemainingTimer = 0.0f;
    float BoostCooldownTimer = 0.0f;
    bool bWasAirborneLastFrame = false;
    float CurrentAirTime = 0.0f;
    float PeakFallSpeedKmh = 0.0f;

    virtual void BeginPlay() override
    {
        Super::BeginPlay();

        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            {
                if (BikeMappingContext)
                {
                    Subsystem->AddMappingContext(BikeMappingContext, 0);
                }
            }
        }
    }

    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override
    {
        Super::SetupPlayerInputComponent(PlayerInputComponent);

        if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
        {
            if (ThrottleAction)
            {
                EIC->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &ABikePawn::OnThrottle);
                EIC->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &ABikePawn::OnThrottleStop);
            }
            if (BrakeAction)
            {
                EIC->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &ABikePawn::OnBrake);
                EIC->BindAction(BrakeAction, ETriggerEvent::Completed, this, &ABikePawn::OnBrakeStop);
            }
            if (SteerAction)
            {
                EIC->BindAction(SteerAction, ETriggerEvent::Triggered, this, &ABikePawn::OnSteer);
                EIC->BindAction(SteerAction, ETriggerEvent::Completed, this, &ABikePawn::OnSteerStop);
            }
            if (HandbrakeAction)
            {
                EIC->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &ABikePawn::OnHandbrakeStart);
                EIC->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &ABikePawn::OnHandbrakeStop);
            }
            if (PitchAction)
            {
                EIC->BindAction(PitchAction, ETriggerEvent::Triggered, this, &ABikePawn::OnPitch);
                EIC->BindAction(PitchAction, ETriggerEvent::Completed, this, &ABikePawn::OnPitchStop);
            }
            if (BoostAction)
            {
                EIC->BindAction(BoostAction, ETriggerEvent::Started, this, &ABikePawn::OnBoostStart);
            }
            if (RecoverAction)
            {
                EIC->BindAction(RecoverAction, ETriggerEvent::Started, this, &ABikePawn::OnRecoverTriggered);
            }
            if (GearUpAction)
            {
                EIC->BindAction(GearUpAction, ETriggerEvent::Started, this, &ABikePawn::OnGearUp);
            }
            if (GearDownAction)
            {
                EIC->BindAction(GearDownAction, ETriggerEvent::Started, this, &ABikePawn::OnGearDown);
            }
        }
    }

    void OnThrottle(const FInputActionValue& Value) { if (auto* VM = GetVehicleMovementComponent()) VM->SetThrottleInput(Value.Get<float>()); }
    void OnThrottleStop(const FInputActionValue& Value) { if (auto* VM = GetVehicleMovementComponent()) VM->SetThrottleInput(0.0f); }

    void OnBrake(const FInputActionValue& Value) { if (auto* VM = GetVehicleMovementComponent()) VM->SetBrakeInput(Value.Get<float>()); }
    void OnBrakeStop(const FInputActionValue& Value) { if (auto* VM = GetVehicleMovementComponent()) VM->SetBrakeInput(0.0f); }

    void OnSteer(const FInputActionValue& Value) { CurrentSteerInput = Value.Get<float>(); }
    void OnSteerStop(const FInputActionValue& Value) { CurrentSteerInput = 0.0f; }

    void OnHandbrakeStart(const FInputActionValue& Value)
    {
        bIsHandbrakeActive = true;
        if (auto* VM = GetVehicleMovementComponent()) VM->SetHandbrakeInput(true);
    }

    void OnHandbrakeStop(const FInputActionValue& Value)
    {
        bIsHandbrakeActive = false;
        if (auto* VM = GetVehicleMovementComponent()) VM->SetHandbrakeInput(false);
    }

    void OnPitch(const FInputActionValue& Value) { CurrentPitchInput = Value.Get<float>(); }
    void OnPitchStop(const FInputActionValue& Value) { CurrentPitchInput = 0.0f; }

    void OnRecoverTriggered(const FInputActionValue& Value) { RecoverBikeUpright(); }

    void OnBoostStart(const FInputActionValue& Value)
    {
        if (!bIsBoosting && BoostCooldownTimer <= 0.0f)
        {
            bIsBoosting = true;
            BoostRemainingTimer = BoostDuration;
            BoostCooldownTimer = BoostCooldown;
            OnBoostStateChanged.Broadcast(true);
        }
    }

    void OnGearUp(const FInputActionValue& Value)
    {
        if (auto* VM = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
        {
            VM->SetTargetGear(VM->GetCurrentGear() + 1, true);
        }
    }

    void OnGearDown(const FInputActionValue& Value)
    {
        if (auto* VM = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
        {
            VM->SetTargetGear(FMath::Max(-1, VM->GetCurrentGear() - 1), true);
        }
    }

    virtual void Tick(float DeltaTime) override
    {
        Super::Tick(DeltaTime);

        UChaosWheeledVehicleMovementComponent* VM = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
        USkeletalMeshComponent* BikeMesh = GetMesh();
        if (!VM || !BikeMesh || !BikeMesh->IsSimulatingPhysics()) return;

        const float SpeedKmh = FMath::Abs(VM->GetForwardSpeed()) * 0.036f;
        const float RPM = VM->GetEngineRotationSpeed();

        UpdateSpeedSensitiveSteering(VM, SpeedKmh, DeltaTime);
        UpdateTimersAndBoost(BikeMesh, DeltaTime);
        UpdatePhysics(BikeMesh, SpeedKmh, DeltaTime);
        UpdateAirborneLanding(BikeMesh, DeltaTime);
        UpdateDynamicCamera(SpeedKmh, DeltaTime);
        UpdateEngineAudio(RPM);

        if (bShowDebugTelemetry && GEngine)
        {
            const FString Telemetry = FString::Printf(
                TEXT("SPEED: %.0f km/h | GEAR: %d | RPM: %.0f | LEAN: %.1f deg | AIR: %.1fs | %s | BOOST: %s (%.1fs)"),
                SpeedKmh,
                VM->GetCurrentGear(),
                RPM,
                CurrentLeanAngle,
                CurrentAirTime,
                IsDrifting() ? TEXT("DRIFTING") : TEXT("GRIP"),
                bIsBoosting ? TEXT("ACTIVE") : TEXT("READY"),
                FMath::Max(0.0f, BoostCooldownTimer)
            );
            GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Cyan, Telemetry);
        }
    }

    void UpdateSpeedSensitiveSteering(UChaosWheeledVehicleMovementComponent* VM, float SpeedKmh, float DeltaTime)
    {
        const float SpeedAlpha = FMath::Clamp(SpeedKmh / HighSpeedSteerThreshold, 0.0f, 1.0f);
        const float SteerScale = FMath::Lerp(1.0f, HighSpeedSteerMinScale, SpeedAlpha);
        const float TargetSteer = CurrentSteerInput * SteerScale;
        SmoothedSteerInput = FMath::FInterpTo(SmoothedSteerInput, TargetSteer, DeltaTime, 10.0f);
        VM->SetSteeringInput(SmoothedSteerInput);
    }

    void UpdateTimersAndBoost(USkeletalMeshComponent* BikeMesh, float DeltaTime)
    {
        if (BoostCooldownTimer > 0.0f)
        {
            BoostCooldownTimer = FMath::Max(0.0f, BoostCooldownTimer - DeltaTime);
        }

        if (bIsBoosting)
        {
            BoostRemainingTimer -= DeltaTime;
            const FVector ForwardAccel = BikeMesh->GetForwardVector() * (BoostForceCmPerSec2 * BikeMesh->GetMass());
            BikeMesh->AddForce(ForwardAccel, NAME_None, false);

            if (BoostRemainingTimer <= 0.0f)
            {
                bIsBoosting = false;
                OnBoostStateChanged.Broadcast(false);
            }
        }
    }

    void UpdatePhysics(USkeletalMeshComponent* BikeMesh, float SpeedKmh, float DeltaTime)
    {
        const float SpeedFactor = FMath::Clamp(SpeedKmh / 55.0f, 0.0f, 1.0f);
        const float TargetLean = CurrentSteerInput * MaxLeanAngle * SpeedFactor;
        CurrentLeanAngle = FMath::FInterpTo(CurrentLeanAngle, TargetLean, DeltaTime, LeanInterpSpeed);

        const FRotator CurrentRot = BikeMesh->GetComponentRotation();
        const float RollError = CurrentLeanAngle - CurrentRot.Roll;

        const float StabilizeScale = (FMath::Abs(CurrentRot.Roll) > MaxSafeRollBeforeAssist) ? 1.85f : 1.0f;
        const FVector RollTorque = BikeMesh->GetForwardVector() * (RollError * UprightStabilizationStrength * StabilizeScale);
        BikeMesh->AddTorqueInDegrees(RollTorque, NAME_None, true);

        if (bIsHandbrakeActive && SpeedKmh > 20.0f && !FMath::IsNearlyZero(CurrentSteerInput))
        {
            const FVector DriftTorque = BikeMesh->GetUpVector() * (CurrentSteerInput * DriftYawAssistStrength);
            BikeMesh->AddTorqueInDegrees(DriftTorque, NAME_None, true);
        }

        if (!FMath::IsNearlyZero(CurrentPitchInput) && SpeedKmh > 5.0f)
        {
            const FVector PitchTorque = BikeMesh->GetRightVector() * (-CurrentPitchInput * WheelieTorqueStrength);
            BikeMesh->AddTorqueInDegrees(PitchTorque, NAME_None, true);
        }

        BikeMesh->SetAngularDamping(AngularDampingFactor);
    }

    void UpdateAirborneLanding(USkeletalMeshComponent* BikeMesh, float DeltaTime)
    {
        FHitResult Hit;
        const FVector Start = BikeMesh->GetComponentLocation();
        const FVector End = Start - FVector(0.0f, 0.0f, 95.0f);
        const bool bGrounded = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic);

        if (!bGrounded)
        {
            bWasAirborneLastFrame = true;
            CurrentAirTime += DeltaTime;
            const float DownSpeedKmh = FMath::Max(0.0f, -BikeMesh->GetPhysicsLinearVelocity().Z) * 0.036f;
            PeakFallSpeedKmh = FMath::Max(PeakFallSpeedKmh, DownSpeedKmh);
        }
        else if (bWasAirborneLastFrame)
        {
            bWasAirborneLastFrame = false;
            if (PeakFallSpeedKmh > 12.0f || CurrentAirTime > 0.35f)
            {
                OnBikeLanded.Broadcast(PeakFallSpeedKmh, CurrentAirTime);
            }
            PeakFallSpeedKmh = 0.0f;
            CurrentAirTime = 0.0f;
        }
    }

    void UpdateDynamicCamera(float SpeedKmh, float DeltaTime)
    {
        if (!FollowCamera || !SpringArm) return;

        const float SpeedAlpha = FMath::Clamp(SpeedKmh / MaxSpeedForFOV, 0.0f, 1.0f);
        const float BoostBonusFOV = bIsBoosting ? 8.0f : 0.0f;
        const float TargetFOV = FMath::Clamp(FMath::Lerp(BaseFOV, MaxFOV, SpeedAlpha) + BoostBonusFOV, BaseFOV, MaxFOV + 8.0f);
        FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 6.0f));

        const float BoostArmBonus = bIsBoosting ? 25.0f : 0.0f;
        const float TargetArm = FMath::Lerp(BaseArmLength, MaxArmLength, SpeedAlpha) + BoostArmBonus;
        SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArm, DeltaTime, 5.0f);
        SpringArm->CameraLagSpeed = FMath::FInterpTo(SpringArm->CameraLagSpeed, bIsBoosting ? 18.0f : 12.0f, DeltaTime, 4.0f);

        FRotator CamRelRot = FollowCamera->GetRelativeRotation();
        CamRelRot.Roll = FMath::FInterpTo(CamRelRot.Roll, -CurrentLeanAngle * CameraLeanRollScale, DeltaTime, 6.0f);
        FollowCamera->SetRelativeRotation(CamRelRot);
    }

    void UpdateEngineAudio(float CurrentRPM)
    {
        if (!EngineAudioComp || !EngineAudioComp->IsPlaying()) return;
        const float Denom = FMath::Max(1.0f, RedlineRPM - IdleRPM);
        const float RPMAlpha = FMath::Clamp((CurrentRPM - IdleRPM) / Denom, 0.0f, 1.5f);
        const float TargetPitch = FMath::Lerp(0.75f, 2.25f, RPMAlpha);
        EngineAudioComp->SetPitchMultiplier(TargetPitch);
    }
};

UCLASS()
class BIKEGAME_API ABikePlayerController : public APlayerController
{
    GENERATED_BODY()
};

UCLASS()
class BIKEGAME_API ABikeGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ABikeGameMode()
    {
        DefaultPawnClass = ABikePawn::StaticClass();
        PlayerControllerClass = ABikePlayerController::StaticClass();
    }
};
