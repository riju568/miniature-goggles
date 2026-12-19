#include "RunnerSingleFile.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunnerCoinsChanged, int32, NewCoins);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunnerScoreChanged, int32, NewScore);

UCLASS()
class YOURGAME_API ARunnerGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARunnerGameMode() { PrimaryActorTick.bCanEverTick = false; }
    UPROPERTY(BlueprintReadOnly, Category = "Runner|State") int32 Coins = 0;
    UPROPERTY(BlueprintReadOnly, Category = "Runner|State") int32 Score = 0;
    UPROPERTY(BlueprintReadOnly, Category = "Runner|State") bool bGameOver = false;
    UPROPERTY(BlueprintAssignable, Category = "Runner|Events") FOnRunnerCoinsChanged OnCoinsChanged;
    UPROPERTY(BlueprintAssignable, Category = "Runner|Events") FOnRunnerScoreChanged OnScoreChanged;
    UFUNCTION(BlueprintCallable, Category = "Runner|State") void AddCoin(int32 Amount = 1) { if (bGameOver) return; Coins += Amount; OnCoinsChanged.Broadcast(Coins); }
    UFUNCTION(BlueprintCallable, Category = "Runner|State") void UpdateDistanceScore(int32 Meters) { if (bGameOver) return; Score = Meters + (Coins * 10); OnScoreChanged.Broadcast(Score); }
    UFUNCTION(BlueprintCallable, Category = "Runner|State") void TriggerGameOver() { if (bGameOver) return; bGameOver = true; FTimerHandle RestartTimer; GetWorldTimerManager().SetTimer(RestartTimer, this, &ARunnerGameMode::RestartLevel, 1.75f, false); }
    UFUNCTION(BlueprintCallable, Category = "Runner|State") void RestartLevel() { UGameplayStatics::OpenLevel(this, FName(*GetWorld()->GetName()), false); }
};

UENUM(BlueprintType)
enum class ERunnerPropType : uint8 { Coin, LowBarrier, HighBarrier, ShieldPickup, MagnetPickup, BoostPickup };

UCLASS()
class YOURGAME_API ARunnerProp : public AActor
{
    GENERATED_BODY()
public:
    ARunnerProp()
    {
        PrimaryActorTick.bCanEverTick = true;
        HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
        RootComponent = HitBox;
        HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
        HitBox->OnComponentBeginOverlap.AddDynamic(this, &ARunnerProp::HandleOverlap);
        Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (CubeAsset.Succeeded()) { Mesh->SetStaticMesh(CubeAsset.Object); }
    }

    virtual void Tick(float DeltaTime) override;

    void SetupProp(ERunnerPropType InType, const FVector& BaseLocation)
    {
        PropType = InType;
        SetActorHiddenInGame(false);
        SetActorEnableCollision(true);
        SetActorRotation(FRotator::ZeroRotator);
        if (PropType == ERunnerPropType::Coin)
        {
            SetActorLocation(BaseLocation + FVector(0.f, 0.f, 65.f));
            HitBox->SetBoxExtent(FVector(42.f, 42.f, 42.f));
            HitBox->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.45f));
        }
        else if (PropType == ERunnerPropType::HighBarrier)
        {
            SetActorLocation(BaseLocation);
            HitBox->SetBoxExtent(FVector(42.f, 105.f, 55.f));
            HitBox->SetRelativeLocation(FVector(0.f, 0.f, 145.f));
            Mesh->SetRelativeLocation(FVector(0.f, 0.f, 145.f));
            Mesh->SetRelativeScale3D(FVector(0.8f, 2.1f, 1.1f));
        }
        else if (PropType == ERunnerPropType::ShieldPickup || PropType == ERunnerPropType::MagnetPickup || PropType == ERunnerPropType::BoostPickup)
        {
            SetActorLocation(BaseLocation + FVector(0.f, 0.f, 80.f));
            HitBox->SetBoxExtent(FVector(50.f, 50.f, 50.f));
            HitBox->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.75f));
        }
        else
        {
            SetActorLocation(BaseLocation + FVector(0.f, 0.f, 55.f));
            HitBox->SetBoxExtent(FVector(42.f, 105.f, 55.f));
            HitBox->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeLocation(FVector::ZeroVector);
            Mesh->SetRelativeScale3D(FVector(0.8f, 2.1f, 1.1f));
        }
    }

    void DeactivateProp() { SetActorHiddenInGame(true); SetActorEnableCollision(false); }

private:
    UPROPERTY(VisibleAnywhere) UBoxComponent* HitBox;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Mesh;
    ERunnerPropType PropType = ERunnerPropType::Coin;
    UFUNCTION() void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};

UCLASS()
class YOURGAME_API ARunnerTileManager : public AActor
{
    GENERATED_BODY()
public:
    ARunnerTileManager() { PrimaryActorTick.bCanEverTick = true; }
    UPROPERTY(EditAnywhere, Category = "Runner|Track") int32 TilePoolCount = 14;
    UPROPERTY(EditAnywhere, Category = "Runner|Track") float TileLength = 1000.f;
    UPROPERTY(EditAnywhere, Category = "Runner|Track") float LaneSpacing = 260.f;

protected:
    virtual void BeginPlay() override { Super::BeginPlay(); BuildPool(); }
    virtual void Tick(float DeltaTime) override { Super::Tick(DeltaTime); APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0); if (!Player || Tiles.Num() == 0) return; if (Player->GetActorLocation().X - Tiles[0]->GetActorLocation().X > TileLength * 1.5f) { RecycleFrontTile(); } }

private:
    float NextTileX = 0.f;
    int32 RecycledCount = 0;
    UPROPERTY() TArray<AStaticMeshActor*> Tiles;
    UPROPERTY() TArray<ARunnerProp*> Props;

    void BuildPool()
    {
        UStaticMesh* CubeAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        for (int32 i = 0; i < TilePoolCount; ++i)
        {
            AStaticMeshActor* Tile = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(NextTileX, 0.f, -50.f), FRotator::ZeroRotator);
            if (Tile && CubeAsset) { Tile->GetStaticMeshComponent()->SetStaticMesh(CubeAsset); Tile->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); Tile->SetActorScale3D(FVector(TileLength / 100.f, 9.6f, 1.f)); Tiles.Add(Tile); }
            ARunnerProp* Prop = GetWorld()->SpawnActor<ARunnerProp>(FVector(NextTileX, 0.f, 0.f), FRotator::ZeroRotator);
            if (Prop) { PopulateProp(Prop, NextTileX, i < 3); Props.Add(Prop); }
            NextTileX += TileLength;
        }
    }

    void RecycleFrontTile()
    {
        AStaticMeshActor* FrontTile = Tiles[0];
        Tiles.RemoveAt(0);
        FrontTile->SetActorLocation(FVector(NextTileX, 0.f, -50.f));
        Tiles.Add(FrontTile);
        ARunnerProp* FrontProp = Props[0];
        Props.RemoveAt(0);
        RecycledCount++;
        PopulateProp(FrontProp, NextTileX, false);
        Props.Add(FrontProp);
        NextTileX += TileLength;
    }

    void PopulateProp(ARunnerProp* Prop, float XPos, bool bSafeStart)
    {
        if (bSafeStart) { Prop->DeactivateProp(); return; }
        const int32 LaneOffset = FMath::RandRange(-1, 1);
        const FVector SpawnPos(XPos + FMath::FRandRange(-200.f, 200.f), LaneOffset * LaneSpacing, 0.f);
        const float Roll = FMath::FRand();
        if (RecycledCount % 3 == 0 || Roll < 0.40f) { Prop->SetupProp(ERunnerPropType::Coin, SpawnPos); }
        else if (Roll < 0.48f) { Prop->SetupProp(ERunnerPropType::ShieldPickup, SpawnPos); }
        else if (Roll < 0.56f) { Prop->SetupProp(ERunnerPropType::MagnetPickup, SpawnPos); }
        else if (Roll < 0.64f) { Prop->SetupProp(ERunnerPropType::BoostPickup, SpawnPos); }
        else if (Roll < 0.82f) { Prop->SetupProp(ERunnerPropType::LowBarrier, SpawnPos); }
        else { Prop->SetupProp(ERunnerPropType::HighBarrier, SpawnPos); }
    }
};

UCLASS()
class YOURGAME_API ARunnerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ARunnerCharacter()
    {
        PrimaryActorTick.bCanEverTick = true;
        GetCapsuleComponent()->InitCapsuleSize(40.f, 96.f);
        BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
        BodyMesh->SetupAttachment(RootComponent);
        BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (CubeAsset.Succeeded()) { BodyMesh->SetStaticMesh(CubeAsset.Object); BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.55f)); }
        UCharacterMovementComponent* MoveComp = GetCharacterMovement();
        MoveComp->GravityScale = 2.8f;
        MoveComp->JumpZVelocity = 980.f;
        MoveComp->AirControl = 0.35f;
        MoveComp->MaxWalkSpeed = BaseSpeed;
        CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
        CameraBoom->SetupAttachment(RootComponent);
        CameraBoom->TargetArmLength = 540.f;
        CameraBoom->SocketOffset = FVector(0.f, 0.f, 230.f);
        CameraBoom->bUsePawnControlRotation = false;
        CameraBoom->bEnableCameraLag = true;
        CameraBoom->CameraLagSpeed = 12.f;
        CameraBoom->SetRelativeRotation(FRotator(-17.f, 0.f, 0.f));
        FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
        FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
        FollowCamera->FieldOfView = BaseFOV;
    }

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Runner|Input") UInputMappingContext* InputMapping;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Runner|Input") UInputAction* MoveLaneAction;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Runner|Input") UInputAction* JumpAction;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Runner|Input") UInputAction* SlideAction;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float BaseSpeed = 1250.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float MaxSpeed = 3100.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float SpeedAcceleration = 28.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float LaneSpacing = 260.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float LaneInterpSpeed = 16.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Tuning") float SlideSeconds = 0.65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Camera") float BaseFOV = 90.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runner|Camera") float MaxFOV = 108.f;
    UPROPERTY(BlueprintReadOnly, Category = "Runner|PowerUps") bool bHasShield = false;
    UPROPERTY(BlueprintReadOnly, Category = "Runner|PowerUps") bool bIsBoosting = false;
    UPROPERTY(BlueprintReadOnly, Category = "Runner|PowerUps") int32 ScoreMultiplier = 1;

    float MagnetTimer = 0.f;
    float BoostTimer = 0.f;
    float DistanceCm = 0.f;
    int32 CurrentBiomeIndex = 0;

    void ActivateShield() { bHasShield = true; BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.7f)); }
    void BreakShield() { bHasShield = false; BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.55f)); FollowCamera->FieldOfView = BaseFOV - 6.f; }
    void ActivateMagnet(float Duration) { MagnetTimer = Duration; }
    void ActivateBoost(float Duration) { bIsBoosting = true; BoostTimer = Duration; ScoreMultiplier = 2; }

protected:
    virtual void BeginPlay() override
    {
        Super::BeginPlay();
        CurrentSpeed = BaseSpeed;
        TargetY = 0.f;
        if (APlayerController* PC = Cast<APlayerController>(Controller)) { if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer())) { if (InputMapping) { Sub->AddMappingContext(InputMapping, 0); } } }
        if (!UGameplayStatics::GetActorOfClass(GetWorld(), ARunnerTileManager::StaticClass())) { GetWorld()->SpawnActor<ARunnerTileManager>(FVector::ZeroVector, FRotator::ZeroRotator); }
    }

    virtual void Tick(float DeltaTime) override
    {
        Super::Tick(DeltaTime);
        ARunnerGameMode* GM = Cast<ARunnerGameMode>(GetWorld()->GetAuthGameMode());
        if (GM && GM->bGameOver) return;
        if (GetCharacterMovement()->IsMovingOnGround()) { CoyoteTimer = CoyoteDuration; } else { CoyoteTimer = FMath::Max(0.f, CoyoteTimer - DeltaTime); }
        if (JumpBufferTimer > 0.f) { JumpBufferTimer = FMath::Max(0.f, JumpBufferTimer - DeltaTime); TryConsumeBufferedJump(); }
        if (MagnetTimer > 0.f) { MagnetTimer = FMath::Max(0.f, MagnetTimer - DeltaTime); }
        if (BoostTimer > 0.f) { BoostTimer = FMath::Max(0.f, BoostTimer - DeltaTime); CurrentSpeed = MaxSpeed * 1.25f; if (BoostTimer <= 0.f) { bIsBoosting = false; ScoreMultiplier = 1; } } else { CurrentSpeed = FMath::Min(CurrentSpeed + SpeedAcceleration * DeltaTime, MaxSpeed); }
        GetCharacterMovement()->MaxWalkSpeed = CurrentSpeed;
        const float SpeedAlpha = FMath::GetMappedRangeValueClamped(FVector2D(BaseSpeed, MaxSpeed), FVector2D(0.f, 1.f), CurrentSpeed);
        FollowCamera->FieldOfView = FMath::FInterpTo(FollowCamera->FieldOfView, FMath::Lerp(BaseFOV, MaxFOV, SpeedAlpha), DeltaTime, 6.f);
        AddMovementInput(FVector::ForwardVector, 1.f);
        const FVector Loc = GetActorLocation();
        const float NewY = FMath::FInterpTo(Loc.Y, TargetY, DeltaTime, LaneInterpSpeed);
        const float LaneDelta = (TargetY - NewY) / FMath::Max(LaneSpacing, 1.f);
        SetActorLocation(FVector(Loc.X, NewY, Loc.Z));
        BodyMesh->SetRelativeRotation(FRotator(LaneDelta * -14.f, 0.f, 0.f));
        DistanceCm += CurrentSpeed * DeltaTime;
        const int32 Meters = FMath::FloorToInt(DistanceCm / 100.f);
        const int32 NewBiome = (Meters / 500) % 4;
        if (NewBiome != CurrentBiomeIndex) { CurrentBiomeIndex = NewBiome; }
        if (GM) { GM->UpdateDistanceScore(Meters); }
    }

    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override
    {
        Super::SetupPlayerInputComponent(PlayerInputComponent);
        if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
        {
            if (MoveLaneAction) EIC->BindAction(MoveLaneAction, ETriggerEvent::Started, this, &ARunnerCharacter::InputMoveLane);
            if (JumpAction) EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ARunnerCharacter::InputJump);
            if (SlideAction) EIC->BindAction(SlideAction, ETriggerEvent::Started, this, &ARunnerCharacter::InputSlide);
        }
    }

private:
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* BodyMesh;
    UPROPERTY(VisibleAnywhere) USpringArmComponent* CameraBoom;
    UPROPERTY(VisibleAnywhere) UCameraComponent* FollowCamera;
    int32 LaneIndex = 1;
    float TargetY = 0.f;
    float CurrentSpeed = 1250.f;
    bool bSliding = false;
    const float CoyoteDuration = 0.12f;
    float CoyoteTimer = 0.f;
    const float JumpBufferDuration = 0.18f;
    float JumpBufferTimer = 0.f;
    FTimerHandle SlideTimer;

    void InputMoveLane(const FInputActionValue& Value) { const float Dir = Value.Get<float>(); if (Dir < -0.5f && LaneIndex > 0) LaneIndex--; else if (Dir > 0.5f && LaneIndex < 2) LaneIndex++; TargetY = (LaneIndex - 1) * LaneSpacing; }
    void InputJump() { JumpBufferTimer = JumpBufferDuration; TryConsumeBufferedJump(); }
    void TryConsumeBufferedJump() { if (JumpBufferTimer <= 0.f) return; if (GetCharacterMovement()->IsMovingOnGround() || CoyoteTimer > 0.f) { if (bSliding) EndSlide(); JumpBufferTimer = 0.f; CoyoteTimer = 0.f; Jump(); } }
    void InputSlide() { if (!GetCharacterMovement()->IsMovingOnGround()) { GetCharacterMovement()->Velocity.Z = FMath::Min(GetCharacterMovement()->Velocity.Z, -1200.f); } bSliding = true; GetCapsuleComponent()->SetCapsuleHalfHeight(48.f); BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.78f)); GetWorldTimerManager().SetTimer(SlideTimer, this, &ARunnerCharacter::EndSlide, SlideSeconds, false); }
    void EndSlide() { bSliding = false; GetCapsuleComponent()->SetCapsuleHalfHeight(96.f); BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.55f)); }
};

void ARunnerProp::Tick(float DeltaTime)
{
    if (IsHidden()) return;
    if (PropType == ERunnerPropType::Coin || PropType == ERunnerPropType::ShieldPickup || PropType == ERunnerPropType::MagnetPickup || PropType == ERunnerPropType::BoostPickup) { AddActorLocalRotation(FRotator(0.f, 180.f * DeltaTime, 0.f)); }
    if (PropType == ERunnerPropType::Coin)
    {
        if (ARunnerCharacter* Runner = Cast<ARunnerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
        {
            if (Runner->MagnetTimer > 0.f)
            {
                const float DistSq = FVector::DistSquared(GetActorLocation(), Runner->GetActorLocation());
                if (DistSq < FMath::Square(900.f)) { SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Runner->GetActorLocation(), DeltaTime, 2800.f)); }
            }
        }
    }
}

void ARunnerProp::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    ARunnerCharacter* Runner = Cast<ARunnerCharacter>(OtherActor);
    if (!Runner) return;
    if (ARunnerGameMode* GM = Cast<ARunnerGameMode>(GetWorld()->GetAuthGameMode()))
    {
        switch (PropType)
        {
        case ERunnerPropType::Coin: GM->AddCoin(1 * Runner->ScoreMultiplier); DeactivateProp(); break;
        case ERunnerPropType::ShieldPickup: Runner->ActivateShield(); DeactivateProp(); break;
        case ERunnerPropType::MagnetPickup: Runner->ActivateMagnet(6.0f); DeactivateProp(); break;
        case ERunnerPropType::BoostPickup: Runner->ActivateBoost(4.0f); DeactivateProp(); break;
        default:
            if (Runner->bIsBoosting) { DeactivateProp(); GM->UpdateDistanceScore(FMath::FloorToInt(Runner->DistanceCm / 100.f) + 25); }
            else if (Runner->bHasShield) { Runner->BreakShield(); DeactivateProp(); }
            else { GM->TriggerGameOver(); }
            break;
        }
    }
}
