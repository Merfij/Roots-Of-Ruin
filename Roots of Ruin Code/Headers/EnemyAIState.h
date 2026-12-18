// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EnemyAIState.generated.h"

UENUM(BlueprintType)
enum class EEnemyAIState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	InvestigateSound UMETA(DisplayName = " Investigate Sound"),
	ChasePlayer UMETA(DisplayName = "Chase Player"),
	Attack UMETA(DisplayName = "Attack"),
	ReturnToPosition UMETA(DisplayName = "Return to Position"),
	WaveFlashligth UMETA(DisplayName = "Wave Flashlight")
};

/**
 * 
 */
class GP3_TEAM6_API EnemyAIState
{
public:
	EnemyAIState();
	~EnemyAIState();
};
