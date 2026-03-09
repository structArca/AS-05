#pragma once

/*04 - cpp*/
#include "04main.h"

int RunWindow(HINSTANCE hInstance)
{
	/*ウィンドウ作成*/
	NR(application.mainWindow.Open(APPNAME, hInstance, WndProc, {100, 100}, {1200, 900},
		{GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)}, 60));

	/*メッセージループ*/
	NR(messageloop.MainLoop(application.mainWindow.GetInfo().fps));

	/*ウィンドウ終了*/
	NR(application.mainWindow.Close());

	/*終了処理*/
	return messageloop.GetExitCode();
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpszmdLine, _In_ int nCmdShow)
{
	return RunWindow(hInstance);
}

/*共通WndProc*/
LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch(uMsg){
	case WM_CLOSE:
		NE(mainProc.Release());
		PostQuitMessage(0);
		NE(applicationState.Set(ApplicationState::AS_END));
		StopError("閉じます");
		return 0;
	}
	return applicationState.WndProcArray[u(applicationState.Get())](hwnd, uMsg, wParam, lParam);
}
/*各ApplicationStateでのWndProc*/
LRESULT CALLBACK WndProc_Start(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch(uMsg){
	case WM_CREATE:
		NR(applicationState.Set(ApplicationState::AS_MAIN));
		return 0;
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
LRESULT CALLBACK WndProc_Main(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static HDC hdc;
	static PAINTSTRUCT ps;
	switch(uMsg){
	case WM_PAINT:
		hdc = BeginPaint(hwnd, &ps);
		EndPaint(hwnd, &ps);
		return 0;
	case WM_LBUTTONDOWN:
		//NR(applicationState.Set(ApplicationState::AS_END));
		break;
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
LRESULT CALLBACK WndProc_End(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
