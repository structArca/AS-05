#pragma once
#include "01main.h"

/*リソース作成*/
bool D3DTool::CreateCommittedResourceDef(ID3D12Device *&pmDevice, UINT64 heapWidth, UINT heapHeight, ID3D12Resource *&pmResource)
{
	NR(pmDevice);

	/*ヒーププロパティとリソースの設定*/
	static D3D12_HEAP_PROPERTIES prop;
	prop = d3dDefStruct.heapPropertiesDef;
	static D3D12_RESOURCE_DESC desc;
	desc = d3dDefStruct.resourceDescDef;
	desc.Width = heapWidth;
	desc.Height = heapHeight;

	/*リソースを生成*/
	HRFR(pmDevice->CreateCommittedResource(&prop, D3D12_HEAP_FLAG_NONE, &desc, 
		D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&pmResource)));
	NR(pmResource);

	return true;
}
/*マッピング(設定)*/
bool D3DTool::MapSetDef(ID3D12Resource *&pmResource, void *pSrc, UINT srcSize)
{
	NR(pmResource);
	NR(pSrc);

	static void *pMap = NULL;
	HRFR(pmResource->Map(0, NULL, &pMap));
	memcpy(pMap, pSrc, srcSize);
	pmResource->Unmap(0, NULL);
	pMap = NULL;


	return true;
}
class D3DTool d3dTool;

VectorParam PolarCoodinateParam::toVectorParam(void)
{
	static float radThetaXY, radThetaXZ;
	thetaXZ += moveX;
	thetaXY += moveY;
	moveX = 0.0f;
	moveY = 0.0f;
	thetaXY -= fl(i(thetaXY / 360.0f)) * 360.0f;
	thetaXZ -= fl(i(thetaXZ / 360.0f)) * 360.0f;
	radThetaXY = radf(thetaXY);
	radThetaXZ = radf(thetaXZ);
	return VectorParam{
		r * cosf(radThetaXY) * cosf(radThetaXZ),
		r * sinf(radThetaXY),
		r * cosf(radThetaXY) * sinf(radThetaXZ),
		0};
}

DirectX::XMMATRIX &ViewMatrixProc::toMatrix(bool fUseEyePolar)
{
	if(fUseEyePolar){
		eye = eyePolar.toVectorParam();
		/*視点と向く方向が同じだと警告ポップアップが出てクラッシュしてしまうので解決(画面上の上が上であり続けるようにする)
		これは最後の砦ではあるが初めからここ任せで良い(操作系でコントロールする処理内容ではないため)*/
		static PolarCoodinateParam upwardPolar;
		upwardPolar = eyePolar;
		upwardPolar.moveY = 1.0f;
		upward = upwardPolar.toVectorParam();
	}
	if(eye == target){/*視点と焦点が同じ場合、警告ポップアップが出てクラッシュしてしまう?ので解決(勝手に少しずらす)
		ただしこれは最後の砦なのでそもそもこうならないよう操作系でコントロールすること*/
		static bool fReCall = false;
		if(fReCall){
			StopError(MSG_ERROR_DEVELOPPER"\n再帰が失敗しています。\n変換を中止し前回と同じDirectX::XMMATRIXを返します。");
			return beforeReturnMatrix;
		}
		StopError("eye == target回避");
		if(fUseEyePolar){
			eyePolar.r = 1.0f;
		}else{
			eye.z += 1.0f;
		}
		fReCall = true;
		beforeReturnMatrix = toMatrix(fUseEyePolar);
		fReCall = false;
		return beforeReturnMatrix;
	}
	//upward.x += 1.0f;
	return beforeReturnMatrix = DirectX::XMMatrixLookAtLH(eye.toVector(), target.toVector(), upward.toVector());
}
DirectX::XMMATRIX WorldMatrixProc::toMatrix(void)
{
	return DirectX::XMMatrixTranslation(transition.x, transition.y, transition.z);
}
DirectX::XMMATRIX ProjectionMatrixProc::toMatrix(void)
{
	return DirectX::XMMatrixPerspectiveFovLH(projection.flFovAngleY, projection.flAspect, projection.flNearZ, projection.flFarZ);
}

bool ViewTypeProc::ResourceIndexAdd(UINT __vertexBufferIndex, UINT __indexBufferIndex, UINT __topologyTypeIndex)
{
	if(nResourceLen >= sizeof(resource) / sizeof(resource[0])){
		return StopError("ViewTypeProc::ResourceAdd()\nresource配列が足りません。");
	}
	resource[nResourceLen].vertexBufferIndex = __vertexBufferIndex;
	resource[nResourceLen].indexBufferIndex = __indexBufferIndex;
	resource[nResourceLen].topologyTypeIndex = u(__topologyTypeIndex);
	switch(__sc(TopologyTypeIndex, __topologyTypeIndex)){
	case TopologyTypeIndex::TTI_LINE:
		resource[nResourceLen].d3dPrimitiveTopologyType = D3D_PRIMITIVE_TOPOLOGY_LINELIST;
		break;
	case TopologyTypeIndex::TTI_LINE_STRIP:
		resource[nResourceLen].d3dPrimitiveTopologyType = D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
		break;
	case TopologyTypeIndex::TTI_TRIANGLE:
		resource[nResourceLen].d3dPrimitiveTopologyType = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
		break;
	case TopologyTypeIndex::TTI_TRIANGLE_STRIP:
		resource[nResourceLen].d3dPrimitiveTopologyType = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
		break;
	default:
		return StopError("TopologyTypeIndexに対してresource[nResourceLen].d3dPrimitiveTopologyTypeの割り当てが足りません。");
	}
	nResourceLen++;
	return true;
}


ViewTypeProc &ViewTypeProcArrayProc::operator[](UINT nIndex)
{
	if(nIndex >= u(ViewType::VT_MAX)){
		StopError("ViewTypeProcArrayProc::operator[](nIndex): nIndexが大きすぎます。");
		nIndex = 0;
	}
	return array[nIndex];
}




bool ViewTypeProcArrayProc::CursorDown(void)
{
	for(UINT iStart = u(cursor), i = 1, len = u(ViewType::VT_MAX); i < len; i++){
		if(array[(iStart + i) % len].info.state.IsEnabled()){
			cursor = __sc(ViewType, (iStart + i) % len);
			break;
		}
	}

	return true;
}
ViewType ViewTypeProcArrayProc::GetCursor(void)
{
	return cursor;
}

