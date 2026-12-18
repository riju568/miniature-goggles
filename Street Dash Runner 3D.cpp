#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/ArrowComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "EndlessRunnerCore.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunnerScoreChanged, int32, NewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunnerCoinsChanged, int32, TotalCoins);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRunnerPowerUpChanged, FName, PowerUpId, float, RemainingSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRunnerComboChanged, int32, ComboCount, float, ComboTimeRemaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunnerSpeedTierChanged, float, CurrentSpeed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunnerGameOver);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunnerRevived);

UENUM(BlueprintType)
enum class ERunnerLane : uint8
{
	Left   = 0 UMETA(DisplayName = "Left"),
	Center = 1 UMETA(DisplayName = "Center"),
	Right  = 2 UMETA(DisplayName = "Right")
};

UENUM(BlueprintType)
enum class ERunnerBufferedAction : uint8
{
	None      UMETA(DisplayName = "None"),
	MoveLeft  UMETA(DisplayName = "Move Left"),
	MoveRight UMETA(DisplayName = "Move Right"),
	Jump      UMETA(DisplayName = "Jump"),
	Roll      UMETA(DisplayName = "Roll")
};

UENUM(BlueprintType)
enum class ERunnerPickupKind : uint8
{
	Magnet          UMETA(DisplayName = "Coin Magnet"),
	Shield          UMETA(DisplayName = "Shield"),
	HyperDash       UMETA(DisplayName = "Hyper Dash"),
	ScoreMultiplier UMETA(DisplayName = "Score Multiplier")
};

UENUM(BlueprintType)
enum class ERunnerObstacleKind : uint8
{
	FullLaneBarricade UMETA(DisplayName = "Full Lane Barricade"),
	JumpOverBarrier   UMETA(DisplayName = "Jump Over Barrier"),
	RollUnderOverhead UMETA(DisplayName = "Roll Under Overhead")
};

class AEndlessRunnerCharacter;
class AEndlessRunnerTile;

UCLASS(Blueprintable)
class RUNNERGAME_API ARunnerMagnetCoin : public AActor
{
	GENERATED_BODY()

public:
	ARunnerMagnetCoin()
	{
		PrimaryActorTick.bCanEverTick = true;

		USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		RootComponent = Root;

		PickupTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("PickupTrigger"));
		PickupTrigger->SetupAttachment(RootComponent);
		PickupTrigger->InitSphereRadius(70.0f);
		PickupTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coin|Components")
	USphereComponent* PickupTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|Settings")
	int32 CoinValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|Settings")
	float MagnetPullSpeed = 2600.0f;

	virtual void Tick(float DeltaTime) override
	{
		Super::Tick(DeltaTime);

		if (!AttractorPawn || !IsValid(AttractorPawn) || !GetWorld()) return;

		const FVector TargetPos = AttractorPawn->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
		const FVector NextPos = FMath::VInterpConstantTo(GetActorLocation(), TargetPos, DeltaTime, MagnetPullSpeed);
		SetActorLocation(NextPos);
	}

	UFUNCTION(BlueprintCallable, Category = "Coin|Magnet")
	void PullTowardActor(AActor* TargetActor, float PullSpeedOverride = -1.0f)
	{
		if (!TargetActor || !IsValid(TargetActor)) return;
		AttractorPawn = TargetActor;
		if (PullSpeedOverride > 0.0f)
		{
			MagnetPullSpeed = PullSpeedOverride;
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Coin|Magnet")
	void ClearPull()
	{
		AttractorPawn = nullptr;
	}

private:
	UPROPERTY()
	AActor* AttractorPawn = nullptr;
};

UCLASS(Blueprintable)
class RUNNERGAME_API ARunnerPowerUpPickup : public AActor
{
	GENERATED_BODY()

public:
	ARunnerPowerUpPickup()
	{
		PrimaryActorTick.bCanEverTick = false;

		USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		RootComponent = Root;

		TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
		TriggerBox->SetupAttachment(RootComponent);
		TriggerBox->SetBoxExtent(FVector(75.0f, 75.0f, 75.0f));
		TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PowerUp|Components")
	UBoxComponent* TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PowerUp|Settings")
	ERunnerPickupKind PickupKind = ERunnerPickupKind::Magnet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PowerUp|Settings")
	float DurationSeconds = 8.5f;

protected:
	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ARunnerPowerUpPickup::OnPickupOverlap);
	}

	UFUNCTION()
	void OnPickupOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};

UCLASS(Blueprintable)
class RUNNERGAME_API ARunnerObstacle : public AActor
{
	GENERATED_BODY()

public:
	ARunnerObstacle()
	{
		PrimaryActorTick.bCanEverTick = false;

		USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		RootComponent = Root;

		HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
		HitBox->SetupAttachment(RootComponent);
		HitBox->SetBoxExtent(FVector(80.0f, 95.0f, 90.0f));
		HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

		NearMissZone = CreateDefaultSubobject<UBoxComponent>(TEXT("NearMissZone"));
		NearMissZone->SetupAttachment(RootComponent);
		NearMissZone->SetBoxExtent(FVector(140.0f, 150.0f, 150.0f));
		NearMissZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacle|Components")
	UBoxComponent* HitBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacle|Components")
	UBoxComponent* NearMissZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle|Settings")
	ERunnerObstacleKind ObstacleKind = ERunnerObstacleKind::FullLaneBarricade;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle|Settings")
	int32 NearMissBonusPoints = 25;

protected:
	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		HitBox->OnComponentBeginOverlap.AddDynamic(this, &ARunnerObstacle::OnHitBoxOverlap);
		NearMissZone->OnComponentEndOverlap.AddDynamic(this, &ARunnerObstacle::OnNearMissEndOverlap);
	}

	UFUNCTION()
	void OnHitBoxOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnNearMissEndOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

private:
	bool bHitRegistered = false;
	bool bNearMissAwarded = false;
};

UCLASS()
class RUNNERGAME_API AEndlessRunnerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEndlessRunnerCharacter()
	{
		PrimaryActorTick.bCanEverTick = true;

		GetCharacterMovement()->bOrientRotationToMovement = false;
		GetCharacterMovement()->MaxWalkSpeed = BaseRunSpeed;
		GetCharacterMovement()->JumpZVelocity = 710.0f;
		GetCharacterMovement()->GravityScale = 1.72f;
		GetCharacterMovement()->AirControl = 0.48f;
		GetCharacterMovement()->FallingLateralFriction = 0.0f;

		StandingHalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
		if (StandingHalfHeight <= 0.0f)
		{
			StandingHalfHeight = 88.0f;
		}
		RollingHalfHeight = StandingHalfHeight * 0.45f;
	}

	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		ResetRunnerState(true);
	}

	virtual void Tick(float DeltaTime) override
	{
		Super::Tick(DeltaTime);
		if (bIsDead) return;

		UpdateSpeedAndScore(DeltaTime);
		UpdateComboTimer(DeltaTime);
		UpdatePowerUpTimers(DeltaTime);
		ProcessBufferedAction(DeltaTime);
		PullNearbyCoinsIfMagnetActive();
		UpdateLaneAndForwardMovement(DeltaTime);
	}

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override
	{
		Super::SetupPlayerInputComponent(PlayerInputComponent);

		PlayerInputComponent->BindAction("MoveLeft", IE_Pressed, this, &AEndlessRunnerCharacter::MoveLeft);
		PlayerInputComponent->BindAction("MoveRight", IE_Pressed, this, &AEndlessRunnerCharacter::MoveRight);
		PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &AEndlessRunnerCharacter::TriggerJump);
		PlayerInputComponent->BindAction("Roll", IE_Pressed, this, &AEndlessRunnerCharacter::StartRoll);
		PlayerInputComponent->BindAction("HyperDash", IE_Pressed, this, &AEndlessRunnerCharacter::ActivateHyperDashAction);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float BaseRunSpeed = 1250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float MaxRunSpeed = 2900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float SpeedIncreasePerSecond = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float LaneWidth = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float LaneSwitchInterpSpeed = 16.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float RollDuration = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Movement")
	float InputBufferWindowSeconds = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Scoring")
	float DistancePointsPerMeter = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Scoring")
	float CentimetersPerMeter = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Scoring")
	int32 BaseScoreMultiplier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Scoring")
	float ComboWindowSeconds = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|PowerUps")
	float PowerUpDefaultDuration = 8.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|PowerUps")
	float HyperDashSpeedMultiplier = 1.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|PowerUps")
	float MagnetRadius = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Revive")
	int32 MaxRevivesPerRun = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	float CurrentRunSpeed = 1250.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	ERunnerLane CurrentLane = ERunnerLane::Center;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	bool bIsRolling = false;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	bool bIsDead = false;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	float MagnetTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	float ShieldTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	float HyperDashTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|State")
	float MultiplierBoostTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Stats")
	int32 Score = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Stats")
	int32 BestScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Stats")
	int32 Coins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Stats")
	float DistanceMeters = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Combo")
	int32 ComboCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Combo")
	float ComboTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Runner|Revive")
	int32 RevivesUsedThisRun = 0;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerCoinsChanged OnCoinsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerPowerUpChanged OnPowerUpChanged;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerComboChanged OnComboChanged;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerSpeedTierChanged OnSpeedTierChanged;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerGameOver OnGameOver;

	UPROPERTY(BlueprintAssignable, Category = "Runner|Events")
	FOnRunnerRevived OnRevived;

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void MoveLeft()
	{
		if (bIsDead) return;
		if (CurrentLane == ERunnerLane::Right) SetLane(ERunnerLane::Center);
		else if (CurrentLane == ERunnerLane::Center) SetLane(ERunnerLane::Left);
		else BufferAction(ERunnerBufferedAction::MoveLeft);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void MoveRight()
	{
		if (bIsDead) return;
		if (CurrentLane == ERunnerLane::Left) SetLane(ERunnerLane::Center);
		else if (CurrentLane == ERunnerLane::Center) SetLane(ERunnerLane::Right);
		else BufferAction(ERunnerBufferedAction::MoveRight);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void TriggerJump()
	{
		if (bIsDead) return;
		if (GetCharacterMovement()->IsFalling())
		{
			BufferAction(ERunnerBufferedAction::Jump);
			return;
		}
		ExecuteJumpNow();
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void StartRoll()
	{
		if (bIsDead) return;
		if (bIsRolling)
		{
			BufferAction(ERunnerBufferedAction::Roll);
			return;
		}
		ExecuteRollNow();
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void StopRoll()
	{
		bIsRolling = false;
		GetCapsuleComponent()->SetCapsuleHalfHeight(StandingHalfHeight);
		GetWorldTimerManager().ClearTimer(RollTimerHandle);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Actions")
	void ActivateHyperDashAction()
	{
		ActivateHyperDash(-1.0f);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|PowerUps")
	void ApplyPowerUp(ERunnerPickupKind Kind, float Duration = -1.0f)
	{
		if (bIsDead) return;
		const float FinalDuration = (Duration > 0.0f) ? Duration : PowerUpDefaultDuration;

		switch (Kind)
		{
		case ERunnerPickupKind::Magnet:
			MagnetTimeRemaining = FinalDuration;
			OnPowerUpChanged.Broadcast(TEXT("Magnet"), MagnetTimeRemaining);
			break;
		case ERunnerPickupKind::Shield:
			ShieldTimeRemaining = FinalDuration;
			OnPowerUpChanged.Broadcast(TEXT("Shield"), ShieldTimeRemaining);
			break;
		case ERunnerPickupKind::HyperDash:
			ActivateHyperDash(FinalDuration * 0.65f);
			break;
		case ERunnerPickupKind::ScoreMultiplier:
			MultiplierBoostTimeRemaining = FinalDuration;
			OnPowerUpChanged.Broadcast(TEXT("Multiplier"), MultiplierBoostTimeRemaining);
			break;
		default:
			break;
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|PowerUps")
	void ActivateMagnet(float Duration = -1.0f)
	{
		ApplyPowerUp(ERunnerPickupKind::Magnet, Duration);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|PowerUps")
	void ActivateShield(float Duration = -1.0f)
	{
		ApplyPowerUp(ERunnerPickupKind::Shield, Duration);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|PowerUps")
	void ActivateHyperDash(float Duration = -1.0f)
	{
		if (bIsDead) return;
		HyperDashTimeRemaining = (Duration > 0.0f) ? Duration : (PowerUpDefaultDuration * 0.65f);
		StopRoll();
		OnPowerUpChanged.Broadcast(TEXT("HyperDash"), HyperDashTimeRemaining);
	}

	UFUNCTION(BlueprintPure, Category = "Runner|Scoring")
	int32 GetEffectiveMultiplier() const
	{
		const int32 BoostMult = (MultiplierBoostTimeRemaining > 0.0f) ? 2 : 1;
		const int32 ComboMult = 1 + (ComboCount / 5);
		return FMath::Max(1, BaseScoreMultiplier) * BoostMult * ComboMult;
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Stats")
	void CollectCoin(int32 Amount = 1)
	{
		if (bIsDead || Amount <= 0) return;
		Coins += Amount;
		RegisterComboHit(Amount * 10);
		OnCoinsChanged.Broadcast(Coins);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Combo")
	void RegisterComboHit(int32 BasePoints)
	{
		if (bIsDead) return;
		ComboCount++;
		ComboTimeRemaining = ComboWindowSeconds;
		OnComboChanged.Broadcast(ComboCount, ComboTimeRemaining);
		AddScore(BasePoints);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Stats")
	void AddScore(int32 Points)
	{
		if (bIsDead || Points <= 0) return;
		Score += Points * GetEffectiveMultiplier();
		if (Score > BestScore)
		{
			BestScore = Score;
		}
		OnScoreChanged.Broadcast(Score);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|State")
	void HandleObstacleHit(AActor* ObstacleActor)
	{
		if (bIsDead) return;

		if (HyperDashTimeRemaining > 0.0f)
		{
			if (ObstacleActor && IsValid(ObstacleActor))
			{
				ObstacleActor->Destroy();
			}
			RegisterComboHit(75);
			return;
		}

		if (ShieldTimeRemaining > 0.0f)
		{
			ShieldTimeRemaining = 0.0f;
			OnPowerUpChanged.Broadcast(TEXT("Shield"), 0.0f);
			if (ObstacleActor && IsValid(ObstacleActor))
			{
				ObstacleActor->Destroy();
			}
			return;
		}

		bIsDead = true;
		ComboCount = 0;
		ComboTimeRemaining = 0.0f;
		OnComboChanged.Broadcast(ComboCount, ComboTimeRemaining);
		StopRoll();
		ClearBufferedAction();
		GetCharacterMovement()->StopMovementImmediately();
		OnGameOver.Broadcast();
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Revive")
	bool CanRevive() const
	{
		return bIsDead && (RevivesUsedThisRun < MaxRevivesPerRun);
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|Revive")
	bool TryRevive(float InvulnerabilityShieldSeconds = 3.0f)
	{
		if (!CanRevive()) return false;

		RevivesUsedThisRun++;
		bIsDead = false;
		ClearBufferedAction();
		ActivateShield(InvulnerabilityShieldSeconds);
		GetCharacterMovement()->MaxWalkSpeed = CurrentRunSpeed;
		OnRevived.Broadcast();
		return true;
	}

	UFUNCTION(BlueprintCallable, Category = "Runner|State")
	void ResetRunnerState(bool bResetBestScore = false)
	{
		bIsDead = false;
		StopRoll();
		ClearBufferedAction();

		CurrentRunSpeed = BaseRunSpeed;
		CurrentLane = ERunnerLane::Center;
		TargetLaneY = GetLaneOffsetY(CurrentLane);

		MagnetTimeRemaining = 0.0f;
		ShieldTimeRemaining = 0.0f;
		HyperDashTimeRemaining = 0.0f;
		MultiplierBoostTimeRemaining = 0.0f;

		Score = 0;
		Coins = 0;
		DistanceMeters = 0.0f;
		ComboCount = 0;
		ComboTimeRemaining = 0.0f;
		RevivesUsedThisRun = 0;
		DistanceAccumulatorCm = 0.0f;

		if (bResetBestScore)
		{
			BestScore = 0;
		}

		const FVector Loc = GetActorLocation();
		SetActorLocation(FVector(Loc.X, TargetLaneY, Loc.Z));
		GetCharacterMovement()->MaxWalkSpeed = CurrentRunSpeed;

		OnScoreChanged.Broadcast(Score);
		OnCoinsChanged.Broadcast(Coins);
		OnComboChanged.Broadcast(ComboCount, ComboTimeRemaining);
		OnSpeedTierChanged.Broadcast(CurrentRunSpeed);
	}

	float GetLaneOffsetY(ERunnerLane Lane) const
	{
		return (static_cast<int32>(Lane) - 1) * LaneWidth;
	}

private:
	float DistanceAccumulatorCm = 0.0f;
	float TargetLaneY = 0.0f;
	float StandingHalfHeight = 88.0f;
	float RollingHalfHeight = 40.0f;
	FTimerHandle RollTimerHandle;

	ERunnerBufferedAction BufferedAction = ERunnerBufferedAction::None;
	float BufferedActionRemaining = 0.0f;

	void SetLane(ERunnerLane NewLane)
	{
		CurrentLane = NewLane;
		TargetLaneY = GetLaneOffsetY(CurrentLane);
	}

	void BufferAction(ERunnerBufferedAction Action)
	{
		BufferedAction = Action;
		BufferedActionRemaining = InputBufferWindowSeconds;
	}

	void ClearBufferedAction()
	{
		BufferedAction = ERunnerBufferedAction::None;
		BufferedActionRemaining = 0.0f;
	}

	void ExecuteJumpNow()
	{
		if (bIsRolling)
		{
			StopRoll();
		}
		Jump();
	}

	void ExecuteRollNow()
	{
		bIsRolling = true;
		GetCapsuleComponent()->SetCapsuleHalfHeight(RollingHalfHeight);

		if (GetCharacterMovement()->IsFalling())
		{
			GetCharacterMovement()->Velocity.Z = FMath::Min(GetCharacterMovement()->Velocity.Z, -780.0f);
		}

		GetWorldTimerManager().SetTimer(RollTimerHandle, this, &AEndlessRunnerCharacter::StopRoll, RollDuration, false);
	}

	void ProcessBufferedAction(float DeltaTime)
	{
		if (BufferedAction == ERunnerBufferedAction::None) return;

		BufferedActionRemaining -= DeltaTime;
		if (BufferedActionRemaining <= 0.0f)
		{
			ClearBufferedAction();
			return;
		}

		if (BufferedAction == ERunnerBufferedAction::Jump && !GetCharacterMovement()->IsFalling())
		{
			ClearBufferedAction();
			ExecuteJumpNow();
		}
		else if (BufferedAction == ERunnerBufferedAction::Roll && !bIsRolling)
		{
			ClearBufferedAction();
			ExecuteRollNow();
		}
		else if (BufferedAction == ERunnerBufferedAction::MoveLeft && CurrentLane != ERunnerLane::Left)
		{
			ClearBufferedAction();
			MoveLeft();
		}
		else if (BufferedAction == ERunnerBufferedAction::MoveRight && CurrentLane != ERunnerLane::Right)
		{
			ClearBufferedAction();
			MoveRight();
		}
	}

	void UpdateSpeedAndScore(float DeltaTime)
	{
		const float PreviousSpeed = CurrentRunSpeed;
		CurrentRunSpeed = FMath::Min(MaxRunSpeed, CurrentRunSpeed + SpeedIncreasePerSecond * DeltaTime);
		if (!FMath::IsNearlyEqual(PreviousSpeed, CurrentRunSpeed, 1.0f))
		{
			OnSpeedTierChanged.Broadcast(CurrentRunSpeed);
		}

		const float EffectiveSpeed = (HyperDashTimeRemaining > 0.0f)
			? CurrentRunSpeed * HyperDashSpeedMultiplier
			: CurrentRunSpeed;
		GetCharacterMovement()->MaxWalkSpeed = EffectiveSpeed;

		const float StepCm = EffectiveSpeed * DeltaTime;
		DistanceAccumulatorCm += StepCm;
		const float MetersPassed = DistanceAccumulatorCm / FMath::Max(1.0f, CentimetersPerMeter);
		if (MetersPassed >= 1.0f)
		{
			const int32 WholeMeters = FMath::FloorToInt(MetersPassed);
			DistanceAccumulatorCm -= WholeMeters * CentimetersPerMeter;
			DistanceMeters += WholeMeters;
			AddScore(FMath::RoundToInt(WholeMeters * DistancePointsPerMeter));
		}
	}

	void UpdateComboTimer(float DeltaTime)
	{
		if (ComboCount <= 0) return;

		ComboTimeRemaining -= DeltaTime;
		if (ComboTimeRemaining <= 0.0f)
		{
			ComboCount = 0;
			ComboTimeRemaining = 0.0f;
			OnComboChanged.Broadcast(ComboCount, ComboTimeRemaining);
		}
		else
		{
			OnComboChanged.Broadcast(ComboCount, ComboTimeRemaining);
		}
	}

	void UpdatePowerUpTimers(float DeltaTime)
	{
		if (MagnetTimeRemaining > 0.0f)
		{
			MagnetTimeRemaining = FMath::Max(0.0f, MagnetTimeRemaining - DeltaTime);
			OnPowerUpChanged.Broadcast(TEXT("Magnet"), MagnetTimeRemaining);
		}
		if (ShieldTimeRemaining > 0.0f)
		{
			ShieldTimeRemaining = FMath::Max(0.0f, ShieldTimeRemaining - DeltaTime);
			OnPowerUpChanged.Broadcast(TEXT("Shield"), ShieldTimeRemaining);
		}
		if (HyperDashTimeRemaining > 0.0f)
		{
			HyperDashTimeRemaining = FMath::Max(0.0f, HyperDashTimeRemaining - DeltaTime);
			OnPowerUpChanged.Broadcast(TEXT("HyperDash"), HyperDashTimeRemaining);
		}
		if (MultiplierBoostTimeRemaining > 0.0f)
		{
			MultiplierBoostTimeRemaining = FMath::Max(0.0f, MultiplierBoostTimeRemaining - DeltaTime);
			OnPowerUpChanged.Broadcast(TEXT("Multiplier"), MultiplierBoostTimeRemaining);
		}
	}

	void PullNearbyCoinsIfMagnetActive()
	{
		if (MagnetTimeRemaining <= 0.0f || !GetWorld()) return;

		const FVector Origin = GetActorLocation();
		const float RadiusSq = MagnetRadius * MagnetRadius;

		for (TActorIterator<ARunnerMagnetCoin> It(GetWorld()); It; ++It)
		{
			ARunnerMagnetCoin* Coin = *It;
			if (!Coin || !IsValid(Coin)) continue;

			if (FVector::DistSquared(Origin, Coin->GetActorLocation()) <= RadiusSq)
			{
				Coin->PullTowardActor(this);
			}
		}
	}

	void UpdateLaneAndForwardMovement(float DeltaTime)
	{
		AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);

		FVector CurrentLoc = GetActorLocation();
		const float NewY = FMath::FInterpTo(CurrentLoc.Y, TargetLaneY, DeltaTime, LaneSwitchInterpSpeed);
		SetActorLocation(FVector(CurrentLoc.X, NewY, CurrentLoc.Z));
	}
};

inline void ARunnerPowerUpPickup::OnPickupOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (AEndlessRunnerCharacter* Runner = Cast<AEndlessRunnerCharacter>(OtherActor))
	{
		Runner->ApplyPowerUp(PickupKind, DurationSeconds);
		Destroy();
	}
}

inline void ARunnerObstacle::OnHitBoxOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bHitRegistered) return;
	if (AEndlessRunnerCharacter* Runner = Cast<AEndlessRunnerCharacter>(OtherActor))
	{
		bHitRegistered = true;
		Runner->HandleObstacleHit(this);
	}
}

inline void ARunnerObstacle::OnNearMissEndOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (bHitRegistered || bNearMissAwarded) return;
	if (AEndlessRunnerCharacter* Runner = Cast<AEndlessRunnerCharacter>(OtherActor))
	{
		if (!Runner->bIsDead)
		{
			bNearMissAwarded = true;
			Runner->RegisterComboHit(NearMissBonusPoints);
		}
	}
}

UCLASS()
class RUNNERGAME_API AEndlessRunnerTile : public AActor
{
	GENERATED_BODY()

public:
	AEndlessRunnerTile()
	{
		PrimaryActorTick.bCanEverTick = false;

		USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		RootComponent = Root;

		AttachPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("AttachPoint"));
		AttachPoint->SetupAttachment(RootComponent);

		ExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitTrigger"));
		ExitTrigger->SetupAttachment(RootComponent);
		ExitTrigger->SetBoxExtent(FVector(60.0f, 450.0f, 220.0f));
		ExitTrigger->SetCollisionProfileName(TEXT("Trigger"));
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile|Components")
	UArrowComponent* AttachPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile|Components")
	UBoxComponent* ExitTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Layout")
	float TileLengthX = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Layout")
	float PickupSpawnHeightZ = 90.0f;

	UFUNCTION(BlueprintCallable, Category = "Tile")
	FTransform GetNextAttachTransform() const
	{
		if (AttachPoint)
		{
			return AttachPoint->GetComponentTransform();
		}
		return GetActorTransform().GetTranslated(FVector(TileLengthX, 0.0f, 0.0f));
	}

protected:
	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		ExitTrigger->OnComponentBeginOverlap.AddDynamic(this, &AEndlessRunnerTile::OnExitTriggered);
	}

	UFUNCTION()
	void OnExitTriggered(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult)
	{
		if (bTriggered || !Cast<AEndlessRunnerCharacter>(OtherActor)) return;
		bTriggered = true;

		OnTileExited.Broadcast(this);

		FTimerHandle CleanupHandle;
		GetWorldTimerManager().SetTimer(CleanupHandle, this, &AEndlessRunnerTile::DestroyTile, 2.5f, false);
	}

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTileExited, AEndlessRunnerTile*, ExitedTile);

	UPROPERTY(BlueprintAssignable, Category = "Tile|Events")
	FOnTileExited OnTileExited;

private:
	bool bTriggered = false;

	void DestroyTile()
	{
		Destroy();
	}
};

UCLASS()
class RUNNERGAME_API AEndlessRunnerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEndlessRunnerGameMode()
	{
		DefaultPawnClass = AEndlessRunnerCharacter::StaticClass();
	}

	virtual void BeginPlay() override
	{
		Super::BeginPlay();

		FTransform NextTransform = FTransform::Identity;
		for (int32 i = 0; i < InitialTilesCount; ++i)
		{
			AEndlessRunnerTile* Spawned = SpawnTrackTile(NextTransform, i < SafeStartTilesCount);
			if (Spawned)
			{
				NextTransform = Spawned->GetNextAttachTransform();
			}
			else
			{
				NextTransform.AddToTranslation(FVector(3200.0f, 0.0f, 0.0f));
			}
		}
		FrontierTransform = NextTransform;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	TArray<TSubclassOf<AEndlessRunnerTile>> TileClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	TArray<TSubclassOf<ARunnerObstacle>> ObstacleClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	TSubclassOf<ARunnerMagnetCoin> CoinActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	TArray<TSubclassOf<ARunnerPowerUpPickup>> PowerUpClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	int32 InitialTilesCount = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	int32 SafeStartTilesCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	float LaneSpacingY = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Spawner")
	float PowerUpSpawnChance = 0.25f;

	UFUNCTION(BlueprintCallable, Category = "Runner|Spawner")
	AEndlessRunnerTile* SpawnTrackTile(const FTransform& SpawnTransform, bool bSafeTile = false)
	{
		if (TileClasses.Num() == 0 || !GetWorld()) return nullptr;

		const int32 Index = FMath::RandRange(0, TileClasses.Num() - 1);
		TSubclassOf<AEndlessRunnerTile> ChosenClass = TileClasses[Index];
		if (!ChosenClass) return nullptr;

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AEndlessRunnerTile* Tile = GetWorld()->SpawnActor<AEndlessRunnerTile>(ChosenClass, SpawnTransform, Params);
		if (Tile)
		{
			Tile->OnTileExited.AddDynamic(this, &AEndlessRunnerGameMode::HandleTileExited);
			if (!bSafeTile)
			{
				PopulateTilePatterns(Tile);
			}
		}
		return Tile;
	}

private:
	FTransform FrontierTransform = FTransform::Identity;
	int32 SpawnedTileCounter = 0;

	UFUNCTION()
	void HandleTileExited(AEndlessRunnerTile* ExitedTile)
	{
		AEndlessRunnerTile* NextTile = SpawnTrackTile(FrontierTransform, false);
		if (NextTile)
		{
			FrontierTransform = NextTile->GetNextAttachTransform();
		}
		else
		{
			FrontierTransform.AddToTranslation(FVector(3200.0f, 0.0f, 0.0f));
		}
	}

	void PopulateTilePatterns(AEndlessRunnerTile* Tile)
	{
		if (!Tile || !GetWorld()) return;

		SpawnedTileCounter++;
		const FVector Origin = Tile->GetActorLocation();
		const int32 BlockedLane = FMath::RandRange(0, 2);

		if (ObstacleClasses.Num() > 0)
		{
			const int32 ObsIdx = FMath::RandRange(0, ObstacleClasses.Num() - 1);
			if (TSubclassOf<ARunnerObstacle> ObsClass = ObstacleClasses[ObsIdx])
			{
				const float ObsX = Origin.X + Tile->TileLengthX * 0.45f;
				const float ObsY = (BlockedLane - 1) * LaneSpacingY;

				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				ARunnerObstacle* Obs = GetWorld()->SpawnActor<ARunnerObstacle>(ObsClass, FVector(ObsX, ObsY, Origin.Z + 75.0f), FRotator::ZeroRotator, Params);
				if (Obs)
				{
					Obs->AttachToActor(Tile, FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}

		if (SpawnedTileCounter > 8 && FMath::FRand() < 0.45f && ObstacleClasses.Num() > 0)
		{
			const int32 SecondLane = (BlockedLane + 1) % 3;
			const int32 ObsIdx2 = FMath::RandRange(0, ObstacleClasses.Num() - 1);
			if (TSubclassOf<ARunnerObstacle> ObsClass2 = ObstacleClasses[ObsIdx2])
			{
				const float ObsX2 = Origin.X + Tile->TileLengthX * 0.78f;
				const float ObsY2 = (SecondLane - 1) * LaneSpacingY;

				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				ARunnerObstacle* Obs2 = GetWorld()->SpawnActor<ARunnerObstacle>(ObsClass2, FVector(ObsX2, ObsY2, Origin.Z + 75.0f), FRotator::ZeroRotator, Params);
				if (Obs2)
				{
					Obs2->AttachToActor(Tile, FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}

		if (CoinActorClass)
		{
			int32 CoinLane = (BlockedLane + 2) % 3;
			const float CoinY = (CoinLane - 1) * LaneSpacingY;
			const int32 PatternMode = SpawnedTileCounter % 3;

			for (int32 i = 0; i < 6; ++i)
			{
				const float CoinX = Origin.X + 550.0f + (i * 220.0f);
				float ArcOffsetZ = 0.0f;
				if (PatternMode == 1)
				{
					ArcOffsetZ = FMath::Sin((i / 5.0f) * PI) * 140.0f;
				}

				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				ARunnerMagnetCoin* Coin = GetWorld()->SpawnActor<ARunnerMagnetCoin>(
					CoinActorClass,
					FVector(CoinX, CoinY, Origin.Z + Tile->PickupSpawnHeightZ + ArcOffsetZ),
					FRotator::ZeroRotator,
					Params
				);
				if (Coin)
				{
					Coin->AttachToActor(Tile, FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}

		if (PowerUpClasses.Num() > 0 && FMath::FRand() < PowerUpSpawnChance)
		{
			const int32 PowerLane = (BlockedLane + 1) % 3;
			const int32 PowerIdx = FMath::RandRange(0, PowerUpClasses.Num() - 1);
			if (TSubclassOf<ARunnerPowerUpPickup> PowerClass = PowerUpClasses[PowerIdx])
			{
				const float PowerX = Origin.X + Tile->TileLengthX * 0.25f;
				const float PowerY = (PowerLane - 1) * LaneSpacingY;

				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				ARunnerPowerUpPickup* PowerActor = GetWorld()->SpawnActor<ARunnerPowerUpPickup>(
					PowerClass,
					FVector(PowerX, PowerY, Origin.Z + Tile->PickupSpawnHeightZ + 20.0f),
					FRotator::ZeroRotator,
					Params
				);
				if (PowerActor)
				{
					PowerActor->AttachToActor(Tile, FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}
	}
};
