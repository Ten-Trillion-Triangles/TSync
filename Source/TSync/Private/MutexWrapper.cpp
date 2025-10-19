// Copyright (C) Ten Trillion Triangles LLC 2021 All Rights Reserved.


#include "MutexWrapper.h"

void UMutexWrapper::Lock()
{
	
	Mutex.Lock();
	
	
	
}

void UMutexWrapper::Unlock()
{
	Mutex.Unlock();
}
