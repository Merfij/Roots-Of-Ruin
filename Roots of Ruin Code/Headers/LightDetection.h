// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "LightDetection.generated.h"

UCLASS()
class GP3_TEAM6_API ALightDetection : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALightDetection();
	
	bool bIsSweeping = false;
	
	UPROPERTY(BlueprintReadOnly, Category="Light Sweep")
	bool bPauseSweepForPlayer = false;

	float SweepResumeTimer = 0.0f;
	
	float SweepTime = 0.0f;
	
	float CurrentDetectionTime = 0.0f;
	
	
	//-----------------Sound---------------------------------------------------
	
	void UpdateLightDetectionAudio(bool bPlayerInLight);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Light Detection|Audio")
	USoundBase* PlayerDetectedSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Light Detection|Audio")
	USoundBase* PlayerInLightLoopSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Light Detection|Audio")
	float SoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Light Detection|Audio")
	float SoundPitch = 1.0f;

	UPROPERTY()
	UAudioComponent* PlayerInLightAudioComponent;

	bool bPlayerWasInLight = false;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	float LightDetectionRange = 1000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	float LightDetectionAngle = 90.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	float DetecetionBufferTime = 1.5f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	float CheckInterval = 0.5f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Detection")
	TObjectPtr<USpotLightComponent> SpotLight;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Light Detection")
	void OnPlayerDetected(AActor* DetectedPlayer);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category ="Light Debug")
	bool bShowDebugLine = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category ="Light Sweep")
	bool bCanSweep = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category ="Light Sweep")
	float SweepAngle = 45.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category ="Light Sweep")
	float SweepSpeed = 2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Light Sweep")
	float SweepResumeGraceTime = 1.5f;
	
	UFUNCTION(BlueprintCallable, Category="Light Sweep")
	void SetPlayerInLight(bool bPlayerInLight, float DeltaTime);
	
	FRotator StartRotation;
	
	virtual void Tick(float DeltaTime) override;
	
	FRotator SweepStartRelativeRotation;

public:	
	// Called every frame
	
	FTimerHandle LightDetectionTimer;
	
	void CheckForPlayerInLight();
	
	UFUNCTION(BlueprintCallable, Category = "LightSweep")
	void StartSweep();
	
	UFUNCTION(BlueprintCallable, Category = "LightSweep")
	void StopSweep();
	
};
