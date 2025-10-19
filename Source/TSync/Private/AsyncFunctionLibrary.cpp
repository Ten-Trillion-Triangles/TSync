// Fill out your copyright notice in the Description page of Project Settings.


#include "AsyncFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"


AAsyncTaskManager* UAsyncFunctionLibrary::GetAsyncTaskManager()
{
	TArray<AActor*> Actors;
	TSubclassOf<AAsyncTaskManager> Subclass;
	UGameplayStatics::GetAllActorsOfClass(GetWorldRef(), Subclass, Actors);

	for(auto& Actor : Actors)
	{
		AAsyncTaskManager* Task = Cast<AAsyncTaskManager>(Actor);
		if(Task)
		{
			return Task;
		}
			
	}

	return nullptr;
}

UWorld* UAsyncFunctionLibrary::GetWorldRef()
{
	for (FWorldContext const& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
		{
			return Context.World();
		}
	}

	return nullptr;
}



