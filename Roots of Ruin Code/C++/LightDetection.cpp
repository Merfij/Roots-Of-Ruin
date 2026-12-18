// Fill out your copyright notice in the Description page of Project Settings.


#include "LightDetection.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "ShapeShiftPlayerController.h"
#include "ShapeShiftPlayerCharacter.h"
#include "GameFramework/Character.h"

// Sets default values
ALightDetection::ALightDetection()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
	SpotLight->SetupAttachment(RootComponent);
	
	if (SpotLight)
	{
		SpotLight->SetOuterConeAngle(LightDetectionAngle);
		SpotLight->SetAttenuationRadius(LightDetectionRange);
	}

}

// Called when the game starts or when spawned
void ALightDetection::BeginPlay()
{
	Super::BeginPlay();
	
	GetWorld()->GetTimerManager().SetTimer(LightDetectionTimer, this,&ALightDetection::CheckForPlayerInLight, CheckInterval, true);
	
	StartRotation = GetActorRotation();
}

// Called every frame
void ALightDetection::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsSweeping || !GetRootComponent())
	{
		return;
	}

	if (bPauseSweepForPlayer)
	{
		return;
	}

	SweepTime += DeltaTime;

	const float YawOffset = FMath::Sin(SweepTime * SweepSpeed) * SweepAngle;
	const FRotator SweepRotation = SweepStartRelativeRotation + FRotator(0.0f, YawOffset, 0.0f);

	GetRootComponent()->SetRelativeRotation(SweepRotation);

}

void ALightDetection::CheckForPlayerInLight()
{
	AActor* OwningActor = this;
	if (!OwningActor)
	{
		return;
	}
	
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	if (!Player)
	{
		return;
	}
	
	const FVector Start = SpotLight
	? SpotLight->GetComponentLocation()
	: OwningActor->GetActorLocation();

	const FVector Forward = SpotLight
		? SpotLight->GetForwardVector()
		: OwningActor->GetActorForwardVector();
	
	const float HalfAngleRadians = FMath::DegreesToRadians(LightDetectionAngle * 0.5f);
	
	if (bShowDebugLine == true)
	{
		DrawDebugCone(
		GetWorld(),
		Start,
		Forward,
		LightDetectionRange,
		HalfAngleRadians,
		HalfAngleRadians,
		32,
		FColor::Yellow,
		false,
		CheckInterval,
		0,
		2.0f
	);
	}

	const FVector ToPlayer = Player->GetActorLocation() - Start;
	
	const float Distance = ToPlayer.Size();
	
	if (Distance > LightDetectionRange)
	{
		CurrentDetectionTime = 0.0f;
		UpdateLightDetectionAudio(false);
		if (PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent->Stop();
			PlayerInLightAudioComponent = nullptr;
		}
		return;
	}
	
	const FVector DirectionToPlayer = ToPlayer.GetSafeNormal();
	const float Dot = FVector::DotProduct(Forward, DirectionToPlayer);
	const float Angle = FMath::RadiansToDegrees(FMath::Acos(Dot));
	
	if (const AShapeShiftPlayerCharacter* PlayerCharacter = Cast<AShapeShiftPlayerCharacter>(Player))
	{
		if (PlayerCharacter->bIsHiddenByCover)
		{
			SetPlayerInLight(false, CheckInterval);
			UpdateLightDetectionAudio(false);
			CurrentDetectionTime = 0.0f;
			return;
		}
	}
	
	if (Angle > LightDetectionAngle)
	{
		CurrentDetectionTime = 0.0f;
		if (PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent->Stop();
			PlayerInLightAudioComponent = nullptr;
		}
		return;
	}
	
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	const FVector End = Player->GetActorLocation();

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		TraceChannel,
		Params
	);

	UE_LOG(LogTemp, Warning, TEXT("Trace hit: %s Actor: %s"),
		bHit ? TEXT("true") : TEXT("false"),
		*GetNameSafe(Hit.GetActor()));

	if (!bHit || Hit.GetActor() == Player)
	{
		SetPlayerInLight(true, CheckInterval);
		UpdateLightDetectionAudio(true);
		CurrentDetectionTime += CheckInterval;
		if (CurrentDetectionTime >= DetecetionBufferTime)
		{
			UE_LOG(LogTemp, Warning, TEXT("PLAYER DETECTED BY LIGHT"));
			
			OnPlayerDetected(Player);
			CurrentDetectionTime = 0.0f;
			if (PlayerInLightAudioComponent)
			{
				if (APlayerController* PlayerController = Cast<APlayerController>(Player->GetController()))
				{
					if (AShapeShiftPlayerController* ShapeShiftController = Cast<AShapeShiftPlayerController>(PlayerController))
					{
						ShapeShiftController->SetPlayerControlsEnabled(false);
					}
				}
				
				PlayerInLightAudioComponent->Stop();
				PlayerInLightAudioComponent = nullptr;
			}
		}
	} else
	{
		CurrentDetectionTime = 0.0f;
		SetPlayerInLight(false, CheckInterval);
		UpdateLightDetectionAudio(false);
		if (PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent->Stop();
			PlayerInLightAudioComponent = nullptr;
		}
	}
}

void ALightDetection::StartSweep()
{
	if (!bCanSweep || !GetRootComponent())
	{
		return;
	}
	
	bIsSweeping = true;
	SweepTime = 0.0f;
	
	bPauseSweepForPlayer = false;
	SweepResumeTimer = 0.0f;
	SweepStartRelativeRotation = GetRootComponent()->GetRelativeRotation();
}

void ALightDetection::StopSweep()
{
	bIsSweeping = false;
	bPauseSweepForPlayer = false;
	SweepResumeTimer = 0.0f;
	if (GetRootComponent())
	{
		GetRootComponent()->SetRelativeRotation(SweepStartRelativeRotation);
	}
	if (PlayerInLightAudioComponent)
	{
		PlayerInLightAudioComponent->Stop();
		PlayerInLightAudioComponent = nullptr;
	}
}

void ALightDetection::SetPlayerInLight(bool bPlayerInLight, float DeltaTime)
{
	if (bPlayerInLight)
	{
		bPauseSweepForPlayer = true;
		SweepResumeTimer = 0.0f;
		return;
	}

	if (!bPauseSweepForPlayer)
	{
		return;
	}

	SweepResumeTimer += DeltaTime;

	if (SweepResumeTimer >= SweepResumeGraceTime)
	{
		bPauseSweepForPlayer = false;
		SweepResumeTimer = 0.0f;
		if (PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent->Stop();
			PlayerInLightAudioComponent = nullptr;
		}
	}
}

void ALightDetection::UpdateLightDetectionAudio(bool bPlayerInLight)
{
	if (bPlayerInLight && !bPlayerWasInLight)
	{
		if (PlayerDetectedSound)
		{
			UGameplayStatics::PlaySoundAtLocation(
				this,
				PlayerDetectedSound,
				GetActorLocation(),
				SoundVolume,
				SoundPitch
			);
		}

		if (PlayerInLightLoopSound && !PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent = UGameplayStatics::SpawnSoundAttached(
				PlayerInLightLoopSound,
				GetRootComponent(),
				NAME_None,
				FVector::ZeroVector,
				EAttachLocation::KeepRelativeOffset,
				true,
				SoundVolume,
				SoundPitch
			);
		}
	}

	if (!bPlayerInLight && bPlayerWasInLight)
	{
		if (PlayerInLightAudioComponent)
		{
			PlayerInLightAudioComponent->Stop();
			PlayerInLightAudioComponent = nullptr;
		}
	}

	bPlayerWasInLight = bPlayerInLight;
}
