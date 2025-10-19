// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MutexWrapper.generated.h"

/** UMutexWrapper: Wrapper class around FCriticalSection that is safe to use in USpecifier macro based classes and properties.
 * Implements mutexes in a low level way using FCriticalSection. We have to do this low level because we can't detect scope-
 * from inside blueprints and we need to be able to lock from Either C++ or blueprints.
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class TSYNC_API UMutexWrapper : public UObject
{
	GENERATED_BODY()

public:

	FCriticalSection Mutex;



	//Lock mutex.
	UFUNCTION()
	void Lock();

	//Unlock mutex.
	UFUNCTION()
	void Unlock();
};
