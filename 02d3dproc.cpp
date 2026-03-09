#pragma once
#include "02main.h"

bool D3DProc::Load(const WindowInfo &windowInfo)
{
	NR(base.Load(windowInfo));
	NR(shader.Load(base.GetInfo(), windowInfo));
	return true;
}
bool D3DProc::Release(void)
{
	NR(shader.Release());
	NR(base.Release());
	return true;
}
bool D3DProc::ReSize(const WindowInfo &windowInfo)
{
	NR(base.ReSize(windowInfo));
	NR(shader.ReSize(windowInfo));
	return true;
}
bool D3DProc::RenderStart()
{
	NR(base.RenderStart());
	NR(shader.RenderStart(base.GetInfo()));

	return true;
}
bool D3DProc::RenderEnd(void)
{
	NR(shader.RenderEnd());
	NR(base.RenderEnd());
	
	return true;
}
bool D3DProc::Present(void)
{
	NR(base.Present(0));

	return true;
}