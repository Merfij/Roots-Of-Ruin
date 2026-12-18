// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "DrawDebugHelpers.h"
#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIState.h"
#include "BaseAIController.generated.h"

class ABaseAIBehavior;
class UAIPerceptionComponent;
class UAISenseConfig_Hearing;
class AActor;
struct FAIStimulus;
/**
 * 
 */
UCLASS()
class GP3_TEAM6_API ABaseAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	ABaseAIController();
	
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	
	bool bIsRotatingToNextPatrolPoint = false;
	FRotator NextPatrolTargetRotation;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI Perception")
	UAIPerceptionComponent* AIPerceptionComponent;

	UPROPERTY()
	UAISenseConfig_Hearing* HearingConfig;

	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);
	
	float TimeSinceLastSawPlayer = 0.0f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI State")
	FVector InvestigationLocation;
	
	float SpeedDebugTimer = 0.0f;
	
	float ForceReset = 8.0f;
	
	float CurrentInvestigationWaitTime = 0.0f;
	
	bool bIsWaitingAtPatrolPoint = false;
	float PatrolWaitTimer = 0.0f;
	
	FRotator PatrolWaitTargetRotation;
	
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI|Patrol")
	// float PatrolWaitTurnSpeed = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI State")
	FVector LastKnownPlayerPosition;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI State")
	bool bHasLastKnownPlayerPosition = false;
	
	UFUNCTION(BlueprintCallable, Category = "AI State")
	void ForceAttackState();
	
	UFUNCTION(BlueprintCallable, Category = "AI")
	void ReportSoundHeard(FVector SoundLocation);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "AI State")
	void BP_OnStateChanged(EEnemyAIState OldState, EEnemyAIState NewState);
	
	UFUNCTION(BlueprintCallable, Category = "AI State")
	EEnemyAIState GetCurrentState() const;
	
	float TimeSinceLastAttack = 0.0f;
	
	float GetDistanceToPlayer() const;
	bool IsPlayerInAttackRange() const;
	
	int32 CurrentPatrolIndex = 0;
	
	UPROPERTY()
	APawn* TargetPlayer;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI State")
	EEnemyAIState CurrentState = EEnemyAIState::Idle;
	
	UPROPERTY()
	ABaseAIBehavior* ControlledEnemy;
	
	UFUNCTION()
	void HandleHearNoise(APawn* NoiseInstigator, const FVector& NoiseLocation, float Volume);
	
	void SetState(EEnemyAIState NewState);
	
	void TickIdle(float DeltaTime);
	void TickInvestigateSound(float DeltaTime);
	void TickChasePlayer(float DeltaTime);
	void TickAttack(float DeltaTime);
	void TickReturnToPosition(float DeltaTime);
	void TickPatrolIdle(float DeltaTime);
	
	void ApplyMovementSpeedForState(EEnemyAIState NewState);
	bool CanDetectPlayer() const;
	bool CanTrackPlayer() const;
	void InvestigateLastKnownPlayerPosition();
	void FinishInvestigation();
	void DrawDebugSight() const;
	void DebugPrintCurrentSpeed(float DeltaTime);
	UFUNCTION(BlueprintCallable, Category = "AI")
	void RestartAIBehavior();
	
	UFUNCTION(BlueprintCallable, Category="AI")
	void HandlePlayerDetectedByLight(APawn* DetectedPlayer);
	
	void FaceTargetPlayer(AActor* AttackTarget, float DeltaTime);
	
	UPROPERTY(BlueprintReadWrite, Category = "AI Scripted")
	AActor* ScriptedTarget = nullptr;
	
	UFUNCTION(BlueprintCallable, Category = "AI Scripted")
	void ForceAttackTarget(AActor* NewTarget);
};
