#pragma once
#include "02main.h"

/*受け取ったウィンドウのサイズに変換*/
bool ClientEreaInfo::SetViewPort(const WindowInfo &windowInfo)
{
	result.buffer.viewport.MinDepth = viewportDepth.min;
	result.buffer.viewport.MaxDepth = viewportDepth.max;
	result.buffer.viewport.TopLeftX = viewportRect.left * windowInfo.bufferSize.cx;
	result.buffer.viewport.TopLeftY = viewportRect.top * windowInfo.bufferSize.cy;
	result.buffer.viewport.Width = (viewportRect.right - viewportRect.left) * windowInfo.bufferSize.cx;
	result.buffer.viewport.Height = (viewportRect.bottom - viewportRect.top) * windowInfo.bufferSize.cy;

	result.client.viewport.MinDepth = viewportDepth.min;
	result.client.viewport.MaxDepth = viewportDepth.max;
	result.client.viewport.TopLeftX = viewportRect.left * windowInfo.clientSize.cx;
	result.client.viewport.TopLeftY = viewportRect.top * windowInfo.clientSize.cy;
	result.client.viewport.Width = (viewportRect.right - viewportRect.left) * windowInfo.clientSize.cx;
	result.client.viewport.Height = (viewportRect.bottom - viewportRect.top) * windowInfo.clientSize.cy;
	return true;
}
bool ClientEreaInfo::SetScissor(const WindowInfo &windowInfo)
{
	result.buffer.scissor.left = l(scissorRect.left * windowInfo.bufferSize.cx);
	result.buffer.scissor.top = l(scissorRect.top * windowInfo.bufferSize.cy);
	result.buffer.scissor.right = l(scissorRect.right * windowInfo.bufferSize.cx);
	result.buffer.scissor.bottom = l(scissorRect.bottom * windowInfo.bufferSize.cy);

	result.client.scissor.left = l(scissorRect.left * windowInfo.clientSize.cx);
	result.client.scissor.top = l(scissorRect.top * windowInfo.clientSize.cy);
	result.client.scissor.right = l(scissorRect.right * windowInfo.clientSize.cx);
	result.client.scissor.bottom = l(scissorRect.bottom * windowInfo.clientSize.cy);
	return true;
}



/*既定に設定*/
bool ClientEreaProc::SetDefault(void)
{
	/*描画領域*/
	for(UINT i = 0; i < arrayLen(info); i++){
		info[i].viewportRect.left = 1.0f * fl(i) / fl(ViewType::VT_MAX);
		info[i].viewportRect.top = 0.0f;
		info[i].viewportRect.right = 1.0f * fl(i+1) / fl(ViewType::VT_MAX);
		info[i].viewportRect.bottom = 1.0f;
		info[i].viewportDepth.min = 0.0f;
		info[i].viewportDepth.max = 1.0f;
	}

	/*クリッピング領域*/
	for(UINT i = 0; i < arrayLen(info); i++){
		info[i].scissorRect = info[i].viewportRect;
	}
	
	return true;
}
bool ClientEreaProc::ReSize(const WindowInfo &windowInfo)
{
	for(UINT i = 0; i < arrayLen(info); i++){
		NR(info[i].SetViewPort(windowInfo));
		NR(info[i].SetScissor(windowInfo));
	}
	return true;
}

ClientEreaInfoResult &ClientEreaProc::GetInfo(UINT nViewType)
{
	if(nViewType >= u(ViewType::VT_MAX)){
		StopError(MSG_ERROR_DEVELOPPER);
		nViewType = 0;
	}
	return info[nViewType].result;
}
