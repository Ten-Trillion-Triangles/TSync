// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AsyncTaskManager.h"
#include "AsyncFunctionLibrary.generated.h"

/**
 * 
 */
UCLASS()
class TSYNC_API UAsyncFunctionLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure)
	static AAsyncTaskManager* GetAsyncTaskManager();

	static UWorld* GetWorldRef();
};
