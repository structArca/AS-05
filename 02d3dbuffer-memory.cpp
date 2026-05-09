#pragma once
#include "02main.h"

bool ResourceBufferProc::Initialize(UINT __nElementByteSize, UINT __nUnitLen)
{
	NR(nElementByteSize = __nElementByteSize);
	NR(nUnitLen = __nUnitLen);
	return true;
}
bool ResourceBufferProc::Release(void)
{
	nUseLen = 0;
	nArrayLen = 0;
	nUnitLen = 0;

	if(pmResource){
		pmResource->Unmap(0, NULL);
		ReleaseP(pmResource);
	}
	map = NULL;

	return true;
}
/*n**Len系を更新しないことに注意*/
bool ResourceBufferProc::ReLoad(D3DBaseInfo &d3dBaseInfo, UINT nNewArrayLen)
{
	static bool fReturn;
	fReturn = true;

	if(nArrayLen){/*バッファを拡張*/
		/*古い変数を保持*/
		ID3D12Resource *pmResourceOld = pmResource;
		pmResource = NULL;
		void *mapOld = map;
		map = NULL;
		UINT nUnitLenSave = nUnitLen;
		UINT nArrayLenOld = nArrayLen;
		UINT nUseLenSave = nUseLen;

		nArrayLen = 0;
		/*新しいリソースを確保*/
		NR(ReLoad(d3dBaseInfo, nNewArrayLen));

		/*コピー*/
		NR(map);
		NR(mapOld);
		memcpy(map, mapOld, nArrayLenOld * nElementByteSize);

		/*古い方を解放*/
		pmResourceOld->Unmap(0, NULL);
		mapOld = NULL;
		ReleaseP(pmResourceOld);

		/*Len系を再設定*/
		nUnitLen = nUnitLenSave;
		nArrayLen = nNewArrayLen;
		nUseLen = nUseLenSave;

	}else{/*バッファを初期確保*/

		/*リソース作成*/
		NR(d3dTool.CreateCommittedResourceDef(d3dBaseInfo.pmDevice, nNewArrayLen * nElementByteSize, 1, pmResource));
		NR(pmResource);
		TCHAR tstr[120];
		wsprintf(tstr, TEXT("%dバイト確保"), nNewArrayLen * nElementByteSize);
		OutputDebugString(tstr);

		/*マッピング*/
		HRFR(pmResource->Map(0, NULL, __rp(void **, &map)));
		nArrayLen = nUnitLen = nNewArrayLen;
		nUseLen = 0;
	}

	fBufferReLoad = fReturn;

	return fReturn;
}

bool ResourceBufferProc::AddCheck(D3DBaseInfo &d3dBaseInfo)
{
	if(nUseLen >= nArrayLen){
		/*バッファが満タン*/
		NR(ReLoad(d3dBaseInfo, nArrayLen + nUnitLen));
	}

	return true;
}


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool ObjectVertexInfo::Initialize(UINT __nVertexLen)
{
	nVertexLen = __nVertexLen;
	return true;
}

#define __inputV(n) case n: v = v##n; break;

bool ObjectVertexInfo::SetIndex(UINT v0, UINT v1, UINT v2)
{
	static UINT v;
	for(UINT i = 0; i < nVertexLen; i++){
		switch(i){
		__inputV(0);
		__inputV(1);
		__inputV(2);
		default:
			return StopError(MSG_ERROR_DEVELOPPER);
		}
		indexArray[i] = v;
	}

	return true;
}

#undef __inputV

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////


bool VertexBufferProc::Initialize(UINT __nUnitLen)
{
	NR(ResourceBufferProc::Initialize(u(sizeof(Vertex)), __nUnitLen));
	return true;
}
bool VertexBufferProc::Release(void)
{
	NR(ResourceBufferProc::Release());
	viewInfo = {};
	return true;
}
VertexBufferInfo &VertexBufferProc::GetInfo(void)
{
	return *this;
}
bool VertexBufferProc::AddCheck(D3DBaseInfo &d3dBaseInfo)
{
	NR(ResourceBufferProc::AddCheck(d3dBaseInfo));
	if(fBufferReLoad){
		/*頂点バッファビューの設定*/
		viewInfo.BufferLocation = pmResource->GetGPUVirtualAddress();
		viewInfo.SizeInBytes = nArrayLen * sizeof(Vertex);
		viewInfo.StrideInBytes = u(sizeof(Vertex));
		fBufferReLoad = false;
	}
	return true;
}
UINT VertexBufferProc::GetLen(void)
{
	return nUseLen;
}
bool VertexBufferProc::Add(D3DBaseInfo &d3dBaseInfo, Vertex newV)
{
	NR(VertexBufferProc::AddCheck(d3dBaseInfo));
	
	__rp(Vertex *,map)[nUseLen++] = newV;

	return true;
}
bool VertexBufferProc::GetVertex(UINT nIndex, Vertex &getV)
{
	if(GetLen() <= nIndex){
		return StopError("指定されたindexはバッファ範囲外です。");
	}
	getV = __rp(Vertex *, map)[nIndex];
	return true;
}
bool VertexBufferProc::SetVertex(D3DBaseInfo &d3dBaseInfo, UINT nIndex, Vertex newV, UINT nAllowAddLen)
{
	static Vertex vOrigin = {};
	if(GetLen() <= nIndex){
		vOrigin.SetColor({1.0f, 0.0f, 0.0f, 1.0f});
		for(UINT i = 0; GetLen() <= nIndex && i < nAllowAddLen; i++){
			NR(Add(d3dBaseInfo, vOrigin));
		}
		if(GetLen() <= nIndex){
			return StopError("指定されたindexはバッファ範囲外です。");
		}
	}
	__rp(Vertex *, map)[nIndex] = newV;
	return true;
}




bool IndexBufferProc::Initialize(UINT __nUnitLen)
{
	NR(ResourceBufferProc::Initialize(u(sizeof(UINT)), __nUnitLen));
	return true;
}
bool IndexBufferProc::Release(void)
{
	NR(ResourceBufferProc::Release());
	viewInfo = {};
	return true;
}
IndexBufferInfo &IndexBufferProc::GetInfo(void)
{
	return *this;
}
bool IndexBufferProc::AddCheck(D3DBaseInfo &d3dBaseInfo)
{
	NR(ResourceBufferProc::AddCheck(d3dBaseInfo));
	if(fBufferReLoad){
		/*インデックスバッファビューの設定*/
		viewInfo.BufferLocation = pmResource->GetGPUVirtualAddress();
		viewInfo.Format = DXGI_FORMAT_R32_UINT;
		viewInfo.SizeInBytes = nArrayLen * sizeof(UINT);
		fBufferReLoad = false;
	}
	return true;
}
UINT IndexBufferProc::GetLen(void)
{
	return nUseLen;
}
bool IndexBufferProc::Add(D3DBaseInfo &d3dBaseInfo, UINT newU)
{
	NR(IndexBufferProc::AddCheck(d3dBaseInfo));
	
	__rp(UINT *,map)[nUseLen++] = newU;

	return true;
}
bool IndexBufferProc::GetIndex(UINT nIndex, UINT &getI)
{
	if(GetLen() <= nIndex){
		return StopError("指定されたindexはバッファ範囲外です。");
	}
	getI = __rp(UINT *, map)[nIndex];
	return true;
}
bool IndexBufferProc::SetIndex(D3DBaseInfo &d3dBaseInfo, UINT nIndex, UINT newI, UINT nAllowAddLen)
{
	if(GetLen() <= nIndex){
		for(UINT i = 0; GetLen() <= nIndex && i < nAllowAddLen; i++){
			NR(Add(d3dBaseInfo, 0));
		}
		if(GetLen() <= nIndex){
			return StopError("指定されたindexはバッファ範囲外です。");
		}
	}
	__rp(UINT *, map)[nIndex] = newI;
	return true;
}

bool IndexBufferProc::AddLastCopy(D3DBaseInfo &d3dBaseInfo)
{
	if(nUseLen > 0){/*既に1つないとコピーできない*/
		NR(Add(d3dBaseInfo, __rp(UINT *, map)[nUseLen-1]));
	}

	return true;
}

bool SelectObjectInfo::Initialize(UINT __nVertexLen, DirectX::XMFLOAT4 __color)
{
	NR(ObjectVertexInfo::Initialize(__nVertexLen));
	color = __color;
	return true;
}



///*頂点データ*/
		//Vertex vertices[] = {
		//	
		//	{DirectX::XMFLOAT3(-1.0f,  0.0f, 0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f)},
		//	{DirectX::XMFLOAT3( 1.0f,  0.0f, 0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f)},
		//	{DirectX::XMFLOAT3( 0.0f, -1.0f, 0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f)},
		//	{DirectX::XMFLOAT3( 0.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f)},
		//	{DirectX::XMFLOAT3( 0.0f,  0.0f,-1.0f), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f)},
		//	{DirectX::XMFLOAT3( 0.0f,  0.0f, 1.0f), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f)},

		//	{DirectX::XMFLOAT3(-1.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 0.5f)},
		//	{DirectX::XMFLOAT3( 0.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 1.0f)},
		//	{DirectX::XMFLOAT3( 1.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 1.0f)},
		//	{DirectX::XMFLOAT3( 2.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 0.5f)},
		//};


///*頂点バッファの生成*/{
//		/*頂点データ*/
//		Vertex vertices[] = {
//			
//			{DirectX::XMFLOAT3(-1.0f,  0.0f, 0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f)},
//			{DirectX::XMFLOAT3( 1.0f,  0.0f, 0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f)},
//			{DirectX::XMFLOAT3( 0.0f, -1.0f, 0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f)},
//			{DirectX::XMFLOAT3( 0.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f)},
//			{DirectX::XMFLOAT3( 0.0f,  0.0f,-1.0f), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f)},
//			{DirectX::XMFLOAT3( 0.0f,  0.0f, 1.0f), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f)},
//
//			{DirectX::XMFLOAT3(-1.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 0.5f)},
//			{DirectX::XMFLOAT3( 0.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 1.0f)},
//			{DirectX::XMFLOAT3( 1.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 1.0f)},
//			{DirectX::XMFLOAT3( 2.0f,  1.0f, 0.0f), DirectX::XMFLOAT4(0.75f, 0.75f, 0.75f, 0.5f)},
//		};
//
//		/*リソース作成*/
//		NR(d3dTool.CreateCommittedResourceDef(pmDevice, sizeof(vertices), 1, pmVertexBuffer));
//
//		/*マッピング(設定)*/
//		NR(d3dTool.MapSetDef(pmVertexBuffer, vertices, sizeof(vertices)));
//
//		/*頂点バッファビューの設定*/
//		vertexBufferView.BufferLocation = pmVertexBuffer->GetGPUVirtualAddress();
//		vertexBufferView.SizeInBytes = u(sizeof(vertices));
//		vertexBufferView.StrideInBytes = u(sizeof(Vertex));
//	}
//
//	/*インデックスバッファの生成*/{
//		/*インデックスデータ*/
//		UINT indices[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 4, 7};
//
//		/*リソース作成*/
//		NR(d3dTool.CreateCommittedResourceDef(pmDevice, sizeof(indices), 1, pmIndexBufferView));
//
//		/*マッピング(設定)*/
//		NR(d3dTool.MapSetDef(pmIndexBufferView, indices, sizeof(indices)));
//
//		/*インデックスバッファビューの設定*/
//		indexBufferView.BufferLocation = pmIndexBufferView->GetGPUVirtualAddress();
//		indexBufferView.Format = DXGI_FORMAT_R32_UINT;
//		indexBufferView.SizeInBytes = sizeof(indices);
//	}