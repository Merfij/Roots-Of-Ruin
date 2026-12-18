// Fill out your copyright notice in the Description page of Project Settings.


#include "LynxFollowerAIController.h"
#include "NavigationSystem.h"

void ALynxFollowerAIController::BeginPlay()
{
	Super::BeginPlay();

	NavArea = FNavigationSystem::GetCurrent<UNavigationSystemV1>(this);

	//RandomPatrol();
}

void ALynxFollowerAIController::RandomPatrol()
{
	if (NavArea)
	{
		NavArea->K2_GetRandomReachablePointInRadius(GetWorld(), GetPawn()->GetActorLocation(),
			RandomLocation, 500.0f);

		MoveToLocation(RandomLocation);
	}
}

