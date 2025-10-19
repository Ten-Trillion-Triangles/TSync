// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "BpAsyncNode.generated.h"

/**
 * Contains classes to handle multithreading in blueprints. Supports Async Tasks and FRunnableThreads.
 */

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBackGroundTask);

UCLASS()
class TSYNC_API UBpAsyncNode : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	virtual void Activate() override;

	UPROPERTY(BlueprintAssignable)
	FBackGroundTask Task;

	UPROPERTY(BlueprintAssignable)
	FBackGroundTask GameThreadTask;

	UPROPERTY()
	UObject* WorldContextRef;

	//Constructor for our node.
	UFUNCTION(BlueprintCallable, meta=(BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject"), Category="rsl")
	static UBpAsyncNode* RunBackgroundTask(UObject* WorldContextObject);


	
};

