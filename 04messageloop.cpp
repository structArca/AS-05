#pragma once
#include "04main.h"

/*FPSManager*/
bool FPSManager::Start(UINT __fps)
{
	fps = __fps;
	//NR(dwFrameTimeQueueArray.Load(fps * 2));
	return true;
}
bool FPSManager::ItsNextFrameTime(DWORD dwNow, DWORD nForwardTime/*前倒しカウント*/)
{
	if((dwNow + nForwardTime) - dwBeforeFrameTime > dw(1000.0f / fl(fps))){
		dwBeforeFrameTime = dwNow;
		return true;
	}

	return false;
}

/*MessageLoop*/
/*ウィンドウ自体の起動処理が終わるまで有効*/
bool MessageLoop::StartUpLoop(void)
{
	while(GetMessage(&msg, NULL, 0, 0) < 0){
		TranslateMessage(&msg);
		if(msg.message == WM_CREATE){
			DispatchMessage(&msg);
			break;
		}
		DispatchMessage(&msg);
	}

	return true;
}
bool MessageLoop::MainLoop(UINT fps)
{
	/*ウィンドウの起動処理が終わるまで*/
	NR(StartUpLoop());

	/*mainProcの初期設定*/
	NR(application.mainWindow.ReSizeCheck(false));
	NR(mainProc.Load(application.mainWindow));
	StopError("完了");

	/*ウィンドウ起動後*/
	NR(fpsManager.Start(fps));
	TCHAR tstr[TSTR_MAX+2] = {};
	UINT nCount = 0;
	DWORD dwSecStart = timeGetTime();
	UINT beforeSec = 0;

	while(true){
		if(PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)){
			if(msg.message == WM_QUIT){
				break;
			}
			TranslateMessage(&msg);
			NR(input.CheckByMsg(&msg));
			DispatchMessage(&msg);
		}else{
			if(fpsManager.ItsNextFrameTime(timeGetTime())){
				if(timeGetTime() - dwSecStart >= 1000){
					beforeSec = nCount;
					nCount = 0;
					dwSecStart = timeGetTime();
				}
				wsprintf(tstr, TEXT("%s - %3dfps"), APPNAME, beforeSec);
				nCount++;
				SetWindowText(application.mainWindow.GetInfo().hwnd, tstr);
				NR(input.CheckAll());
				NR(application.mainWindow.ReSizeCheck());
				NR(mainProc.Render(application.mainWindow.GetInfo()));
			}
		}
	}

	return true;
}
int MessageLoop::GetExitCode(void)
{
	return i(msg.wParam);
}

MessageLoop messageloop;