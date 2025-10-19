// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MutexWrapper.h"
#include "AsyncTaskManager.generated.h"

//===========================================================================
// Enum Declarations
//===========================================================================

//Forward declaration for FRawThread. We need this to be able to reference it in AAsyncTaskManager.
class FRawThread;


//Enum that defines possible async tasks.
UENUM(BlueprintType)
enum class EAsyncTaskBp : uint8
{
	ETaskNone,
	ETaskGetCardCollection UMETA(DisplayName="Get Collection")
};

//===========================================================================
// Interface Declarations
//===========================================================================

/**Interface declaration for FRawThread. For some baffling reason we need to declare this empty class first.
 */
UINTERFACE(BlueprintType)
class URawThreadInterface : public UInterface
{
	GENERATED_BODY()
	
};

/**Interface implementation for FRawThread. After the above empty class declaration. We now need to declare
 * the actual class that acts as our interface.
 */ 
class IRawThreadInterface
{
	GENERATED_BODY()

public:
	/**
	 * Interface call to begin running any desired logic in our separate thread. This allows us to only need one FRunnable
	 * class to manage all raw threads.
	 * @param ReferenceObject Optional object that holds any logic or data our target object may need or desire.
	 * @param Command Optional command to pass to our target object for it to do some pre init logic.
	 * @param Options Optional list of params to pass to our target object.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ExecuteThreaded(UObject* ReferenceObject, const FString& Command, const TArray<FString>& Options);

public:
	/**
	 * Callback function to tell the original requesting object that the thread has finished.
	 * @param ReferenceObject Reference object that was used for logic, data, and other operations.
	 * @param Command Optional command returning from the thread. This may be used to help point the original requesting object
	 * in the direction of the desired logic to run back on the game thread.
	 * @param Params List of optional params returned from the thread.
	 * @note This should not be confused with OnThreadExit, which is used to tell the manager class of the thread
	 * that it has finished. This is Typically AAsyncTaskManager but if something else manages the thread it should be sent to that.
	 * In any case, this should never be sent to the thread manager directly.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void OnThreadFinished(UObject* ReferenceObject, const FString& Command, const TArray<FString>& Params);

	/**
	 * Callback interface for when a raw thread exits. Can be used to tell ASyncTaskManager
	 * or whoever else is listening that a thread has exited.
	 * @param Target Original target object we sent the first interface call to.
	 * @param ReferenceObject Reference object that holds any logic or data our target object may need or desire.
	 * @param Command Command string to pass back to thread manager.
	 * @param Options List of params to pass back to thread manager.
	 * @note This interface call should be sent to whoever is managing the raw thread directly.
	 * Normally, this is AASyncTaskManager but if something else manages the thread it should be sent to that.
	 * This should not be confused with OnThreadFinished, which is used to tell the object that started the thread request
	 * that the thread has finished.
	 */
	UFUNCTION()
	virtual void OnThreadExit(UObject* Target, UObject* ReferenceObject, const FString& Command, const TArray<FString>& Options);

	/*Example implementation of ExecuteThreaded for c++.*/
	//void ExecuteThreaded_Implementation(UObject* ReferenceObject, const FString& Command, const TArray<FString>& Options) override;

	/**How to check for the interface.

	UObject* MyObject;
	bool bSuccess = MyObject->Implements<URawThreadInterface>();
	*/

	/*Example implementation of ExecuteThreaded for blueprints.

	if(bSuccess)
	{
		IRawThreadInterface::Execute_ExecuteThreaded(MyObject, Command, Options);
	}
	*/
};


//===========================================================================
// Class Declarations
//===========================================================================

/** AsyncTaskManager: Provides a blueprint level implementation of async tasks and multithreading for Unreal Engine.
 * AsyncTaskManager is able to spawn background threads and execute logic based on a defined enum: EAsyncTaskBp.
 * Support for mutexes is provided with the "lock" and "unlock" functions. This wraps a special mutex holding class-
 * "UMutexWrapper" and maps each mutex to a case-insensitive string. See UMutexWrapper for more details on that implementation.
 */ 
UCLASS(Blueprintable)
class TSYNC_API AAsyncTaskManager : public AActor, public IRawThreadInterface
{
	GENERATED_BODY()
	
public:

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAASyncTaskManagerDelegate, UObject*, Object);
	// Sets default values for this actor's properties
	AAsyncTaskManager();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

//==================================================== Class Variables =================================================

	//Delegate handle to broadcast when a task has been cleared.
	UPROPERTY(BlueprintReadOnly)
	FAASyncTaskManagerDelegate OnTaskComplete;

	UPROPERTY()
	TMap<FString, UMutexWrapper*> MutexMap;

	UPROPERTY()
	TMap<FString, bool> GThreadLocks;

	//List of active raw threads. Used to hold them in memory until they exit.
	TArray<TSharedPtr<FRawThread>> ActiveThreads;

	int32 DefaultThreadSetting = ENamedThreads::Type::AnyBackgroundThreadNormalTask;

	

//============================================== End of Class Variables ================================================	

	/**
	 * Execute a given Async task
	 * @param Task Enum that denotes the given task we want to run. Can be used to switch into various blueprint events as desired.
	 * @param Requester Object pointer to the object that requested the Async task. Is used to verify the delegate is returned-
	 * correctly to it's sender.
	 */
	UFUNCTION(BlueprintCallable)
	void ExecuteTask(EAsyncTaskBp Task, UObject* Requester);


	/**
	 * Locks a mutex.
	 * @param Mutex Mutex ID you wish to lock. Will create a new one if it does not exist.
	 */
	UFUNCTION(BlueprintCallable)
	void Lock(FString Mutex);

	/**
	 * Unlocks a mutex if it exists.
	 * @param Mutex Id of the mutex to unlock.
	 */
	UFUNCTION(BlueprintCallable)
	void Unlock(FString Mutex);

	
	//Creates an RAII scope locked mutex.
	UFUNCTION(BlueprintCallable)
	UMutexWrapper* ScopeLock();

	/**
	 * Convenience function that creates a lock that can be used for locking logic on the game thread.
	 * This abstracts the complexity of having to create a TMap and checking the TMap manually.
	 * @param Lock String that acts as our lock. Will be converted to lowercase to remove case sensitive issues.
	 */
	UFUNCTION(BlueprintCallable)
	void GameThreadLock(FString Lock);

	/**
	 * Convenience function that unlocks a lock placed on the game thread. See the function GameThreadLock() for more details.
	 * @param Lock The lock we wish to unlock. This will be turned to lower case to remove case sensitive issues.
	 */
	UFUNCTION(BlueprintCallable)
	void GameThreadUnlock(FString Lock);


	/**
	 * Checks if a game thread lock has been applied. 
	 * @param Lock The string that is holding the lock. This is turned to lowercase to prevent cased sensitive issues.
	 * @return Returns true if the GThreadLocks map key pair is true.
	 */
	UFUNCTION(BlueprintPure)
	bool IsGameThreadLocked(FString Lock);


	/**
	 * Starts a raw FRunnable thread that is able to transmit interface calls to it's target.
	 * @param Target Optional target object to call an interface against.
	 * @param ReferenceObject Optional reference object that may contain data, functions, or other required logic.
	 * @param Command Optional command to instruct the target object (or ASyncTaskManager if Target is nullptr) on expected behavior.
	 * @param Options Optional list of params.
	 * @note If no Target or Command are specified a fatal error will occur. At least one must be specified.
	 */
	UFUNCTION(BlueprintCallable)
	void StartRawThread(FString ThreadName,
		UObject* Target, UObject* ReferenceObject,
		const FString& Command,
		const TArray<FString>& Options,
		bool AutoStopThread = true);

	//Scan through the array of raw threads and destroy them.
	void GarbageCollectThreads();

	/**
	 * Sets default thread priority.
	 * @param Priority 0: any background task, 1: any high priority task, 2: any background thread, 3: Any high priority thread.
	 */
	UFUNCTION(BlueprintCallable)
	void SetThreadPriority(int32 Priority);


	/**
	 * Kill a thread that's under manual control.
	 * @param ThreadName Name of the thread to kill.
	 */
	UFUNCTION(BlueprintCallable)
	void KillThread(const FString ThreadName);

	
//==================================================== Interface Implementations ================================================	

	/**
	 * Interface for when a thread exits.
	 * @param Target Original target that we called using ExecuteThreaded.
	 * @param ReferenceObject Reference object we sent to ExecuteThreaded.
	 * @param Command Optional command being returned from Target.
	 * @param Options List of params returned from Target.
	 */
	virtual void OnThreadExit(UObject* Target, UObject* ReferenceObject, const FString& Command, const TArray<FString>& Options) override;


	/**
	 * Interface implementation to execute threaded logic from IRawThreadInterface.
	 * This is an edge case if a Target was not specified when Constructing FRawThread.
	 * @param ReferenceObject Optional reference object that may contain data, functions, or other required logic.
	 * @param Command Optional command to instruct AsyncTaskManager to do some pre init logic before sending an interface call.
	 * @param Options Optional list of params to pass to our target object.
	 */
	void ExecuteThreaded_Implementation(UObject* ReferenceObject, const FString& Command, const TArray<FString>& Options) override;
	
};

/**
 * Handler class for raw threads. Supports a target uobject that an interface call can be passed to do work.
 */
class FRawThread : FRunnable
{
public:
	/**
	 * Constructor for FRawThread that allows passing a target UObject for interface calls and optional params.
	 * @param ThreadName Name of the thread to pass to FRunnable.
	 * @param Target Optional target to call an interface against.
	 * @param ReferenceObject Optional reference object that may contain data, functions, or other required logic.
	 * @param Command Optional command to instruct AsyncTaskManager to do some pre init logic before sending an interface call.
	 * @param bAutoStop If false this thread must be stopped manually.
	 * @param Options Optional array of params.
	 */
	FRawThread(
		FString ThreadName = "",
		UObject* Target = nullptr,
		UObject* ReferenceObject = nullptr,
		AAsyncTaskManager* TaskRef = nullptr,
		FString Command = "",
		TArray<FString> Options = TArray<FString>(),
		bool bAutoStop = true)
	{
		//Initialize optional instructions to be passed forward.
		InterfaceTarget = Target;
		ReferenceTarget = ReferenceObject;
		TaskManager = TaskRef;
		CommandString = Command;
		Params = Options;
		Autostop = bAutoStop;

		//We need a default for safety reasons here. This really should not be null but is valid to do so when during testing.
		if(ThreadName.IsEmpty())
		{
			ThreadName = "RawThreadDefault";
		}

		ThreadNameRef = ThreadName;

		//Start our thread. Options will be evaluated at Init(). Will bail if the options do not point to anything at all.
		Thread = FRunnableThread::Create(this, *ThreadName);
	}

	UObject* InterfaceTarget = nullptr;
	UObject* ReferenceTarget = nullptr;
	AAsyncTaskManager* TaskManager = nullptr;
	FString CommandString;
	TArray<FString> Params;
	bool bReadyForDestroy = false;
	bool Autostop;
	FString ThreadNameRef;
	

	//Thread manager to control our FRunnable thread.
	FRunnableThread* Thread;

	//Override FRunnable systems.
	virtual bool Init() override;
	virtual uint32 Run() override;
	virtual void Exit() override;
	virtual void Stop() override;


	
};



