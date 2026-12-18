// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EnemyIdleMode.generated.h"

UENUM(BlueprintType)
enum class EEnemyIdleMode : uint8
{
	StandStill UMETA(DisplayName = "Stand Still"),
	Patrol UMETA(DisplayName = "Patrol")
};

/**
 * 
 */
class GP3_TEAM6_API EnemyIdleMode
{
public:
	EnemyIdleMode();
	~EnemyIdleMode();
};
