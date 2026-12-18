// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyIdleMode.h"
#include "BaseAIBehavior.generated.h"

UENUM(BlueprintType)
enum class EEnemyAttackType : uint8
{
	Melee UMETA(DisplayName = "Melee"),
	Rifle UMETA(DisplayName = "Rifle")
};

class ALightDetection;

UCLASS()
class GP3_TEAM6_API ABaseAIBehavior : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABaseAIBehavior();
	
	
	void StartFlashLightSweep();
	void StopFlashLightSweep();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flashlight")
	float SweepResumeGraceTime = 0.75f;

	UPROPERTY(BlueprintReadOnly, Category="Flashlight")
	bool bPauseFlashlightSweep = false;

	float TimeSincePlayerLeftLight = 0.0f;
	
	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void PauseFlashlightSweep();

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void NotifyPlayerStillInLight(float DeltaTime);

	UFUNCTION(BlueprintCallable, Category="Flashlight")
	void NotifyPlayerLeftLight(float DeltaTime);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Settings")
	EEnemyAttackType AttackType = EEnemyAttackType::Melee;
	
	UFUNCTION(BlueprintCallable, Category = "AI Settings")
	FVector GetStartLocation() const { return StartLocation; }
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float WalkSpeed = 200.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float ChaseSpeed  = 300.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float AttackRange = 150.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float AttackCoolDown = 1.0f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "AI Settings")
	FVector StartLocation;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI Settings")
	float SightAngleDegrees = 90.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float EyeHeight = 50.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI Settings")
	float AcceptanceRadius = 75.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float LostSightGraceTime = 1.5f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float DetectionRange = 1000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Settings")
	float ChaseLoseRange = 2500.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float InvestigationTime = 2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float HearingRange = 1200.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float InvestigationSpeed = 300.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Settings")
	float InvestigationMoveTimeout = 8.0f;
	
	UFUNCTION(BlueprintCallable, Category = "AI Settings")
	FVector GetHomeLocation() const;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "AI Settings")
	void PerformAttack();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	EEnemyIdleMode IdleMode = EEnemyIdleMode::StandStill;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	TArray<AActor*> PatrolPoints;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float PatrolAcceptenceRadius = 75.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	bool bUseNormalSightDetection = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	bool bWaitAtPatrolPoints = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float PatrolWaitTime = 2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	bool bSweepFlashLight = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	float FlashLightSweepSpeed = 2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI|Patrol")
	float PatrolWaitTurnSpeed = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Debug")
	bool bShowDebugSight = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Debug")
	float DebugSightDrawHeight = 50.0f;
	
	UPROPERTY()
	FVector LastDebugLocation;
	
	UPROPERTY()
	bool bHasLastDebugLocation = false;
	
	UPROPERTY(VisibleInstanceOnly, Category="AI|Flashlight")
	TObjectPtr<ALightDetection> LightDetection;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	void DrawDebugSight() const;
	
	void CacheStartLocation();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
