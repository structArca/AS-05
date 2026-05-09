#pragma once
#include "02main.h"

bool D3DBase::WaitGPU(void)
{
	NR(pmQueue);
	NR(pmFence);
	NR(hFenceEvent);

	/*シグナル処理*/
	HRFR(pmQueue->Signal(pmFence, nFenceCounter[nFrameIndex]));

	/*完了時にイベントを設定する*/
	HRFR(pmFence->SetEventOnCompletion(nFenceCounter[nFrameIndex], hFenceEvent));

	/*待機処理*/
	WaitForSingleObjectEx(hFenceEvent, INFINITE, false);

	/*カウンターを増やす*/
	nFenceCounter[nFrameIndex]++;

	return true;
}

bool D3DBase::Release(void)
{
	StopError("d3dRelease(): start");
	NR(state.IsEnabled());

	NR(state.Disable());

	/*GPU処理の完了を待機*/
	NR(WaitGPU());

	CloseH(hFenceEvent);
	ReleaseP(pmFence);
	ReleaseP(pmDescriptorHeapRenderTargetView);
	for(UINT i = 0; i < d3dConstant.nFrameMax; i++){
		ReleaseP(pmColorBuffer[i]);
	}
	ReleaseP(pmDepthBuffer);
	ReleaseP(pmDescriptorHeapDepthStencilView);
	ReleaseP(pmGraphicsCommandList);
	for(UINT i = 0; i < d3dConstant.nFrameMax; i++){
		ReleaseP(pmCommandAllocator[i]);
	}
	ReleaseP(pmSwapChain3);
	ReleaseP(pmQueue);
	ReleaseP(pmDevice);

	StopError("d3dRelease(): end");
	return true;
}

bool D3DBase::Load(const WindowInfo &windowInfo)
{
	NR(!state.IsEnabled());

	/*デバイスの生成*/
	HRFR(D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&pmDevice)));

	/*コマンドキューの作成*/{
		D3D12_COMMAND_QUEUE_DESC commandQueueDesc = {};
		commandQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		commandQueueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
		commandQueueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
		commandQueueDesc.NodeMask = 0;
		HRFR(pmDevice->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&pmQueue)));
	}

	/*スワップチェーンの生成*/{
		/*DXGIファクトリの生成*/
		IDXGIFactory4 *pFactory = NULL;
		HRFR(CreateDXGIFactory1(IID_PPV_ARGS(&pFactory)));

		/*スワップチェーンの設定*/
		DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
		swapChainDesc.BufferDesc.Width = windowInfo.bufferSize.cx;
		swapChainDesc.BufferDesc.Height = windowInfo.bufferSize.cy;
		swapChainDesc.BufferDesc.RefreshRate.Numerator = windowInfo.fps;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;/*bgraかも?*/
		swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = d3dConstant.nFrameMax;
		swapChainDesc.OutputWindow = windowInfo.hwnd;
		swapChainDesc.Windowed = true;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

		/*スワップチェーンの生成*/
		IDXGISwapChain *pSwapChain = NULL;
		if(FAILED(pFactory->CreateSwapChain(pmQueue, &swapChainDesc, &pSwapChain))){
			ReleaseP(pFactory);
			return StopError(MSG_ERROR_D3D_INITIALIZE);
		}

		/*IDXGISwapChain3を取得*/
		if(FAILED(pSwapChain->QueryInterface(IID_PPV_ARGS(&pmSwapChain3)))){
			ReleaseP(pFactory);
			ReleaseP(pSwapChain);
			return StopError(MSG_ERROR_D3D_INITIALIZE);
		}

		/*バックバッファ番号を取得*/
		nFrameIndex = pmSwapChain3->GetCurrentBackBufferIndex();

		/*解放*/
		ReleaseP(pFactory);
		ReleaseP(pSwapChain);
	}

	/*コマンドアロケーター*/{
		for(UINT i = 0; i < d3dConstant.nFrameMax; i++){
			HRFR(pmDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
				IID_PPV_ARGS(&pmCommandAllocator[i])));
		}
	}

	/*コマンドリストの生成*/{
		HRFR(pmDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
			pmCommandAllocator[nFrameIndex], NULL, IID_PPV_ARGS(&pmGraphicsCommandList)));
	}

	/*レンダーターゲットビューの作成*/{
		/*ディスクリプタヒープの設定*/
		D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc = {};
		descriptorHeapDesc.NumDescriptors = d3dConstant.nFrameMax;
		descriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		descriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		descriptorHeapDesc.NodeMask = 0;

		/*ディスクリプタヒープを生成*/
		HRFR(pmDevice->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&pmDescriptorHeapRenderTargetView)));

		D3D12_CPU_DESCRIPTOR_HANDLE handle = pmDescriptorHeapRenderTargetView->GetCPUDescriptorHandleForHeapStart();
		UINT incrementSize = pmDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

		D3D12_RENDER_TARGET_VIEW_DESC viewDesc;
		for(UINT i = 0; i < d3dConstant.nFrameMax; i++){
			HRFR(pmSwapChain3->GetBuffer(i, IID_PPV_ARGS(&pmColorBuffer[i])));

			viewDesc = {};
			viewDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			viewDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
			viewDesc.Texture2D.MipSlice = 0;
			viewDesc.Texture2D.PlaneSlice = 0;

			/*レンダーターゲットビューの生成*/
			pmDevice->CreateRenderTargetView(pmColorBuffer[i], &viewDesc, handle);
			hCPUDescriptorRenderTargetView[i] = handle;
			handle.ptr += incrementSize;
		}
	}

	/*深度ステンシルバッファの生成*/{
		D3D12_HEAP_PROPERTIES prop = d3dDefStruct.heapPropertiesDef;
		prop.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC resDesc = d3dDefStruct.resourceDescDef;
		resDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		resDesc.Width = windowInfo.bufferSize.cx;
		resDesc.Height = windowInfo.bufferSize.cy;
		resDesc.Format = DXGI_FORMAT_D32_FLOAT;
		resDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		resDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		D3D12_CLEAR_VALUE clearValue;
		clearValue.Format = DXGI_FORMAT_D32_FLOAT;
		clearValue.DepthStencil.Depth = 1.0f;
		clearValue.DepthStencil.Stencil = 0;

		HRFR(pmDevice->CreateCommittedResource(&prop, D3D12_HEAP_FLAG_NONE, &resDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE,
			&clearValue, IID_PPV_ARGS(&pmDepthBuffer)));

		/*ディスクリプタヒープの設定*/
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
		heapDesc.NumDescriptors = 1;
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		heapDesc.NodeMask = 0;

		HRFR(pmDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&pmDescriptorHeapDepthStencilView)));

		D3D12_CPU_DESCRIPTOR_HANDLE hCPUDescriptor = pmDescriptorHeapDepthStencilView->GetCPUDescriptorHandleForHeapStart();
		UINT incrementSize = pmDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

		D3D12_DEPTH_STENCIL_VIEW_DESC viewDesc = {};
		viewDesc.Format = DXGI_FORMAT_D32_FLOAT;
		viewDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
		viewDesc.Texture2D.MipSlice = 0;
		viewDesc.Flags = D3D12_DSV_FLAG_NONE;

		pmDevice->CreateDepthStencilView(pmDepthBuffer, &viewDesc, hCPUDescriptor);

		hCPUDescriptorDepthStencilView = hCPUDescriptor;
	}

	/*テクスチャ用ディスクリプタヒープの作成*/{
		D3D12_DESCRIPTOR_HEAP_DESC desc = {};
		desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.NumDescriptors = 2 * d3dConstant.nFrameMax;
		desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		desc.NodeMask = 0;

		HRFR(pmDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&pmDescriptorHeapTexture)));
	}

	/*フェンスの生成*/{
		/*フェンスカウンターをリセット*/
		for(UINT i = 0; i < d3dConstant.nFrameMax; i++){
			nFenceCounter[i] = 0;
		}

		/*フェンスの生成*/
		HRFR(pmDevice->CreateFence(nFenceCounter[nFrameIndex], D3D12_FENCE_FLAG_NONE,
			IID_PPV_ARGS(&pmFence)));

		nFenceCounter[nFrameIndex]++;

		/*イベントの生成*/
		NR(hFenceEvent = CreateEvent(NULL, FALSE, FALSE, NULL));
	}

	/*コマンドリストを閉じる*/
	HRFR(pmGraphicsCommandList->Close());

	NR(state.Enable());

	return true;
}

bool D3DBase::ReSize(const WindowInfo &windowInfo)
{
	/*バッファサイズ固定としているので何もすることなし！*/
	return true;
}


bool D3DBase::RenderStart(void)
{
	NR(nRenderingState == 0);

	/*コマンドの記録を開始*/
	HRFR(pmCommandAllocator[nFrameIndex]->Reset());
	pmGraphicsCommandList->Reset(pmCommandAllocator[nFrameIndex], NULL);

	/*リソースバリアの設定*/
	barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = pmColorBuffer[nFrameIndex];
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

	/*リソースバリア*/
	pmGraphicsCommandList->ResourceBarrier(1, &barrier);

	/*レンダーターゲットの設定*/
	pmGraphicsCommandList->OMSetRenderTargets(1, &hCPUDescriptorRenderTargetView[nFrameIndex], FALSE, &hCPUDescriptorDepthStencilView);

	/*クリアカラーの設定*/
	float clearColor[] = {0.25f, 0.25f, 0.25f, 1.0f};

	/*レンダーターゲットビューをクリア*/
	pmGraphicsCommandList->ClearRenderTargetView(hCPUDescriptorRenderTargetView[nFrameIndex], clearColor, 0, NULL);

	/*深度ステンシルビューをクリア.*/
    pmGraphicsCommandList->ClearDepthStencilView(hCPUDescriptorDepthStencilView, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	nRenderingState++;
	return true;
}

bool D3DBase::RenderEnd(void)
{
	NR(nRenderingState == 1);

	/*リソースバリアの設定*/
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = pmColorBuffer[nFrameIndex];
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

	/*リソースバリア*/
	pmGraphicsCommandList->ResourceBarrier(1, &barrier);

	/*コマンドの記録を終了*/
	HRFR(pmGraphicsCommandList->Close());

	/*コマンドを実行*/
	ID3D12CommandList *ppCmdList[] = {pmGraphicsCommandList};
	pmQueue->ExecuteCommandLists(1, ppCmdList);

	nRenderingState++;
	
	return true;
}

bool D3DBase::Present(UINT syncInterval)
{
	NR(nRenderingState == 2);
	/*画面に表示*/
	HRFR(pmSwapChain3->Present(syncInterval, 0));

	/*シグナル処理*/
	const ULONG64 currentValue = nFenceCounter[nFrameIndex];
	pmQueue->Signal(pmFence, currentValue);

	/*バックバッファ番号を更新*/
	nFrameIndex = pmSwapChain3->GetCurrentBackBufferIndex();

	/*次フレームの描画準備がまだであれば待機する*/
	if(pmFence->GetCompletedValue() < nFenceCounter[nFrameIndex]){
		pmFence->SetEventOnCompletion(nFenceCounter[nFrameIndex], hFenceEvent);
		WaitForSingleObjectEx(hFenceEvent, INFINITE, false);
	}

	/*次のフレームのフェンスカウンターを増やす*/
	nFenceCounter[nFrameIndex] = currentValue + 1;

	nRenderingState = 0;

	return true;
}

D3DBaseInfo &D3DBase::GetInfo(void)
{
	return *this;
}