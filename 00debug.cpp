#pragma once
#include "00main.h"

#ifdef DEVELOPPED_MODE
bool DebugProc::Release(void)
{
	ReleaseP(pmDebug);

	return true;
}
bool DebugProc::Load(void)
{
	/*初期設定*/{
		/*D3D12*/
		HRFR(D3D12GetDebugInterface(IID_PPV_ARGS(&pmDebug)));
		pmDebug->EnableDebugLayer();

		/*C*/
		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	}

	/*ブレークポイント設定*/{
		//_CrtSetBreakAlloc();
	}

	return true;
}
DebugProc::DebugProc(void)
{
	NRV(Load());
}
DebugProc::~DebugProc(void)
{
	pmDebug->EnableDebugLayer();
	NRV(Release());
}


DebugProc debug;
#endif