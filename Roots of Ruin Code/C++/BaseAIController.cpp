// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseAIController.h"

#include "BaseAIBehavior.h"
#include "LightDetection.h"
#include "ShapeShiftPlayerCharacter.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AIPerceptionTypes.h"
#include "GameFramework/CharacterMovementComponent.h"


ABaseAIController::ABaseAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 1200.0f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;

	AIPerceptionComponent->ConfigureSense(*HearingConfig);
	AIPerceptionComponent->SetDominantSense(UAISense_Hearing::StaticClass());
}

void ABaseAIController::BeginPlay()
{
	Super::BeginPlay();
	
	ControlledEnemy = Cast<ABaseAIBehavior>(GetPawn());
	TargetPlayer = UGameplayStatics::GetPlayerPawn(GetWorld(),0);
	
	if (ControlledEnemy && HearingConfig)
	{
		HearingConfig->HearingRange = ControlledEnemy->HearingRange;
		AIPerceptionComponent->RequestStimuliListenerUpdate();
	}

	if (AIPerceptionComponent)
	{
		AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(
			this,
			&ABaseAIController::HandleTargetPerceptionUpdated
		);
	}
	
	SetState(EEnemyAIState::Idle);
}

void ABaseAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	switch (CurrentState)
	{
	case EEnemyAIState::Idle:
		TickIdle(DeltaTime);
		break;

	case EEnemyAIState::InvestigateSound:
		TickInvestigateSound(DeltaTime);
		break;

	case EEnemyAIState::ChasePlayer:
		TickChasePlayer(DeltaTime);
		break;

	case EEnemyAIState::Attack:
		TickAttack(DeltaTime);
		break;

	case EEnemyAIState::ReturnToPosition:
		TickReturnToPosition(DeltaTime);
		break;

	default:
		break;
	}
	
	DrawDebugSight();
	DebugPrintCurrentSpeed(DeltaTime);
}

void ABaseAIController::SetState(EEnemyAIState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}
	
	const EEnemyAIState OldState = CurrentState;
	CurrentState = NewState;
	
	ApplyMovementSpeedForState(CurrentState);
	
	if (CurrentState == EEnemyAIState::Attack)
	{
		TimeSinceLastAttack = 0.0f;
	}
	
	if (CurrentState == EEnemyAIState::ChasePlayer)
	{
		TimeSinceLastSawPlayer = 0.0f;
	}
	
	BP_OnStateChanged(OldState, NewState);
	
	UE_LOG(LogTemp, Log, TEXT("Enemy State Changed From %s to %s"), *UEnum::GetValueAsString(OldState), *UEnum::GetValueAsString(NewState));
}

void ABaseAIController::TickIdle(float DeltaTime)
{
	if (!ControlledEnemy)
	{
		return;
	}
	
	if (ControlledEnemy->bUseNormalSightDetection && CanDetectPlayer())
	{
		if (TargetPlayer)
		{
			LastKnownPlayerPosition = TargetPlayer->GetActorLocation();
			bHasLastKnownPlayerPosition = true;
		}
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
	
	if (ControlledEnemy->IdleMode == EEnemyIdleMode::Patrol)
	{
		TickPatrolIdle(DeltaTime);
	}
}

void ABaseAIController::TickInvestigateSound(float DeltaTime)
{
	if (!ControlledEnemy)
	{
		return;
	}
	
	if (ControlledEnemy->bUseNormalSightDetection && CanDetectPlayer())
	{
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
	
	if (UCharacterMovementComponent* Movement = ControlledEnemy->GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = ControlledEnemy->InvestigationSpeed;
	}
	
	MoveToLocation(InvestigationLocation, ControlledEnemy->AcceptanceRadius, true, true, false);
	
	const float DistanceToInvestigationLocation = FVector::Dist2D(
	ControlledEnemy->GetActorLocation(),
	InvestigationLocation
	);
	
	ForceReset -= DeltaTime;
	
	if (ForceReset <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Investigation timed out"));
		StopMovement();
		FinishInvestigation();
		return;
	}
	
	if (DistanceToInvestigationLocation <= ControlledEnemy->AcceptanceRadius)
	{
		StopMovement();

		CurrentInvestigationWaitTime += DeltaTime;

		if (CurrentInvestigationWaitTime >= ControlledEnemy->InvestigationTime)
		{
			bHasLastKnownPlayerPosition = false;
			CurrentInvestigationWaitTime = 0.0f;
			ForceReset = 8.0f;
			FinishInvestigation();
		}
	}
}

void ABaseAIController::TickChasePlayer(float DeltaTime)
{
	if (!TargetPlayer || !ControlledEnemy)
	{
		return;
	}

	if (CanTrackPlayer())
	{
		LastKnownPlayerPosition = TargetPlayer->GetActorLocation();
		bHasLastKnownPlayerPosition = true;
		TimeSinceLastSawPlayer = 0.0f;
	} else
	{
		TimeSinceLastSawPlayer += DeltaTime;
		if (TimeSinceLastSawPlayer >= ControlledEnemy->LostSightGraceTime)
		{
			InvestigateLastKnownPlayerPosition();
			return;
		}
	}
	
	if (UCharacterMovementComponent* Movement = ControlledEnemy->GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = ControlledEnemy->ChaseSpeed;
	}
	
	MoveToActor(TargetPlayer, ControlledEnemy->AcceptanceRadius, true, true, false);
	
	if (IsPlayerInAttackRange())
	{
		SetState(EEnemyAIState::Attack);
	}
	
}

// void ABaseAIController::TickAttack(float DeltaTime)
// {
// 	if (!ControlledEnemy || !TargetPlayer)
// 	{
// 		SetState(EEnemyAIState::ReturnToPosition);
// 		return;
// 	}
//
// 	if (CanTrackPlayer())
// 	{
// 		LastKnownPlayerPosition = TargetPlayer->GetActorLocation();
// 		bHasLastKnownPlayerPosition = true;
// 		TimeSinceLastSawPlayer = 0.0f;
// 	}
// 	else
// 	{
// 		TimeSinceLastSawPlayer += DeltaTime;
//
// 		if (TimeSinceLastSawPlayer >= ControlledEnemy->LostSightGraceTime)
// 		{
// 			InvestigateLastKnownPlayerPosition();
// 			return;
// 		}
// 	}
//
// 	if (!IsPlayerInAttackRange())
// 	{
// 		SetState(EEnemyAIState::ChasePlayer);
// 		return;
// 	}
//
// 	StopMovement();
//
// 	TimeSinceLastAttack += DeltaTime;
//
// 	if (TimeSinceLastAttack >= ControlledEnemy->AttackCoolDown)
// 	{
// 		ControlledEnemy->PerformAttack();
// 		TimeSinceLastAttack = 0.0f;
// 	}
// }

void ABaseAIController::TickAttack(float DeltaTime)
{
	AActor* AttackTarget = ScriptedTarget ? ScriptedTarget : TargetPlayer;
	
	if (!ControlledEnemy || !AttackTarget )
	{
		SetState(EEnemyAIState::ReturnToPosition);
		return;
	}
	
	if (ControlledEnemy->AttackType == EEnemyAttackType::Rifle)
	{
		StopMovement();
		FaceTargetPlayer(AttackTarget, DeltaTime);
		CurrentPatrolIndex = 0;
		return;
	}
if (!ScriptedTarget)
{
	if (CanTrackPlayer())
	{
		LastKnownPlayerPosition = TargetPlayer->GetActorLocation();
		bHasLastKnownPlayerPosition = true;
		TimeSinceLastSawPlayer = 0.0f;
	}
	else
	{
		TimeSinceLastSawPlayer += DeltaTime;

		if (TimeSinceLastSawPlayer >= ControlledEnemy->LostSightGraceTime)
		{
			InvestigateLastKnownPlayerPosition();
			return;
		}
	}

	if (!IsPlayerInAttackRange())
	{
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
}

	StopMovement();
	
	FaceTargetPlayer(TargetPlayer, DeltaTime);

	TimeSinceLastAttack += DeltaTime;

	if (TimeSinceLastAttack >= ControlledEnemy->AttackCoolDown)
	{
		ControlledEnemy->PerformAttack();
		TimeSinceLastAttack = 0.0f;
	}
}


void ABaseAIController::TickReturnToPosition(float DeltaTime)
{
	if (!ControlledEnemy)
	{
		return;
	}
	
	if (ControlledEnemy->IdleMode == EEnemyIdleMode::Patrol)
	{
		SetState(EEnemyAIState::Idle);
		return;
	}
	
	if (ControlledEnemy->bUseNormalSightDetection && CanDetectPlayer())
	{
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
	
	if (UCharacterMovementComponent* Movement = ControlledEnemy->GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = ControlledEnemy->WalkSpeed;
	}
	
	MoveToLocation(ControlledEnemy->GetHomeLocation(), ControlledEnemy->AcceptanceRadius, false);
	
	const float DistanceToHome = FVector::Dist2D(ControlledEnemy->GetActorLocation(),ControlledEnemy->GetHomeLocation());
	
	if (DistanceToHome <= ControlledEnemy->AcceptanceRadius)
	{
		StopMovement();
		SetState(EEnemyAIState::Idle);
	}
	
}

void ABaseAIController::TickPatrolIdle(float DeltaTime)
{
	if (!ControlledEnemy || ControlledEnemy->PatrolPoints.Num() == 0)
	{
		return;
	}
	
	AActor* PatrolPoint = ControlledEnemy->PatrolPoints[CurrentPatrolIndex];
	
	if (!PatrolPoint)
	{
		return;
	}
	
	if (ControlledEnemy->bUseNormalSightDetection && CanDetectPlayer())
	{
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
	
	if (bIsWaitingAtPatrolPoint)
	{
		StopMovement();
		
		const FRotator CurrentRotation = FRotator(0, ControlledEnemy->GetActorRotation().Yaw, 0);
		
		const FRotator NewRotation = FMath::RInterpTo(CurrentRotation, PatrolWaitTargetRotation, DeltaTime, ControlledEnemy->PatrolWaitTurnSpeed);
		
		// const FRotator NewRotation = FMath::RInterpConstantTo(
		// CurrentRotation,
		// PatrolWaitTargetRotation,
		// DeltaTime,
		// ControlledEnemy->PatrolWaitTurnSpeed
		// );
		
		ControlledEnemy->SetActorRotation(NewRotation);
		
		const float RotationDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(
		NewRotation.Yaw,
		PatrolWaitTargetRotation.Yaw
		));

		if (RotationDelta <= 3.0f)
		{
			PatrolWaitTimer -= DeltaTime;
		}
		
		//ControlledEnemy->SetActorRotation(NewRotation);
		
		//PatrolWaitTimer -= DeltaTime;
		
		if (PatrolWaitTimer <= 0.0f)
		{
			bIsWaitingAtPatrolPoint = false;
			
			ControlledEnemy->StopFlashLightSweep();
			
			CurrentPatrolIndex++;
			
			if (CurrentPatrolIndex >= ControlledEnemy->PatrolPoints.Num())
			{
				CurrentPatrolIndex = 0;
			}
			
			AActor* NextPatrolPoint = ControlledEnemy->PatrolPoints[CurrentPatrolIndex];
			
			if (NextPatrolPoint)
			{
				const FVector DirectionToNextPoint = NextPatrolPoint->GetActorLocation() - ControlledEnemy->GetActorLocation();
				
				NextPatrolTargetRotation = FRotator(0, DirectionToNextPoint.Rotation().Yaw, 0);
				
				bIsRotatingToNextPatrolPoint = true;
			}
		}
		return;
	}
	
	if (bIsRotatingToNextPatrolPoint)
	{
		StopMovement();
		
		const FRotator CurrentRotation = ControlledEnemy->GetActorRotation();
		
		const FRotator NewRotation = FMath::RInterpTo(CurrentRotation, NextPatrolTargetRotation, DeltaTime, ControlledEnemy->PatrolWaitTurnSpeed);
		
		ControlledEnemy->SetActorRotation(NewRotation);
		
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(
		NewRotation.Yaw,
		NextPatrolTargetRotation.Yaw
		)) < 3.0f)
		{
			bIsRotatingToNextPatrolPoint = false;
		}
		return;
	}
	
	MoveToActor(PatrolPoint, ControlledEnemy->PatrolAcceptenceRadius, false);
	
	const float DistanceToPatrolPoint = FVector::Dist2D(ControlledEnemy->GetActorLocation(), PatrolPoint->GetActorLocation());
	
	if (DistanceToPatrolPoint <= ControlledEnemy->PatrolAcceptenceRadius)
	{
		if (ControlledEnemy->bWaitAtPatrolPoints)
		{
			StopMovement();
			
			bIsWaitingAtPatrolPoint = true;
			PatrolWaitTimer = ControlledEnemy->PatrolWaitTime;
			
			PatrolWaitTargetRotation = FRotator(0, PatrolPoint->GetActorRotation().Yaw, 0);

			ControlledEnemy->StartFlashLightSweep();
			UE_LOG(LogTemp, Warning, TEXT("Starting flashlight sweep at patrol point"));
			
			ControlledEnemy->StartFlashLightSweep();
			return;
		}
		
		CurrentPatrolIndex++;
		
		if (CurrentPatrolIndex >= ControlledEnemy->PatrolPoints.Num())
		{
			CurrentPatrolIndex = 0;
		}
	}
	
	if (ControlledEnemy->bUseNormalSightDetection && CanDetectPlayer())
	{
		SetState(EEnemyAIState::ChasePlayer);
		return;
	}
	
}

bool ABaseAIController::CanDetectPlayer() const
{
	if (!TargetPlayer || !ControlledEnemy || !ControlledEnemy->bUseNormalSightDetection)
	{
		return false;
	}
	
	const FVector EnemyLocation = ControlledEnemy->GetActorLocation();
	const FVector PlayerLocation = TargetPlayer->GetActorLocation();
	
	if (const AShapeShiftPlayerCharacter* PlayerCharacter = Cast<AShapeShiftPlayerCharacter>(TargetPlayer))
	{
		if (PlayerCharacter->bIsHiddenByCover)
		{
			return false;
		}
	}
	
	const float DistanceToPlayer = FVector::Dist2D(ControlledEnemy->GetActorLocation(),TargetPlayer->GetActorLocation());

	if (DistanceToPlayer > ControlledEnemy->DetectionRange)
	{
		return false;
	}
	
	const FVector EnemyForward = ControlledEnemy->GetActorForwardVector().GetSafeNormal2D();
	const FVector DirectionToPlayer = (PlayerLocation - EnemyLocation).GetSafeNormal2D();
	
	const float DotToPlayer = FVector::DotProduct(EnemyForward, DirectionToPlayer);
	const float HalfAngle = FMath::DegreesToRadians(ControlledEnemy->SightAngleDegrees * 0.5f);
	const float MinimumDot = FMath::Cos(HalfAngle);
	
	if (DotToPlayer < MinimumDot)
	{
		return false;
	}
	
	const FVector TraceStart = EnemyLocation + FVector(0.f, 0.f, ControlledEnemy->EyeHeight);
	const FVector TraceEnd = PlayerLocation + FVector(0.f, 0.f, ControlledEnemy->EyeHeight);
	
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(ControlledEnemy);
	
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params);
	
	if (!bHit)
	{
		return true;
	}
	
	return Hit.GetActor() == TargetPlayer;
}

void ABaseAIController::ReportSoundHeard(FVector SoundLocation)
{
	
	UE_LOG(LogTemp, Warning, TEXT("Sound heard at %s, current state: %s"),
	*SoundLocation.ToString(),
	*UEnum::GetValueAsString(CurrentState));
	
	if (!ControlledEnemy)
	{
		return;
	}

	if (CurrentState == EEnemyAIState::ChasePlayer || CurrentState == EEnemyAIState::Attack)
	{
		return;
	}

	const float DistanceToSound = FVector::Dist2D(ControlledEnemy->GetActorLocation(), SoundLocation);

	if (DistanceToSound > ControlledEnemy->HearingRange)
	{
		return;
	}

	InvestigationLocation = SoundLocation;
	CurrentInvestigationWaitTime = 0.0f;
	ForceReset = 8.0f;
	SetState(EEnemyAIState::InvestigateSound);
}

EEnemyAIState ABaseAIController::GetCurrentState() const
{
	return CurrentState;
}

float ABaseAIController::GetDistanceToPlayer() const
{
	if (!ControlledEnemy || !TargetPlayer)
	{
		return TNumericLimits<float>::Max();
	}
	
	return FVector::Dist2D(
		ControlledEnemy->GetActorLocation(),
		TargetPlayer->GetActorLocation()
	);
}

bool ABaseAIController::IsPlayerInAttackRange() const
{
	if (!ControlledEnemy)
	{
		return false;
	}
	
	return GetDistanceToPlayer() <= ControlledEnemy->AttackRange;
}

void ABaseAIController::InvestigateLastKnownPlayerPosition()
{
	
	if (!bHasLastKnownPlayerPosition)
	{
		SetState(EEnemyAIState::ReturnToPosition);
		return;
	}

	InvestigationLocation = LastKnownPlayerPosition;
	CurrentInvestigationWaitTime = 0.0f;
	SetState(EEnemyAIState::InvestigateSound);
}

void ABaseAIController::FinishInvestigation()
{
	if (!ControlledEnemy)
	{
		SetState(EEnemyAIState::Idle);
		return;
	}

	bHasLastKnownPlayerPosition = false;
	CurrentInvestigationWaitTime = 0.0f;
	ForceReset = 2.0f;

	if (ControlledEnemy->IdleMode == EEnemyIdleMode::Patrol)
	{
		SetState(EEnemyAIState::Idle);
	} else
	{
		SetState(EEnemyAIState::ReturnToPosition);
	}
}

void ABaseAIController::ApplyMovementSpeedForState(EEnemyAIState NewState)
{
	if (!ControlledEnemy)
	{
		return;
	}
	
	UCharacterMovementComponent* Movement = ControlledEnemy->GetCharacterMovement();
	
	if (!Movement)
	{
		return;
	}
	
	switch (NewState)
	{
	case EEnemyAIState::ChasePlayer:
		Movement->MaxWalkSpeed = ControlledEnemy->ChaseSpeed;
		break;
		
	case EEnemyAIState::InvestigateSound:
		Movement->MaxWalkSpeed = ControlledEnemy->InvestigationSpeed;
		break;
		
	case EEnemyAIState::ReturnToPosition:
	case EEnemyAIState::Idle:
	case EEnemyAIState::Attack:
	default: 
		Movement->MaxWalkSpeed = ControlledEnemy->WalkSpeed;
		break;
	}
	
}

void ABaseAIController::DrawDebugSight() const
{
    if (!ControlledEnemy || !ControlledEnemy->bShowDebugSight)
    {
        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    const FVector EnemyLocation = ControlledEnemy->GetActorLocation();
    const FVector DrawOrigin = EnemyLocation + FVector(0.0f, 0.0f, ControlledEnemy->DebugSightDrawHeight);

    const FVector Forward = ControlledEnemy->GetActorForwardVector().GetSafeNormal2D();
    const float HalfAngleRadians = FMath::DegreesToRadians(ControlledEnemy->SightAngleDegrees * 0.5f);

    const FVector LeftDirection = Forward.RotateAngleAxis(-ControlledEnemy->SightAngleDegrees * 0.5f, FVector::UpVector);
    const FVector RightDirection = Forward.RotateAngleAxis(ControlledEnemy->SightAngleDegrees * 0.5f, FVector::UpVector);

    const FVector LeftEnd = DrawOrigin + LeftDirection * ControlledEnemy->DetectionRange;
    const FVector RightEnd = DrawOrigin + RightDirection * ControlledEnemy->DetectionRange;
    const FVector ForwardEnd = DrawOrigin + Forward * ControlledEnemy->DetectionRange;

    DrawDebugLine(World, DrawOrigin, LeftEnd, FColor::Yellow, false, 0.0f, 0, 2.0f);
    DrawDebugLine(World, DrawOrigin, RightEnd, FColor::Yellow, false, 0.0f, 0, 2.0f);
    DrawDebugLine(World, DrawOrigin, ForwardEnd, FColor::Orange, false, 0.0f, 0, 1.5f);

    DrawDebugSphere(World, LeftEnd, 16.0f, 8, FColor::Yellow, false, 0.0f);
    DrawDebugSphere(World, RightEnd, 16.0f, 8, FColor::Yellow, false, 0.0f);

    if (TargetPlayer)
    {
        const FVector PlayerLocation = TargetPlayer->GetActorLocation();
        const FVector TraceStart = EnemyLocation + FVector(0.0f, 0.0f, ControlledEnemy->EyeHeight);
        const FVector TraceEnd = PlayerLocation + FVector(0.0f, 0.0f, ControlledEnemy->EyeHeight);

        const bool bCanSeePlayer = CanDetectPlayer();

        DrawDebugLine(
            World,
            TraceStart,
            TraceEnd,
            bCanSeePlayer ? FColor::Green : FColor::Red,
            false,
            0.0f,
            0,
            2.0f
        );
    }
}

bool ABaseAIController::CanTrackPlayer() const
{
	if (!ControlledEnemy || !TargetPlayer || !ControlledEnemy->bUseNormalSightDetection)
	{
		UE_LOG(LogTemp, Warning, TEXT("CanTrack false: missing enemy/player"));
		return false;
	}

	const FVector EnemyLocation = ControlledEnemy->GetActorLocation();
	const FVector PlayerLocation = TargetPlayer->GetActorLocation();
	
	if (const AShapeShiftPlayerCharacter* PlayerCharacter = Cast<AShapeShiftPlayerCharacter>(TargetPlayer))
	{
		if (PlayerCharacter->bIsHiddenByCover)
		{
			return false;
		}
	}

	const float DistanceToPlayer = FVector::Dist2D(EnemyLocation, PlayerLocation);

	if (DistanceToPlayer > ControlledEnemy->DetectionRange)
	{
		UE_LOG(LogTemp, Warning, TEXT("CanTrack false: out of range %.1f / %.1f"),
		DistanceToPlayer,
		ControlledEnemy->DetectionRange);
		return false;
	}

	const FVector TraceStart = EnemyLocation + FVector(0.0f, 0.0f, ControlledEnemy->EyeHeight);
	const FVector TraceEnd = PlayerLocation + FVector(0.0f, 0.0f, ControlledEnemy->EyeHeight);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(ControlledEnemy);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	if (!bHit)
	{
		return true;
	}
	
	if (bHit)
	{
		UE_LOG(LogTemp, Warning, TEXT("CanTrack trace hit: %s"),
			*GetNameSafe(HitResult.GetActor()));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("CanTrack true: no hit"));
	}

	//return HitResult.GetActor() == TargetPlayer;
	
	const bool bHitPlayer = HitResult.GetActor() == TargetPlayer;

	if (!bHitPlayer)
	{
		UE_LOG(LogTemp, Warning, TEXT("CanTrack false: blocked by %s"),
			*GetNameSafe(HitResult.GetActor()));
	}

	return bHitPlayer;
}

void ABaseAIController::HandleHearNoise(APawn* NoiseInstigator, const FVector& Location, float Volume)
{
	if (!ControlledEnemy)
	{
		return;
	}

	if (NoiseInstigator == ControlledEnemy)
	{
		return;
	}

	ReportSoundHeard(Location);
}

void ABaseAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!ControlledEnemy || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	if (Stimulus.Type != UAISense::GetSenseID<UAISense_Hearing>())
	{
		return;
	}

	ReportSoundHeard(Stimulus.StimulusLocation);
}

void ABaseAIController::DebugPrintCurrentSpeed(float DeltaTime)
{
	if (!ControlledEnemy)
	{
		return;
	}

	SpeedDebugTimer += DeltaTime;

	if (SpeedDebugTimer < 1.0f)
	{
		return;
	}

	SpeedDebugTimer = 0.0f;

	UCharacterMovementComponent* Movement = ControlledEnemy->GetCharacterMovement();

	if (!Movement)
	{
		return;
	}

	const float CurrentVelocitySpeed = ControlledEnemy->GetVelocity().Size2D();
	const float MaxWalkSpeed = Movement->MaxWalkSpeed;
}

void ABaseAIController::RestartAIBehavior()
{
	
	ControlledEnemy = Cast<ABaseAIBehavior>(GetPawn());
	
	if (ControlledEnemy)
	{
		StopMovement();
		LastKnownPlayerPosition = FVector::ZeroVector;
		bHasLastKnownPlayerPosition = false;
		CurrentPatrolIndex = 0;
		bIsWaitingAtPatrolPoint = false;
		bIsRotatingToNextPatrolPoint = false;
		ControlledEnemy->StopFlashLightSweep();
		if (ControlledEnemy->LightDetection)
		{
			ControlledEnemy->LightDetection->bPauseSweepForPlayer = false;
			ControlledEnemy->LightDetection->SweepResumeTimer = 0.0f;
			ControlledEnemy->LightDetection->bIsSweeping = false;
			ControlledEnemy->LightDetection->CurrentDetectionTime = 0.0f;
		}
		
		ControlledEnemy->SetActorLocation(ControlledEnemy->GetStartLocation(), false, nullptr, ETeleportType::TeleportPhysics);

	}

	CurrentState = EEnemyAIState::Idle;
}

void ABaseAIController::HandlePlayerDetectedByLight(APawn* DetectedPlayer)
{
	if (!DetectedPlayer ||!ControlledEnemy)
	{
		return;
	}
	
	TargetPlayer = DetectedPlayer;
	
	StopMovement();
	
	SetState(EEnemyAIState::Attack);
	ControlledEnemy->PerformAttack();
}

void ABaseAIController::FaceTargetPlayer(AActor* Target, float DeltaTime)
{
	
	if (!ControlledEnemy || !Target)
	{
		return;
	}

	const FVector DirectionToTarget = Target->GetActorLocation() - ControlledEnemy->GetActorLocation();

	if (DirectionToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator CurrentRotation = FRotator(0.0f, ControlledEnemy->GetActorRotation().Yaw, 0.0f);
	const FRotator TargetRotation = FRotator(0.0f, DirectionToTarget.Rotation().Yaw, 0.0f);

	const FRotator NewRotation = FMath::RInterpTo(
		CurrentRotation,
		TargetRotation,
		DeltaTime,
		8.0f
	);

	ControlledEnemy->SetActorRotation(NewRotation);
	
	// if (!ControlledEnemy || !Target)
	// {
	// 	return;
	// }
	//
	// const FVector EnemyLocation = ControlledEnemy->GetActorLocation();
	// const FVector PlayerLocation = TargetPlayer->GetActorLocation();
	//
	// FVector Direction = PlayerLocation - EnemyLocation;
	//
	// Direction.Z = 0.0f;
	//
	// if (Direction.IsNearlyZero())
	// {
	// 	return;
	// }
	//
	// const FRotator TargetRotation = Direction.Rotation();
	//
	// const FRotator NewRotation = FMath::RInterpTo(ControlledEnemy->GetActorRotation(), TargetRotation, DeltaTime, 8.0f);
	//
	// ControlledEnemy->SetActorRotation(NewRotation);
}

void ABaseAIController::ForceAttackState()
{
	SetState(EEnemyAIState::Attack);
}

void ABaseAIController::ForceAttackTarget(AActor* NewTarget)
{
	if (!NewTarget)
	{
		return;
	}
	
	ScriptedTarget = NewTarget;
	SetState(EEnemyAIState::Attack);
}


