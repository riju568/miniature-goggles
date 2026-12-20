#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/HUD.h"
#include "Engine/Canvas.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Components/AudioComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/Engine.h"
#include "BikeGameAllInOne.generated.h"

UENUM(BlueprintType)
enum class EStuntType : uint8
{
    None       UMETA(DisplayName = "None"),
    Wheelie    UMETA(DisplayName = "Wheelie"),
    Stoppie    UMETA(DisplayName = "Stoppie"),
    Drift      UMETA(DisplayName = "Drift"),
    BigAir     UMETA(DisplayName = "Big Air")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBikeBoostChanged, bool, bIsBoosting);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBikeLanded, float, ImpactSpeedKmh, float, AirTimeSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnStuntPerformed, EStuntType, StuntType, int32, PointsAwarded, float, Multiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnComboUpdated, int32, TotalScore, int32, ActiveComboScore, float, Multiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBikeCrashed, float, ImpactSpeedKmh);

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

    UPROPERTY(BlueprintAssignable, Category = "Bike|Events")
    FOnStuntPerformed OnStuntPerformed;

    UPROPERTY(BlueprintAssignable, Category = "Bike|Events")
    FOnComboUpdated OnComboUpdated;

    UPROPERTY(BlueprintAssignable, Category = "Bike|Events")
    FOnBikeCrashed OnBikeCrashed;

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

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    bool IsWheelieing() const { return bIsWheelieing; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    bool IsStoppieing() const { return bIsStoppieing; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    bool IsCrashed() const { return bIsCrashed; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetCrashRecoverTimer() const { return CrashRecoverTimer; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetNitroPercent() const { return (MaxNitro > 0.0f) ? (CurrentNitro / MaxNitro) : 0.0f; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    int32 GetTotalScore() const { return TotalScore; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    int32 GetActiveComboScore() const { return ActiveComboScore; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetComboMultiplier() const { return ComboMultiplier; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetComboGracePercent() const { return (ComboGraceDuration > 0.0f) ? FMath::Clamp(ComboGraceTimer / ComboGraceDuration, 0.0f, 1.0f) : 0.0f; }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    int32 GetCurrentGear() const
    {
        if (const UChaosWheeledVehicleMovementComponent* VM = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
        {
            return VM->GetCurrentGear();
        }
        return 0;
    }

    UFUNCTION(BlueprintCallable, Category = "Bike|Telemetry")
    float GetEngineRPM() const
    {
        if (const UChaosWheeledVehicleMovementComponent* VM = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
        {
            return VM->GetEngineRotationSpeed();
        }
        return 0.0f;
    }

    UFUNCTION(BlueprintCallable, Category = "Bike|Actions")
    void RecoverBikeUpright()
    {
        USkeletalMeshComponent* BikeMesh = GetMesh();
        if (!BikeMesh) return;

        const FVector Location = GetActorLocation() + FVector(0.0f, 0.0f, 75.0f);
        const FRotator UprightRot(0.0f, GetActorRotation().Yaw, 0.0f);

        BikeMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        BikeMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        SetActorLocationAndRotation(Location, UprightRot, false, nullptr, ETeleportType::TeleportPhysics);

        CurrentLeanAngle = 0.0f;
        CurrentAirTime = 0.0f;
        bIsCrashed = false;
        CrashRecoverTimer = 0.0f;
        bIsWheelieing = false;
        bIsStoppieing = false;
    }

    UFUNCTION(BlueprintCallable, Category = "Bike|Actions")
    void AddNitro(float Amount)
    {
        CurrentNitro = FMath::Clamp(CurrentNitro + Amount, 0.0f, MaxNitro);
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
    float WheelieTorqueStrength = 2100.0f;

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

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Physics")
    float DownforceCoefficient = 0.14f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float BoostForceCmPerSec2 = 1650.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float MaxNitro = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float NitroDrainRate = 32.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float NitroPassiveRegenRate = 4.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Boost")
    float MinNitroToActivate = 15.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Stunts")
    float ComboGraceDuration = 2.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Stunts")
    float WheeliePitchThreshold = 14.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Stunts")
    float StoppiePitchThreshold = -12.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Crash")
    float CrashRollThreshold = 82.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Crash")
    float HardLandingCrashSpeedKmh = 75.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Crash")
    float AutoRecoverDelay = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float BaseFOV = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxFOV = 116.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float BaseArmLength = 365.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxArmLength = 435.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float CameraLeanRollScale = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Camera")
    float MaxSpeedForFOV = 270.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bike|Camera")
    TSubclassOf<UCameraShakeBase> LandingCameraShake;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bike|Camera")
    TSubclassOf<UCameraShakeBase> CrashCameraShake;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Audio")
    float IdleRPM = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|Audio")
    float RedlineRPM = 13500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bike|HUD")
    bool bShowDebugTelemetry = false;

private:
    float CurrentSteerInput = 0.0f;
    float SmoothedSteerInput = 0.0f;
    float CurrentPitchInput = 0.0f;
    float CurrentLeanAngle = 0.0f;

    bool bIsHandbrakeActive = false;
    bool bWantsBoost = false;
    bool bIsBoosting = false;
    float CurrentNitro = 65.0f;

    bool bWasAirborneLastFrame = false;
    float CurrentAirTime = 0.0f;
    float PeakFallSpeedKmh = 0.0f;

    bool bIsWheelieing = false;
    bool bIsStoppieing = false;
    bool bIsCrashed = false;
    float CrashRecoverTimer = 0.0f;

    int32 TotalScore = 0;
    int32 ActiveComboScore = 0;
    float ComboMultiplier = 1.0f;
    float ComboGraceTimer = 0.0f;
    float StuntTickAccum = 0.0f;
    float LandingFOVPunch = 0.0f;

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
                EIC->BindAction(BoostAction, ETriggerEvent::Completed, this, &ABikePawn::OnBoostStop);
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

    void OnThrottle(const FInputActionValue& Value) { if (!bIsCrashed) if (auto* VM = GetVehicleMovementComponent()) VM->SetThrottleInput(Value.Get<float>()); }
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
        bWantsBoost = true;
        if (!bIsBoosting && !bIsCrashed && CurrentNitro >= MinNitroToActivate)
        {
            bIsBoosting = true;
            OnBoostStateChanged.Broadcast(true);
        }
    }

    void OnBoostStop(const FInputActionValue& Value)
    {
        bWantsBoost = false;
        if (bIsBoosting)
        {
            bIsBoosting = false;
            OnBoostStateChanged.Broadcast(false);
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

        if (bIsCrashed)
        {
            CrashRecoverTimer -= DeltaTime;
            if (CrashRecoverTimer <= 0.0f)
            {
                RecoverBikeUpright();
            }
        }
        else
        {
            UpdateSpeedSensitiveSteering(VM, SpeedKmh, DeltaTime);
            UpdateNitroAndBoost(BikeMesh, DeltaTime);
            UpdatePhysicsAndDownforce(BikeMesh, SpeedKmh, DeltaTime);
            UpdateAirborneAndStunts(BikeMesh, SpeedKmh, DeltaTime);
        }

        UpdateDynamicCamera(SpeedKmh, DeltaTime);
        UpdateEngineAudio(RPM);

        if (bShowDebugTelemetry && GEngine)
        {
            const FString Telemetry = FString::Printf(
                TEXT("SPD: %.0f km/h | G%d | NITRO: %.0f%% | SCORE: %d (+%d x%.1f)"),
                SpeedKmh,
                VM->GetCurrentGear(),
                CurrentNitro,
                TotalScore,
                ActiveComboScore,
                ComboMultiplier
            );
            GEngine->AddOnScreenDebugMessage(1, 0.0f, bIsCrashed ? FColor::Red : FColor::Cyan, Telemetry);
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

    void UpdateNitroAndBoost(USkeletalMeshComponent* BikeMesh, float DeltaTime)
    {
        if (bIsBoosting)
        {
            if (CurrentNitro <= 0.0f || !bWantsBoost)
            {
                bIsBoosting = false;
                OnBoostStateChanged.Broadcast(false);
                return;
            }

            CurrentNitro = FMath::Max(0.0f, CurrentNitro - NitroDrainRate * DeltaTime);
            const FVector ForwardAccel = BikeMesh->GetForwardVector() * (BoostForceCmPerSec2 * BikeMesh->GetMass());
            BikeMesh->AddForce(ForwardAccel, NAME_None, false);
        }
        else
        {
            CurrentNitro = FMath::Min(MaxNitro, CurrentNitro + NitroPassiveRegenRate * DeltaTime);
        }
    }

    void UpdatePhysicsAndDownforce(USkeletalMeshComponent* BikeMesh, float SpeedKmh, float DeltaTime)
    {
        const float SpeedFactor = FMath::Clamp(SpeedKmh / 55.0f, 0.0f, 1.0f);
        const float TargetLean = CurrentSteerInput * MaxLeanAngle * SpeedFactor;
        CurrentLeanAngle = FMath::FInterpTo(CurrentLeanAngle, TargetLean, DeltaTime, LeanInterpSpeed);

        const FRotator CurrentRot = BikeMesh->GetComponentRotation();
        const float RollError = CurrentLeanAngle - CurrentRot.Roll;

        if (FMath::Abs(CurrentRot.Roll) > CrashRollThreshold && SpeedKmh > 35.0f)
        {
            TriggerCrash(SpeedKmh);
            return;
        }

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

        const float Downforce = (SpeedKmh * SpeedKmh) * DownforceCoefficient * BikeMesh->GetMass();
        BikeMesh->AddForce(FVector(0.0f, 0.0f, -Downforce), NAME_None, false);

        BikeMesh->SetAngularDamping(AngularDampingFactor);
    }

    void UpdateAirborneAndStunts(USkeletalMeshComponent* BikeMesh, float SpeedKmh, float DeltaTime)
    {
        FHitResult Hit;
        const FVector Start = BikeMesh->GetComponentLocation();
        const FVector End = Start - FVector(0.0f, 0.0f, 95.0f);
        const bool bGrounded = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic);

        const float PitchAngle = BikeMesh->GetComponentRotation().Pitch;
        bIsWheelieing = bGrounded && SpeedKmh > 25.0f && PitchAngle > WheeliePitchThreshold;
        bIsStoppieing = bGrounded && SpeedKmh > 20.0f && PitchAngle < StoppiePitchThreshold;

        bool bPerformingStunt = false;
        EStuntType ActiveStunt = EStuntType::None;

        if (!bGrounded)
        {
            bWasAirborneLastFrame = true;
            CurrentAirTime += DeltaTime;
            const float DownSpeedKmh = FMath::Max(0.0f, -BikeMesh->GetPhysicsLinearVelocity().Z) * 0.036f;
            PeakFallSpeedKmh = FMath::Max(PeakFallSpeedKmh, DownSpeedKmh);
            bPerformingStunt = CurrentAirTime > 0.3f;
            ActiveStunt = EStuntType::BigAir;
        }
        else if (bWasAirborneLastFrame)
        {
            bWasAirborneLastFrame = false;
            if (PeakFallSpeedKmh > HardLandingCrashSpeedKmh)
            {
                TriggerCrash(PeakFallSpeedKmh);
            }
            else if (PeakFallSpeedKmh > 12.0f || CurrentAirTime > 0.35f)
            {
                OnBikeLanded.Broadcast(PeakFallSpeedKmh, CurrentAirTime);
                const int32 AirBonus = FMath::RoundToInt(CurrentAirTime * 250.0f);
                AwardStuntPoints(EStuntType::BigAir, AirBonus, CurrentAirTime * 18.0f);
                LandingFOVPunch = 6.0f;

                if (LandingCameraShake)
                {
                    if (APlayerController* PC = Cast<APlayerController>(GetController()))
                    {
                        PC->ClientStartCameraShake(LandingCameraShake, FMath::Clamp(PeakFallSpeedKmh / 60.0f, 0.25f, 1.0f));
                    }
                }
            }
            PeakFallSpeedKmh = 0.0f;
            CurrentAirTime = 0.0f;
        }

        if (bGrounded)
        {
            if (IsDrifting())
            {
                bPerformingStunt = true;
                ActiveStunt = EStuntType::Drift;
            }
            else if (bIsWheelieing)
            {
                bPerformingStunt = true;
                ActiveStunt = EStuntType::Wheelie;
            }
            else if (bIsStoppieing)
            {
                bPerformingStunt = true;
                ActiveStunt = EStuntType::Stoppie;
            }
        }

        if (bPerformingStunt)
        {
            ComboGraceTimer = ComboGraceDuration;
            StuntTickAccum += DeltaTime;
            if (StuntTickAccum >= 0.25f)
            {
                StuntTickAccum = 0.0f;
                ComboMultiplier = FMath::Min(8.0f, ComboMultiplier + 0.1f);
                AwardStuntPoints(ActiveStunt, 40, 3.5f);
            }
        }
        else if (ActiveComboScore > 0)
        {
            ComboGraceTimer -= DeltaTime;
            if (ComboGraceTimer <= 0.0f)
            {
                TotalScore += FMath::RoundToInt(ActiveComboScore * ComboMultiplier);
                ActiveComboScore = 0;
                ComboMultiplier = 1.0f;
                OnComboUpdated.Broadcast(TotalScore, ActiveComboScore, ComboMultiplier);
            }
        }
    }

    void AwardStuntPoints(EStuntType StuntType, int32 BasePoints, float NitroReward)
    {
        ActiveComboScore += BasePoints;
        AddNitro(NitroReward);
        OnStuntPerformed.Broadcast(StuntType, BasePoints, ComboMultiplier);
        OnComboUpdated.Broadcast(TotalScore, ActiveComboScore, ComboMultiplier);
    }

    void TriggerCrash(float ImpactSpeedKmh)
    {
        if (bIsCrashed) return;

        bIsCrashed = true;
        bIsBoosting = false;
        bWantsBoost = false;
        CrashRecoverTimer = AutoRecoverDelay;

        ActiveComboScore = 0;
        ComboMultiplier = 1.0f;

        OnBoostStateChanged.Broadcast(false);
        OnBikeCrashed.Broadcast(ImpactSpeedKmh);
        OnComboUpdated.Broadcast(TotalScore, ActiveComboScore, ComboMultiplier);

        if (CrashCameraShake)
        {
            if (APlayerController* PC = Cast<APlayerController>(GetController()))
            {
                PC->ClientStartCameraShake(CrashCameraShake, 1.0f);
            }
        }
    }

    void UpdateDynamicCamera(float SpeedKmh, float DeltaTime)
    {
        if (!FollowCamera || !SpringArm) return;

        LandingFOVPunch = FMath::FInterpTo(LandingFOVPunch, 0.0f, DeltaTime, 5.0f);

        const float SpeedAlpha = FMath::Clamp(SpeedKmh / MaxSpeedForFOV, 0.0f, 1.0f);
        const float BoostBonusFOV = bIsBoosting ? 9.0f : 0.0f;
        const float TargetFOV = FMath::Clamp(
            FMath::Lerp(BaseFOV, MaxFOV, SpeedAlpha) + BoostBonusFOV + LandingFOVPunch,
            BaseFOV,
            MaxFOV + 12.0f
        );
        FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 6.0f));

        const float BoostArmBonus = bIsBoosting ? 28.0f : 0.0f;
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
        const float BoostPitchBonus = bIsBoosting ? 0.25f : 0.0f;
        const float TargetPitch = FMath::Lerp(0.75f, 2.25f, RPMAlpha) + BoostPitchBonus;
        EngineAudioComp->SetPitchMultiplier(TargetPitch);
    }
};

UCLASS()
class BIKEGAME_API ABikePlayerController : public APlayerController
{
    GENERATED_BODY()
};

UCLASS()
class BIKEGAME_API ABikeHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override
    {
        Super::DrawHUD();

        if (!Canvas || !GetOwningPawn()) return;

        const ABikePawn* Bike = Cast<ABikePawn>(GetOwningPawn());
        if (!Bike) return;

        const float W = Canvas->SizeX;
        const float H = Canvas->SizeY;

        const float SpeedKmh = Bike->GetSpeedKmh();
        const float NitroPct = Bike->GetNitroPercent();
        const float LeanAngle = Bike->GetCurrentLeanAngle();
        const bool bBoosting = Bike->IsBoosting();
        const bool bDrifting = Bike->IsDrifting();
        const bool bWheelie = Bike->IsWheelieing();
        const bool bStoppie = Bike->IsStoppieing();
        const bool bCrashed = Bike->IsCrashed();
        const int32 Score = Bike->GetTotalScore();
        const int32 Combo = Bike->GetActiveComboScore();
        const float Mult = Bike->GetComboMultiplier();
        const float GracePct = Bike->GetComboGracePercent();
        const int32 Gear = Bike->GetCurrentGear();

        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), W - 240.0f, 24.0f, 210.0f, 52.0f);
        DrawText(TEXT("SCORE"), FLinearColor(0.6f, 0.8f, 1.0f, 0.9f), W - 225.0f, 28.0f, nullptr, 1.0f);
        DrawText(FString::Printf(TEXT("%07d"), Score), FLinearColor::White, W - 225.0f, 46.0f, nullptr, 1.6f);

        if (Combo > 0)
        {
            const float BoxW = 300.0f;
            const float BoxX = (W - BoxW) * 0.5f;
            DrawRect(FLinearColor(0.02f, 0.05f, 0.12f, 0.72f), BoxX, 26.0f, BoxW, 70.0f);
            DrawRect(FLinearColor(1.0f, 0.75f, 0.0f, 0.95f), BoxX, 26.0f, BoxW, 4.0f);

            FString StuntLabel = TEXT("COMBO");
            if (bDrifting) StuntLabel = TEXT("DRIFTING");
            else if (bWheelie) StuntLabel = TEXT("WHEELIE");
            else if (bStoppie) StuntLabel = TEXT("STOPPIE");
            else if (Bike->GetAirTime() > 0.25f) StuntLabel = TEXT("BIG AIR");

            DrawText(StuntLabel, FLinearColor(1.0f, 0.85f, 0.1f, 1.0f), BoxX + 18.0f, 36.0f, nullptr, 1.2f);
            DrawText(FString::Printf(TEXT("+%d"), Combo), FLinearColor::White, BoxX + 18.0f, 60.0f, nullptr, 1.5f);
            DrawText(FString::Printf(TEXT("x%.1f"), Mult), FLinearColor(0.0f, 1.0f, 0.85f, 1.0f), BoxX + BoxW - 76.0f, 46.0f, nullptr, 1.9f);

            DrawRect(FLinearColor(0.15f, 0.15f, 0.2f, 0.8f), BoxX, 92.0f, BoxW, 4.0f);
            DrawRect(FLinearColor(0.0f, 1.0f, 0.85f, 1.0f), BoxX, 92.0f, BoxW * GracePct, 4.0f);
        }

        const float NitroX = 36.0f;
        const float NitroY = H - 72.0f;
        const float NitroW = 240.0f;
        const float NitroH = 22.0f;

        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), NitroX - 4.0f, NitroY - 22.0f, NitroW + 8.0f, NitroH + 28.0f);
        DrawText(bBoosting ? TEXT("NITRO ENGAGED") : TEXT("NITRO"),
            bBoosting ? FLinearColor(1.0f, 0.55f, 0.1f, 1.0f) : FLinearColor(0.0f, 0.9f, 1.0f, 1.0f),
            NitroX, NitroY - 19.0f, nullptr, 1.0f);

        const FLinearColor NitroColor = bBoosting
            ? FLinearColor(1.0f, 0.45f, 0.05f, 1.0f)
            : FLinearColor(0.0f, 0.82f, 1.0f, 1.0f);
        DrawRect(FLinearColor(0.15f, 0.15f, 0.2f, 0.8f), NitroX, NitroY, NitroW, NitroH);
        DrawRect(NitroColor, NitroX, NitroY, NitroW * FMath::Clamp(NitroPct, 0.0f, 1.0f), NitroH);

        const float PanelW = 260.0f;
        const float PanelH = 98.0f;
        const float PanelX = W - PanelW - 36.0f;
        const float PanelY = H - PanelH - 36.0f;

        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.58f), PanelX, PanelY, PanelW, PanelH);

        const FLinearColor SpeedColor = bBoosting
            ? FLinearColor(1.0f, 0.65f, 0.1f, 1.0f)
            : FLinearColor::White;
        DrawText(FString::Printf(TEXT("%.0f"), SpeedKmh), SpeedColor, PanelX + 18.0f, PanelY + 12.0f, nullptr, 3.2f);
        DrawText(TEXT("KM/H"), FLinearColor(0.65f, 0.85f, 1.0f, 0.9f), PanelX + 160.0f, PanelY + 42.0f, nullptr, 1.1f);

        const FString GearText = (Gear < 0) ? TEXT("R") : ((Gear == 0) ? TEXT("N") : FString::FromInt(Gear));
        DrawRect(FLinearColor(0.1f, 0.15f, 0.22f, 0.9f), PanelX + PanelW - 48.0f, PanelY + 14.0f, 34.0f, 42.0f);
        DrawText(GearText, FLinearColor(0.0f, 1.0f, 0.85f, 1.0f), PanelX + PanelW - 38.0f, PanelY + 22.0f, nullptr, 1.8f);

        const float SpeedAlpha = FMath::Clamp(SpeedKmh / 270.0f, 0.0f, 1.0f);
        const FLinearColor BarColor = FMath::Lerp(
            FLinearColor(0.0f, 0.9f, 1.0f, 1.0f),
            FLinearColor(1.0f, 0.2f, 0.15f, 1.0f),
            SpeedAlpha
        );
        DrawRect(FLinearColor(0.18f, 0.18f, 0.22f, 0.9f), PanelX + 14.0f, PanelY + 74.0f, PanelW - 28.0f, 12.0f);
        DrawRect(BarColor, PanelX + 14.0f, PanelY + 74.0f, (PanelW - 28.0f) * SpeedAlpha, 12.0f);

        const float LeanW = 180.0f;
        const float LeanX = (W - LeanW) * 0.5f;
        const float LeanY = H - 46.0f;
        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), LeanX, LeanY, LeanW, 10.0f);
        const float LeanNorm = FMath::Clamp(LeanAngle / 45.0f, -1.0f, 1.0f);
        const float DotX = (LeanX + LeanW * 0.5f) + (LeanNorm * (LeanW * 0.45f)) - 6.0f;
        DrawRect(FLinearColor(0.0f, 1.0f, 0.85f, 1.0f), DotX, LeanY - 4.0f, 12.0f, 18.0f);

        if (bBoosting)
        {
            const FLinearColor Glow(1.0f, 0.45f, 0.0f, 0.22f);
            DrawRect(Glow, 0.0f, 0.0f, 18.0f, H);
            DrawRect(Glow, W - 18.0f, 0.0f, 18.0f, H);
        }

        if (bCrashed)
        {
            const float BannerW = 360.0f;
            const float BannerH = 90.0f;
            const float BannerX = (W - BannerW) * 0.5f;
            const float BannerY = (H - BannerH) * 0.4f;
            DrawRect(FLinearColor(0.6f, 0.05f, 0.05f, 0.82f), BannerX, BannerY, BannerW, BannerH);
            DrawText(TEXT("CRASHED!"), FLinearColor::White, BannerX + 95.0f, BannerY + 14.0f, nullptr, 2.4f);
            DrawText(FString::Printf(TEXT("RECOVERING IN %.1fs"), FMath::Max(0.0f, Bike->GetCrashRecoverTimer())), FLinearColor(1.0f, 0.85f, 0.85f, 1.0f), BannerX + 86.0f, BannerY + 58.0f, nullptr, 1.2f);
        }
    }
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
        HUDClass = ABikeHUD::StaticClass();
    }
};
