// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.


#include "BpAsyncNode.h"
#include <thread>
#include "AsyncTaskManager.h"
#include "AsyncFunctionLibrary.h"



void UBpAsyncNode::Activate()
{
	Super::Activate();
	this->RegisterWithGameInstance(WorldContextRef);

	AAsyncTaskManager* TaskRef = UAsyncFunctionLibrary::GetAsyncTaskManager();
	int32 Priority = ENamedThreads::Type::AnyBackgroundThreadNormalTask;

	if(TaskRef)
	{
		Priority = TaskRef->DefaultThreadSetting;
	}

	
	AsyncTask(static_cast<ENamedThreads::Type>(Priority), [this] ()
	{
		Task.Broadcast();

		AsyncTask(ENamedThreads::GameThread, [this] ()
		{
			GameThreadTask.Broadcast();
			SetReadyToDestroy();
		});

	});
}

UBpAsyncNode* UBpAsyncNode::RunBackgroundTask(UObject* WorldContextObject)
{
	UBpAsyncNode* Node = NewObject<UBpAsyncNode>();
	Node->WorldContextRef = WorldContextObject;
	return Node;
}





