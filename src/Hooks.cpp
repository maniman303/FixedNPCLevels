#include "Hooks.h"
#include "ActorProcessor.h"

namespace Hooks
{
	void InitLoadGame::thunk(RE::Actor* aThis, RE::BGSLoadFormBuffer* buf)
	{
		InitLoadGame::Hook(aThis, buf);

		if (aThis == NULL)
		{
			return;
		}

		auto niObj = aThis->GetFullyLoaded3D();
		if (niObj == NULL)
		{
			return;
		}

        ActorProcessor::Process(aThis);
	}

	bool ShouldBackgroundClone::thunk(RE::Actor* aThis)
	{
		if (aThis == NULL)
		{
			return ShouldBackgroundClone::Hook(aThis);
		}

		ActorProcessor::Process(aThis);

		return ShouldBackgroundClone::Hook(aThis);
	}

	void Revert::thunk(RE::Actor* aThis, RE::BGSLoadFormBuffer* buf)
	{
		Revert::Hook(aThis, buf);

		if (aThis == NULL)
		{
			return;
		}

		ActorProcessor::Process(aThis);
	}

	void LoadGame::thunk(RE::Actor* aThis, RE::BGSLoadFormBuffer* buf)
	{
		if (aThis == NULL)
		{
			LoadGame::Hook(aThis, buf);
			
			return;
		}

		ActorProcessor::Process(aThis);

		LoadGame::Hook(aThis, buf);
	}
}