// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseAIBehavior.h"
#include "LightDetection.h"
#include "Components/ChildActorComponent.h"
#include "Engine/Light.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values
ABaseAIBehavior::ABaseAIBehavior()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void ABaseAIBehavior::BeginPlay()
{
	Super::BeginPlay();
	
	GetWorldTimerManager().SetTimerForNextTick(this, &ABaseAIBehavior::CacheStartLocation);
	
	LastDebugLocation = GetActorLocation();
	bHasLastDebugLocation = true;
	
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
	}
	
	TArray<UChildActorComponent*> ChildComponents;
	
	GetComponents<UChildActorComponent>(ChildComponents);
	
	for (UChildActorComponent* ChildComponent : ChildComponents)
	{
		if (!ChildComponent)
		{
			continue;
		}
		
		if (ALightDetection* FoundLight = Cast<ALightDetection>(ChildComponent->GetChildActor()))
		{
			LightDetection = FoundLight;
		}
	}
	
	
}

void ABaseAIBehavior::CacheStartLocation()
{
	StartLocation = GetActorLocation();
	
}

FVector ABaseAIBehavior::GetHomeLocation() const
{
	return StartLocation;
}

void ABaseAIBehavior::PerformAttack_Implementation()
{
	//Implemented in blueprints
}

// Called every frame
void ABaseAIBehavior::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	const FVector CurrentLocation = GetActorLocation();

	if (bHasLastDebugLocation)
	{
		const float JumpDistance = FVector::Dist(LastDebugLocation, CurrentLocation);

		if (JumpDistance > 200.0f)
		{
			AController* MyController = GetController();

			UE_LOG(LogTemp, Error, TEXT("%s LOCATION JUMPED %.1f units"),
				*GetName(),
				JumpDistance);

			UE_LOG(LogTemp, Error, TEXT("From: %s"),
				*LastDebugLocation.ToString());

			UE_LOG(LogTemp, Error, TEXT("To:   %s"),
				*CurrentLocation.ToString());

			UE_LOG(LogTemp, Error, TEXT("Controller: %s"),
				*GetNameSafe(MyController));
		}
	}
	LastDebugLocation = CurrentLocation;
}

// Called to bind functionality to input
void ABaseAIBehavior::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void ABaseAIBehavior::StartFlashLightSweep()
{
	if (LightDetection)
	{
		LightDetection->StartSweep();
	}
}

void ABaseAIBehavior::StopFlashLightSweep()
{
	if (LightDetection)
	{
		LightDetection->StopSweep();
	}
}

void ABaseAIBehavior::PauseFlashlightSweep()
{
	bPauseFlashlightSweep = true;
	TimeSincePlayerLeftLight = 0.0f;
}

void ABaseAIBehavior::NotifyPlayerStillInLight(float DeltaTime)
{
	bPauseFlashlightSweep = true;
	TimeSincePlayerLeftLight = 0.0f;
}

void ABaseAIBehavior::NotifyPlayerLeftLight(float DeltaTime)
{
	if (!bPauseFlashlightSweep)
	{
		return;
	}

	TimeSincePlayerLeftLight += DeltaTime;

	if (TimeSincePlayerLeftLight >= SweepResumeGraceTime)
	{
		bPauseFlashlightSweep = false;
		TimeSincePlayerLeftLight = 0.0f;
	}
}


