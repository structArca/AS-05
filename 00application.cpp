#pragma once

#include "00main.h"

/*StateCgangeable*/
bool StateChangeable::Enable(void)
{
	NR(Disable());
	fEnabled = true;
	return true;
}
bool StateChangeable::IsEnabled(void)
{
	return fEnabled;
}
bool StateChangeable::Disable(void)
{
	fEnabled = false;
	return true;
}

/*Window*/
bool WindowProc::Open(const TCHAR *__tstrClassName, HINSTANCE __hInstance, WNDPROC __lpfnWndProc,
		POINT __pos, SIZE __size, SIZE __bufferSize, UINT __fps)
{
	NR(tstrClassName = __tstrClassName);
	NR(hInstance = __hInstance);
	NR(lpfnWndProc = __lpfnWndProc);
	pos = __pos;
	size = __size;
	NR(fps = __fps);
	bufferSize = __bufferSize;

	WNDCLASS wc;
	wc.cbClsExtra = wc.cbWndExtra = 0;
	wc.style = CS_HREDRAW | CS_HREDRAW | CS_DBLCLKS;
	wc.hInstance = hInstance;
	wc.lpfnWndProc = lpfnWndProc;
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_CROSS);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = tstrClassName;
	wc.lpszMenuName = NULL;

	NR(RegisterClass(&wc));

	hwnd = CreateWindow(tstrClassName, tstrClassName, WS_OVERLAPPEDWINDOW | WS_VISIBLE,
		pos.x, pos.y, size.cx, size.cy, NULL, NULL, hInstance, NULL);
	NR(hwnd);

	GetClientRect(hwnd, &clientRect);

	NR(state.Enable());
	return true;
}
bool WindowProc::Close(void)
{
	NR(state.IsEnabled());
	NR(state.Disable());
	UnregisterClass(tstrClassName, hInstance);/*êÊÇ…é©ìÆÇ≈âèúÇ≥ÇÍÇ§ÇÈÇÃÇ≈ñﬂÇËílÇÕñ≥éã*/
	tstrClassName = NULL;
	hInstance = NULL;
	hwnd = NULL;
	return true;
}
const WindowInfo &WindowProc::GetInfo(void)
{
	return *this;
}
bool WindowProc::ReSizeCheck(bool fSaveBeforeSize)
{
	static RECT beforeRect = {-1, -1, -2, -2};
	GetWindowRect(hwnd, &rect);
	if(!IsSameRect(rect, beforeRect)){
		fReSize = true;
		if(fSaveBeforeSize){
			beforeRect = rect;
		}
	}else{
		fReSize = false;
	}
	pos.x = rect.left;
	pos.y = rect.top;
	size.cx = rect.right - rect.left;
	size.cy = rect.bottom - rect.top;
	GetClientRect(hwnd, &clientRect);
	clientSize.cx = clientRect.right - clientRect.left;
	clientSize.cy = clientRect.bottom - clientRect.top;

	return true;
}

Application application;

