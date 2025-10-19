// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.


#include "AsyncTaskManager.h"
#include "Async/Async.h"



/**
 * Called when a thread exits.
 *
 * @param Target the target object
 * @param ReferenceObject the reference object
 * @param Command the command string
 * @param Options array of options
 */
void IRawThreadInterface::OnThreadExit(UObject* Target, UObject* ReferenceObject, const FString& Command,
	const TArray<FString>& Options)
{
	return; //No default implementation.
}

// Sets default values
AAsyncTaskManager::AAsyncTaskManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AAsyncTaskManager::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AAsyncTaskManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}





/**
* Execute a given Async task
* @param Task Enum that denotes the given task we want to run. Can be used to switch into various blueprint events as desired.
*/
void AAsyncTaskManager::ExecuteTask(EAsyncTaskBp Task, UObject* Requester)
{
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [this, Task, Requester]()
   {
	   switch (Task)
	   {
	   case EAsyncTaskBp::ETaskNone:
	   	break;

	   case EAsyncTaskBp::ETaskGetCardCollection:
	   	break;
	   }
   });

	//Broadcast to all requesters that this task has concluded.
	OnTaskComplete.Broadcast(Requester);
	
}






/**
* Locks a mutex.
* @param Mutex Mutex ID you wish to lock. Will create a new one if it does not exist.
*/
void AAsyncTaskManager::Lock(FString Mutex)
{

	//Force to lower for idiot proofing.
	Mutex = Mutex.ToLower();

	//Write to existing reference if it exists.
	if(MutexMap.Contains(Mutex))
	{
		if(MutexMap.FindRef(Mutex))
		{
			MutexMap.FindRef(Mutex)->Lock();
		}
		
	}

	//Create new object if it does not.
	else
	{
		UMutexWrapper* Wrapper = NewObject<UMutexWrapper>();
		MutexMap.Add(Mutex, Wrapper);
		Wrapper->Lock();
	}
	
}




/**
* Unlocks a mutex if it exists.
* @param Mutex Id of the mutex to unlock.
*/
void AAsyncTaskManager::Unlock(FString Mutex)
{
	//Unlock if the mutex exists.
	if(MutexMap.Contains(Mutex))
	{
		if(MutexMap.FindRef(Mutex))
		{
			MutexMap.FindRef(Mutex)->Unlock();
		}
		
	}
}

UMutexWrapper* AAsyncTaskManager::ScopeLock()
{
	UMutexWrapper* Wrapper = NewObject<UMutexWrapper>();
	FScopeLock Lock(&Wrapper->Mutex);
	return Wrapper;
}



void AAsyncTaskManager::GameThreadLock(FString Lock)
{
	Lock = Lock.ToLower(); //Force to lower to make case insensitive.
	GThreadLocks.Emplace(Lock, true); //Apply our lock.
}


void AAsyncTaskManager::GameThreadUnlock(FString Lock)
{
	Lock = Lock.ToLower(); //Force to lower to make case insensitive.
	GThreadLocks.Emplace(Lock, false); //Remove our lock.
}



bool AAsyncTaskManager::IsGameThreadLocked(FString Lock)
{
	TArray<FString> Keys;
	GThreadLocks.GetKeys(Keys);

	if(!Keys.Contains(Lock.ToLower()))
	{
		return false; //If the key does not exist then the lock is not held.
	}

	return GThreadLocks.FindRef(Lock.ToLower()); //Return the status of our lock.
}



/* Starts a raw FRunnable thread that is able to transmit interface calls to it's target.
 * @param Target Optional target object to call an interface against.
 * @param ReferenceObject Optional reference object that may contain data, functions, or other required logic.
 * @param Command Optional command to instruct the target object (or ASyncTaskManager if Target is nullptr) on expected behavior.
 * @param Options Optional list of params.
 * @note If no Target or Command are specified a fatal error will occur. At least one must be specified.
 */
void AAsyncTaskManager::StartRawThread(FString ThreadName, UObject* Target, UObject* ReferenceObject, const FString& Command,
	const TArray<FString>& Options, bool AutoStopThread)
{
	//Fatal error occurs if neither the Target or Command are specified.
	if(!Target || Command.IsEmpty())
	{
		//UE_LOG(RevThreading, Fatal, TEXT("No target or command was specified. in StartRawThread @AsyncTaskManager.cpp"));
		return;
	}

	Lock("{<raw thread>}");
	//Construct the RawThread object. This will automatically start the process of spinning up our thread in it's constructor.
	TSharedPtr<FRawThread> RawThread = MakeShareable(new FRawThread(ThreadName, Target, ReferenceObject, this, Command, Options, AutoStopThread));
	ActiveThreads.Add(RawThread);
	Unlock("{<raw thread>}");

	
}

void AAsyncTaskManager::GarbageCollectThreads()
{
	int32 Index = 0;
	TArray<int32> Indexes;

	//Find all threads that are ready for destruction.
	for(auto &Thread : ActiveThreads)
	{
		if(Thread->bReadyForDestroy)
		{
			Indexes.Add(Index);
		}
	}

	Lock("{<raw thread>}");
	//Remove all threads that are ready for destruction.
	for(auto& IndexTarget : Indexes)
	{
		ActiveThreads.RemoveAt(IndexTarget);
	}
	Unlock("{<raw thread>}");
}

void AAsyncTaskManager::SetThreadPriority(int32 Priority)
{
	switch(Priority)
	{
	case 0:
		DefaultThreadSetting = ENamedThreads::Type::AnyBackgroundThreadNormalTask;
		break;

	case 1:
		DefaultThreadSetting = ENamedThreads::Type::AnyHiPriThreadNormalTask;
		break;

	case 2:
		DefaultThreadSetting = ENamedThreads::Type::BackgroundThreadPriority;
		break;

	case 3:
		DefaultThreadSetting = ENamedThreads::Type::BackgroundThreadPriority;
		break;

	default:
		return;
	}
}



void AAsyncTaskManager::KillThread(const FString ThreadName)
{
	for(auto& Elem: ActiveThreads)
	{
		if(Elem->ThreadNameRef.ToLower() == ThreadName.ToLower())
		{
			Lock("{<raw thread>}");
			Elem->Autostop = true;
			Unlock("{<raw thread>}");
		}
	}
}


//Override for AAsyncTaskManager implementation of IRawThreadInterface::OnThreadExit().
void AAsyncTaskManager::OnThreadExit(UObject* Target, UObject* ReferenceObject, const FString& Command,
	const TArray<FString>& Options)
{

	AsyncTask(ENamedThreads::GameThread, [this, Target, ReferenceObject, Command, Options] ()
	{
		bool bHasInterface = Target->Implements<URawThreadInterface>();
	if(bHasInterface)
	{
		IRawThreadInterface::Execute_OnThreadFinished(Target, ReferenceObject, Command, Options);
	}
	});
	
	
}




/**
 * Executes the threaded implementation of the AAsyncTaskManager class.
 *
 * @param ReferenceObject The object reference
 * @param Command The command string
 * @param Options The array of options
 *
 * @return void
 *
 * @throws ErrorType Description of any potential errors
 */
void AAsyncTaskManager::ExecuteThreaded_Implementation(UObject* ReferenceObject, const FString& Command,
	const TArray<FString>& Options)
{
	return; //TODO: Implement.
}


//Overrides for FRunnable
bool FRawThread::Init()
{
	//Neither an interface target nor a command has been passed so this points to nothing.
	//As such we need to just fail out here.
	if(!InterfaceTarget && CommandString.IsEmpty())
	{
		return false;
	}
	
	return true; //We have a valid target, so we're good to go.
}


/**
 * Runs the raw thread, checking for a valid target and implementing the interface.
 *
 * @return 0 if successful
 */
uint32 FRawThread::Run()
{
	//Check if our target is valid.
	if(InterfaceTarget)
	{
		bool Impliments = InterfaceTarget->Implements<URawThreadInterface>();

		if(Impliments)
		{
			IRawThreadInterface::Execute_ExecuteThreaded(InterfaceTarget, ReferenceTarget, CommandString, Params);
		}


		if(Autostop == false)
		{
			while(Autostop == false)
			{
				//volatile double CurrentTime = FGenericPlatformTime::Seconds(); //force the loop to be compiled and exist.
			}
		}
		
		return 0;
	}

	if(!CommandString.IsEmpty())
	{
		if(TaskManager)
		{
			bool Impliments = TaskManager->Implements<URawThreadInterface>();
			if(Impliments)
			{
				IRawThreadInterface::Execute_ExecuteThreaded(TaskManager, ReferenceTarget, CommandString, Params);
				return 0;
			}
		}
		
	}

	//No target or command was passed so we need to exit.
	//UE_LOG(RevThreading, Warning, TEXT("No valid command or target was passed to FRawThread. Exiting."));
	return 0;
}



void FRawThread::Exit()
{
	bReadyForDestroy = true;
	TaskManager->GarbageCollectThreads();
	TaskManager->OnThreadExit(InterfaceTarget, ReferenceTarget, CommandString, Params);
}



void FRawThread::Stop()
{
	//UE_LOG(RevThreading, Log, TEXT("Stopping thread"));
}



