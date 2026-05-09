#pragma once
#include "03main.h"

/*vertexBufferとindexBufferの両方を追加することに注意*/
bool MainProc::AddVertexAtLast(ResourceBufferIndexInfo resourceIndex, Vertex v, UINT &nIndexGet)
{
	static UINT nIndexOfNewVertexInVertexBuffer;
	nIndexOfNewVertexInVertexBuffer = vertexBuffer[resourceIndex.vertexBufferIndex].GetLen();
	NR(vertexBuffer[resourceIndex.vertexBufferIndex].Add(d3d.base.GetInfo(), v));
	NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), nIndexOfNewVertexInVertexBuffer));
	nIndexGet = nIndexOfNewVertexInVertexBuffer;
	return true;
}
bool MainProc::AddVertexAtLast(ResourceBufferIndexInfo resourceIndex, Vertex v)
{
	static UINT nIndexGet;
	NR(AddVertexAtLast(resourceIndex, v, nIndexGet));
	return true;
}
bool MainProc::AddVertexOfTetrahedronTop(ResourceBufferIndexInfo resourceIndex, ObjectVertexInfo buttomSurface, Vertex v, bool fReSetSelect)
{
	static UINT nTopIndex;
	switch(__sc(TopologyTypeIndex, resourceIndex.topologyTypeIndex)){
	case TopologyTypeIndex::TTI_LINE:
	case TopologyTypeIndex::TTI_LINE_STRIP:
		return StopError("底面に辺が指定されています面を指定してください");
		break;
	case TopologyTypeIndex::TTI_TRIANGLE:
	{
		NR(buttomSurface.nVertexLen == 3);
		/*vertexBuffer: 頂点を追加*/
		nTopIndex = vertexBuffer[resourceIndex.vertexBufferIndex].GetLen();
		NR(vertexBuffer[resourceIndex.vertexBufferIndex].Add(d3d.base.GetInfo(), v));
		/*indexBuffer: 頂点のindexを全て追加*/
		for(UINT i = 0; i < 3; i++){
			NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[i]));
			NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[(i+1)%3]));
			NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), nTopIndex));
		}
		/*selectObject: 選択を変更*/
		if(fReSetSelect){
			NR(selectObject.SetIndex(nTopIndex, buttomSurface.indexArray[0], buttomSurface.indexArray[1]));
		}
		break;
	}
	case TopologyTypeIndex::TTI_TRIANGLE_STRIP:
	{
		NR(buttomSurface.nVertexLen == 3);
		/*indexBuffer: 無効な三角形を作る*/
		NR(indexBuffer[resourceIndex.indexBufferIndex].AddLastCopy(d3d.base.GetInfo()));
		/*vertexBuffer: 頂点を追加*/
		nTopIndex = vertexBuffer[resourceIndex.vertexBufferIndex].GetLen();
		NR(vertexBuffer[resourceIndex.vertexBufferIndex].Add(d3d.base.GetInfo(), v));
		/*indexBuffer: 頂点のindexを全て追加*/
		NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[0]));
		NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[1]));
		NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), nTopIndex));
		NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[2]));
		NR(indexBuffer[resourceIndex.indexBufferIndex].Add(d3d.base.GetInfo(), buttomSurface.indexArray[0]));
		/*selectObject: 選択を変更*/
		if(fReSetSelect){
			NR(selectObject.SetIndex(nTopIndex, buttomSurface.indexArray[0], buttomSurface.indexArray[1]));
		}   
		break;
	}
	default:
		return StopError(MSG_ERROR_DEVELOPPER);
	}

	return true;
}
bool MainProc::ReSetSelectObjectResource(void)
{
	static Vertex v;
	for(UINT i = 0; i < selectObject.nVertexLen; i++){
		/*i番目の選択中の頂点を色をselectObject.colorにしてvertexBufferのi番目にコピー*/
		NR(vertexBuffer[u(VertexBufferIndex::VBI_MODEL)].GetVertex(selectObject.indexArray[i], v));
		NR(vertexBuffer[u(VertexBufferIndex::VBI_SELECT_OBJECT)].SetVertex(d3d.base.GetInfo(), i, v.SetColor(selectObject.color), 1));
		NR(indexBuffer[u(IndexBufferIndex::IBI_SELECT_OBJECT)].SetIndex(d3d.base.GetInfo(), i, i, 1));
	}
	return true;
}


bool MainProc::Release(void)
{
	NR(state.IsEnabled());
	NR(state.Disable());

	for(UINT i = 0; i < u(IndexBufferIndex::IBI_MAX); i++){
		NR(indexBuffer[i].Release());
	}
	for(UINT i = 0; i < u(VertexBufferIndex::VBI_MAX); i++){
		NR(vertexBuffer[i].Release());
	}

	NR(d3d.Release());
	return true;
}
bool MainProc::Load(WindowProc &window)
{
	NR(!state.IsEnabled());
	StopErrorEx("windowInfo.clientSize.cx", true, u(window.GetInfo().clientSize.cx));

	NR(d3d.Load(window.GetInfo()));

	for(UINT i = 0; i < u(VertexBufferIndex::VBI_MAX); i++){
		NR(vertexBuffer[i].Initialize(d3dConstant.nVertexBufferUnitLen));
	}
	for(UINT i = 0; i < u(IndexBufferIndex::IBI_MAX); i++){
		NR(indexBuffer[i].Initialize(d3dConstant.nIndexBufferUnitLen));
	}

	NR(state.Enable());

	/*頂点の追加*/
	float flAxisSize = 1000.0f;
	Vertex axisVertex[] ={
		{DirectX::XMFLOAT3( -flAxisSize,  0.0f,  0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  flAxisSize,  0.0f,  0.0f), DirectX::XMFLOAT4(1.00f, 0.00f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  0.0f, -flAxisSize,  0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  0.0f,  flAxisSize,  0.0f), DirectX::XMFLOAT4(0.00f, 1.00f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  0.0f,  0.0f, -flAxisSize), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  0.0f,  0.0f,  flAxisSize), DirectX::XMFLOAT4(0.00f, 0.00f, 1.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},

		{DirectX::XMFLOAT3(  0.5f,  0.5f,  0.5f), DirectX::XMFLOAT4(0.00f, 0.00f, 0.50f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  -2.5f,  -2.5f,  -2.5f), DirectX::XMFLOAT4(0.00f, 0.00f, 0.50f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},

		/*カーソルを追従する頂点*/
		{DirectX::XMFLOAT3(  0.0f,  0.0f,  0.0f), DirectX::XMFLOAT4(0.50f, 0.50f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(  0.0f,  0.0f,  0.0f), DirectX::XMFLOAT4(0.50f, 0.50f, 0.00f, 1.0f), DirectX::XMFLOAT2(0.0f, 0.0f)},

	};
	for(UINT i = 0; i < sizeof(axisVertex) / sizeof(axisVertex[0]); i++){
		NR(vertexBuffer[u(VertexBufferIndex::VBI_AXIS)].Add(d3d.base.GetInfo(), axisVertex[i]));
	}

	/*インデックスの追加*/
	UINT axisIndex[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 10, 11, 12, 13, 10};
	for(UINT i = 0; i < sizeof(axisIndex) / sizeof(axisIndex[0]); i++){
		NR(indexBuffer[u(IndexBufferIndex::IBI_AXIS)].Add(d3d.base.GetInfo(), axisIndex[i]));
	}

	Vertex textureVertexes[] = {
		/*テクスチャ頂点*/
		{DirectX::XMFLOAT3(  -1.0f,  1.0f,  0.0f), DirectX::XMFLOAT4(), DirectX::XMFLOAT2(0.0f, 0.0f)},
		{DirectX::XMFLOAT3(   1.0f,  1.0f,  0.0f), DirectX::XMFLOAT4(), DirectX::XMFLOAT2(1.0f, 0.0f)},
		{DirectX::XMFLOAT3(   1.0f, -1.0f,  0.0f), DirectX::XMFLOAT4(), DirectX::XMFLOAT2(1.0f, 1.0f)},
		{DirectX::XMFLOAT3(  -1.0f, -1.0f,  0.0f), DirectX::XMFLOAT4(), DirectX::XMFLOAT2(0.0f, 1.0f)},
	};
	for(UINT i = 0; i < sizeof(textureVertexes) / sizeof(textureVertexes[0]); i++){
		NR(vertexBuffer[u(VertexBufferIndex::VBI_TEXTURE)].Add(d3d.base.GetInfo(), textureVertexes[i]));
	}

	/*インデックスの追加*/
	UINT textureIndex[] = {0, 1, 2, 3, 0};
	for(UINT i = 0; i < sizeof(textureIndex) / sizeof(textureIndex[0]); i++){
		NR(indexBuffer[u(IndexBufferIndex::IBI_TEXTURE)].Add(d3d.base.GetInfo(), textureIndex[i]));
	}

	/*描画域を初期化*/
	NR(clientErea.SetDefault());

	/*各ViewTypeが参照するリソースバッファを指定*/
	NR(viewType[u(ViewType::VT_SPHERE)].ResourceIndexAdd(u(VertexBufferIndex::VBI_AXIS), u(IndexBufferIndex::IBI_AXIS), u(TopologyTypeIndex::TTI_LINE)));
	NR(viewType[u(ViewType::VT_SPHERE)].ResourceIndexAdd(u(VertexBufferIndex::VBI_MODEL), u(IndexBufferIndex::IBI_MODEL), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));
	NR(viewType[u(ViewType::VT_SPHERE)].ResourceIndexAdd(u(VertexBufferIndex::VBI_SELECT_OBJECT), u(IndexBufferIndex::IBI_SELECT_OBJECT), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));
	//NR(viewType[u(ViewType::VT_SPHERE)].ResourceIndexAdd(u(VertexBufferIndex::VBI_TEXTURE), u(IndexBufferIndex::IBI_TEXTURE), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));

	NR(viewType[u(ViewType::VT_CAMERA_FIXED)].ResourceIndexAdd(u(VertexBufferIndex::VBI_AXIS), u(IndexBufferIndex::IBI_AXIS), u(TopologyTypeIndex::TTI_LINE)));
	NR(viewType[u(ViewType::VT_CAMERA_FIXED)].ResourceIndexAdd(u(VertexBufferIndex::VBI_MODEL), u(IndexBufferIndex::IBI_MODEL), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));
	NR(viewType[u(ViewType::VT_CAMERA_FIXED)].ResourceIndexAdd(u(VertexBufferIndex::VBI_SELECT_OBJECT), u(IndexBufferIndex::IBI_SELECT_OBJECT), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));
	NR(viewType[u(ViewType::VT_CAMERA_FIXED)].ResourceIndexAdd(u(VertexBufferIndex::VBI_TEXTURE), u(IndexBufferIndex::IBI_TEXTURE), u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)));
	 

	/*表示するViewTypeをEnable()*/
	NR(viewType[u(ViewType::VT_SPHERE)].info.state.Enable());
	NR(viewType[u(ViewType::VT_CAMERA_FIXED)].info.state.Enable());
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.eye.x = 10.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.eye.y = 10.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.eye.z = -10.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.upward.x = 0.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.upward.y = 1.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.view.upward.z = 0.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.projection.projection.flAspect = 1.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.projection.projection.flFovAngleY = DirectX::XMConvertToRadians(37.7f);
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.projection.projection.flNearZ = 1.0f;
	viewType[u(ViewType::VT_CAMERA_FIXED)].info.projection.projection.flFarZ = 1000.0f;

	/*各ViewTypeでの視点の設定*/
	viewType[u(ViewType::VT_SPHERE)].info.view.eyePolar.r = 5.0f;

	/*初期三角形を設定し選択*/ 
	vFree = {{0.5f, -0.25f, -0.5f}, {0.1f, 0.1f, 0.1f, 0.3f}};
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree = {{-0.5f, -0.25f, -0.5f}, {0.1f, 0.1f, 0.1f, 0.3f}};
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree = {{0.0f, -0.25f, 0.5f}, {0.1f, 0.1f, 0.1f, 0.3f}};
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));

	/*底面を選択し頂点をもう一つ追加*/
	NR(selectObject.Initialize(3, {0.0f, 0.6f, 0.1f, 0.3f}));
	NR(selectObject.SetIndex(0, 1, 2));
	vFree = {{0.0f, 0.25f, 0.0f}, {0.2f, 0.2f, 0.2f, 0.3f}};
	NR(AddVertexOfTetrahedronTop(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], selectObject, vFree, true));

	/*objectC*/
	vFree = {{2.0f, 2.0f, 2.0f}, {0.1f, 0.1f, 0.1f, 0.3f}};
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.z *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.y *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.z *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.x *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.z *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.y *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));
	vFree.position.z *= -1;
	NR(AddVertexAtLast(viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1], vFree));

	UINT uStartIndex = 0;
	uStartIndex = vertexBuffer[viewType[u(ViewType::VT_CAMERA_FIXED)].resource[1].vertexBufferIndex].GetLen();
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), 0));
	for(UINT i = 0; i < 8; i++){
		NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + i));
	}
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 0));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 3));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 4));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 7));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 6));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 2));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 1));
	NR(indexBuffer[u(IndexBufferIndex::IBI_MODEL)].Add(d3d.base.GetInfo(), uStartIndex + 8 + 5));

	/*テクスチャの生成*/
	DirectX::ResourceUploadBatch batch(d3d.base.GetInfo().pmDevice);
	batch.Begin();

	/*リソースを作成*/
	HRFR(DirectX::CreateDDSTextureFromFile(d3d.base.GetInfo().pmDevice, batch, TEXT("../../testAlpha.dds"), &texture.pResource, false));

	/*コマンドを実行*/
	auto future = batch.End(d3d.base.GetInfo().pmQueue);
	future.wait();

	/*インクリメントサイズを取得*/
	auto incrementSize = d3d.base.GetInfo().pmDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	/*CPUディスクリプタハンドルとGPUディスクリプタハンドルをディスクリプタヒープから取得*/
	auto handleCPU = d3d.base.GetInfo().pmDescriptorHeapTexture->GetCPUDescriptorHandleForHeapStart();
	auto handleGPU = d3d.base.GetInfo().pmDescriptorHeapTexture->GetGPUDescriptorHandleForHeapStart();

	/*テクスチャにディスクリプタを割り当てる*/
	handleCPU.ptr += incrementSize*2;
	handleGPU.ptr += incrementSize*2;/**0でも1でも2でも動くので何が正解かわからない*/

	texture.handleCPU = handleCPU;
	texture.handleGPU = handleGPU;

	/*テクスチャの構成設定を取得*/
	auto textureDesc = texture.pResource->GetDesc();

	/*シェーダリソースビューの設定*/
	D3D12_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDesc = {};
	shaderResourceViewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	shaderResourceViewDesc.Format = textureDesc.Format;
	shaderResourceViewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	shaderResourceViewDesc.Texture2D.MostDetailedMip = 0;
	shaderResourceViewDesc.Texture2D.MipLevels = textureDesc.MipLevels;
	shaderResourceViewDesc.Texture2D.PlaneSlice = 0;
	shaderResourceViewDesc.Texture2D.ResourceMinLODClamp = 0.0f;

	/*シェーダリソースビューを生成*/
	d3d.base.GetInfo().pmDevice->CreateShaderResourceView(texture.pResource, &shaderResourceViewDesc, handleCPU);

	return true;
}
bool MainProc::InputReflect(void)
{
	if(!state.IsEnabled()){
		return true;
	}

	D3DBaseInfo &d3dBaseInfo = d3d.base.GetInfo();
	D3DShaderInfo &d3dShaderInfo = d3d.shader.GetInfo();

	/*選択するViewTypeを変更*/
	if(input.key.IsKeyDown(KeyIndex::KI_SPACE)){
		NR(viewType.CursorDown());
	}

	/*選択中のViewTypeに対してのキー操作等を反映*/
	for(UINT i = 0; i < u(ViewType::VT_MAX); i++){
		/*その描画方式を行っているなら描画*/
		if(viewType[i].info.state.IsEnabled()){
		}else{
			continue;
		}

		/*選択中の描画方式でのみ変更できる*/
		if(u(viewType.GetCursor()) == i){/*冗長なようで必要な条件文*/
			switch(__sc(ViewType, i)){
			case ViewType::VT_SPHERE:
				/*視点移動*/
				if(input.key.IsKeyDown(KeyIndex::KI_LEFT, false, 1)){
					SetWindowText(application.mainWindow.GetInfo().hwnd, TEXT("<-"));
					viewType[i].info.view.eyePolar.moveX = -2.0f;
				}if(input.key.IsKeyDown(KeyIndex::KI_RIGHT, false, 1)){
					SetWindowText(application.mainWindow.GetInfo().hwnd, TEXT("->"));
					viewType[i].info.view.eyePolar.moveX = 2.0f;
				}if(input.key.IsKeyDown(KeyIndex::KI_TOP, false, 1)){
					viewType[i].info.view.eyePolar.moveY = 2.0f;
				}if(input.key.IsKeyDown(KeyIndex::KI_BOTTOM, false, 1)){
					viewType[i].info.view.eyePolar.moveY = -2.0f;
				}if(input.key.IsKeyDown(KeyIndex::KI_SCROLL_UP, false, 1)){
					if(absf(viewType[i].info.view.eyePolar.r) > 1.0f){/*接近半径は1.0fに限定(これ単位なんだ？->定義上どうやら無次元っぽい)*/
						viewType[i].info.view.eyePolar.r -= 1.0f;
					}
				}if(input.key.IsKeyDown(KeyIndex::KI_SCROLL_DOWN, false, 1)){
					viewType[i].info.view.eyePolar.r += 1.0f;
				}
				
				///*頂点追加*/
				//if(input.key.IsKeyDown(KeyIndex::KI_CLICK_LEFT)){
				//	Vertex v = {
				//		{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f},
				//	};
				//	NR(AddVertexAtLast(viewType[i].resource[0], v));
				//	v.position = viewType[i].info.view.eye.toPosition();
				//	NR(AddVertexAtLast(viewType[i].resource[0], v));
				//}
				d3dShaderInfo.constantBufferView[i].pBuffer->view = viewType[i].info.view.toMatrix(true);

				/*カーソルを追従する頂点*/
				NR(vertexBuffer[i(VertexBufferIndex::VBI_AXIS)].GetVertex(9, vFree));
				vFree.SetPosition(viewType[i].info.view.eye.toPosition());
				//vFree.position.x += 11.5;
				vertexBuffer[i(VertexBufferIndex::VBI_AXIS)].SetVertex(d3dBaseInfo, 9, vFree);
				break;
			case ViewType::VT_CAMERA_FIXED:
				if(input.key.IsKeyDown(KeyIndex::KI_SHIFT, false, 1)){
					/*z座標移動*/
					if(input.key.IsKeyDown(KeyIndex::KI_TOP, false, 1)){
						viewType[i].info.world.transition.z += 0.25f;
					}if(input.key.IsKeyDown(KeyIndex::KI_BOTTOM, false, 1)){
						viewType[i].info.world.transition.z -= 0.25f;
					}
				}else{
					if(input.key.IsKeyDown(KeyIndex::KI_LEFT, false, 1)){
						SetWindowText(application.mainWindow.GetInfo().hwnd, TEXT("<-"));
						viewType[i].info.world.transition.x -= 0.25f;
					}if(input.key.IsKeyDown(KeyIndex::KI_RIGHT, false, 1)){
						SetWindowText(application.mainWindow.GetInfo().hwnd, TEXT("->"));
						viewType[i].info.world.transition.x += 0.25f;
					}if(input.key.IsKeyDown(KeyIndex::KI_TOP, false, 1)){
						viewType[i].info.world.transition.y += 0.25f;
					}if(input.key.IsKeyDown(KeyIndex::KI_BOTTOM, false, 1)){
						viewType[i].info.world.transition.y -= 0.25f;
					}
				}
				d3dShaderInfo.constantBufferView[i].pBuffer->world = viewType[i].info.world.toMatrix();
				break;
			default:
				/*何も選択していない状態もありえるが、未実装なので現時点ではエラー*/
				return StopError(MSG_ERROR_DEVELOPPER);
			}
		}
	}

	/*選択中のオブジェクトの描画情報を設定*/
	NR(ReSetSelectObjectResource());

	return true;
}
bool MainProc::Render(const WindowInfo &windowInfo)
{
	if(!state.IsEnabled()){
		return true;
	}

	D3DBaseInfo &d3dBaseInfo = d3d.base.GetInfo();
	D3DShaderInfo &d3dShaderInfo = d3d.shader.GetInfo();

	/*事前処理*/{
		/*ウィンドウリサイズ対応*/
		if(windowInfo.fReSize){
			/*サイズ再設定*/
			d3d.ReSize(windowInfo);
			/*viewport再計算*/
			NR(clientErea.ReSize(windowInfo));
			/*projection再計算*/
			constexpr float fovY = DirectX::XMConvertToRadians(37.5f);
			float flAspect = 1.0f;
			for(UINT i = 0; i < arrayLen(d3dShaderInfo.constantBufferView); i++){
				NR(d3dShaderInfo.constantBufferView[i].pBuffer);
				/*実画面上で見た時(バッファを拡縮させた時)に綺麗に見えるように、バッファに実画面上の歪みで描画させる*/
				flAspect = clientErea.GetInfo(i).client.viewport.Width / clientErea.GetInfo(i).client.viewport.Height;
				d3dShaderInfo.constantBufferView[i].pBuffer->projection =
					DirectX::XMMatrixPerspectiveFovLH(fovY, flAspect, 1.0f, 1000.0f);
			}
		}
	}


	/*描画処理*/{
		/*初期処理*/
		NR(d3d.RenderStart());

		/*回転*/
		/*d3dShaderInfo.flRotateAngle += 0.05f;
		d3dShaderInfo.constantBufferView[d3d.base.GetInfo().nFrameIndex * d3dConstant.nObjectCount + 3].pBuffer->world =
			DirectX::XMMatrixRotationZ(d3dShaderInfo.flRotateAngle + DirectX::XMConvertToRadians(45.0f));
		d3dShaderInfo.constantBufferView[d3d.base.GetInfo().nFrameIndex * d3dConstant.nObjectCount + 4].pBuffer->world =
			DirectX::XMMatrixRotationY(d3dShaderInfo.flRotateAngle) * DirectX::XMMatrixScaling(2.0f, 0.5f, 1.0f);*/

		/*入力を処理*/
		NR(InputReflect());

		for(UINT i = 0, j; i < u(ViewType::VT_MAX); i++){
			/*三角形*/
			VertexBufferProc *pVertexBuffer = NULL;
			IndexBufferProc *pIndexBuffer = NULL;
			ResourceBufferIndexInfo *pResourceInfo = NULL;

			ConstantBufferFlag cbFlag;
			for(j = 0; j < viewType[i].nResourceLen; j++){
				cbFlag.fUseTexture = (j == u(VertexBufferIndex::VBI_TEXTURE));
				//NR(d3d.shader.SetConstantBufferFlag(cbFlag));

				NR(pResourceInfo = &viewType[i].resource[j]);
				NR(pVertexBuffer = &vertexBuffer[pResourceInfo->vertexBufferIndex]);
				NR(pIndexBuffer = &indexBuffer[pResourceInfo->indexBufferIndex]);

				d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootSignature(d3dShaderInfo.pmRootSignature);
				if(cbFlag.fUseTexture || 1){
					//OutputDebugStringA("Texture!\n");
					/*char buf[256];
					sprintf_s(buf, "pmDescriptorHeapTexture: %p\n", d3dBaseInfo.pmDescriptorHeapTexture);
					OutputDebugStringA(buf);
					sprintf_s(buf, "texture.handleGPU: %llx\n", texture.handleGPU.ptr);
					OutputDebugStringA(buf);*/
					d3dBaseInfo.pmGraphicsCommandList->SetDescriptorHeaps(1, &d3dBaseInfo.pmDescriptorHeapTexture);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0, d3dShaderInfo.constantBufferView[0].Desc.BufferLocation);
					//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(2, d3dShaderInfo.constantBufferFlagView.Desc.BufferLocation + sizeof(ConstantBufferFlag) * j);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRoot32BitConstant(2, cbFlag.fUseTexture, 0);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootDescriptorTable(1, texture.handleGPU);
				}else{
					d3dBaseInfo.pmGraphicsCommandList->SetDescriptorHeaps(1, &d3dBaseInfo.pmDescriptorHeapTexture/*pmDescriptorHeapTexture?*/);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0, d3dShaderInfo.constantBufferView[0].Desc.BufferLocation);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRoot32BitConstant(2, cbFlag.fUseTexture, 0);
					//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(2, d3dShaderInfo.constantBufferFlagView.Desc.BufferLocation + sizeof(ConstantBufferFlag) * j);
					d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootDescriptorTable(1, texture.handleGPU);
				}
				d3dBaseInfo.pmGraphicsCommandList->SetPipelineState(d3dShaderInfo.pmPipelineState[pResourceInfo->topologyTypeIndex]);

				d3dBaseInfo.pmGraphicsCommandList->IASetPrimitiveTopology(pResourceInfo->d3dPrimitiveTopologyType);
				d3dBaseInfo.pmGraphicsCommandList->IASetVertexBuffers(0, 1, &pVertexBuffer->GetInfo().viewInfo);
				d3dBaseInfo.pmGraphicsCommandList->IASetIndexBuffer(&pIndexBuffer->GetInfo().viewInfo);
				d3dBaseInfo.pmGraphicsCommandList->RSSetViewports(1, &clientErea.GetInfo(i).buffer.viewport);
				d3dBaseInfo.pmGraphicsCommandList->RSSetScissorRects(1, &clientErea.GetInfo(i).buffer.scissor);

				//d3dBaseInfo.pmGraphicsCommandList->DrawInstanced(3, 1, 0, 0);
				/*手前の*/
				/*d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0,
					d3dShaderInfo.constantBufferView[i].Desc.BufferLocation);*/
				/*char buf[256];
				sprintf_s(buf, "GetLen: %d\n", pIndexBuffer->GetLen());
				OutputDebugStringA(buf);*/
				d3dBaseInfo.pmGraphicsCommandList->DrawIndexedInstanced(pIndexBuffer->GetLen(), 1, 0, 0, 0);
				///*手前の*/
				//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0,
				//	d3dShaderInfo.constantBufferView[d3dBaseInfo.nFrameIndex * wd3dConstant.nObjectCount + 0].Desc.BufferLocation);
				//d3dBaseInfo.pmGraphicsCommandList->DrawIndexedInstanced(12, 1, 2, 0, 0);
				///*手前の*/
				//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0,
				//	d3dShaderInfo.constantBufferView[d3dBaseInfo.nFrameIndex * d3dConstant.nObjectCount + 0].Desc.BufferLocation);
				//d3dBaseInfo.pmGraphicsCommandList->DrawIndexedInstanced(12, 1, 4, 0, 0);
				///*手前の*/
				//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0,
				//	d3dShaderInfo.constantBufferView[d3dBaseInfo.nFrameIndex * d3dConstant.nObjectCount + 1].Desc.BufferLocation);
				//d3dBaseInfo.pmGraphicsCommandList->DrawIndexedInstanced(12, 1, 6, 0, 0);
				///*奥の*/
				//d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0,
				//	d3dShaderInfo.constantBufferView[d3dBaseInfo.nFrameIndex * d3dConstant.nObjectCount + 2].Desc.BufferLocation);
				//d3dBaseInfo.pmGraphicsCommandList->DrawIndexedInstanced(12, 1, 6, 0, 0);
			}
		}
	}

	///*テクスチャ*/{
	//	d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootSignature(d3dShaderInfo.pmRootSignature);
	//	d3dBaseInfo.pmGraphicsCommandList->SetDescriptorHeaps(1, &d3dBaseInfo.pmDescriptorHeapTexture);
	//	d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootConstantBufferView(0, d3dShaderInfo.constantBufferView[0].Desc.BufferLocation);
	//	d3dBaseInfo.pmGraphicsCommandList->SetGraphicsRootDescriptorTable(1, texture.handleGPU);
	//	d3dBaseInfo.pmGraphicsCommandList->SetPipelineState(d3dShaderInfo.pmPipelineState[u(TopologyTypeIndex::TTI_TRIANGLE_STRIP)]);

	//	d3dBaseInfo.pmGraphicsCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	//	d3dBaseInfo.pmGraphicsCommandList->IASetVertexBuffers(0, 1, &d3dBaseInfo.)
	//}

	/*終了処理*/{
		NR(d3d.RenderEnd());
	}

	/*表示*/
	NR(d3d.Present());

	return true;
}
MainProc mainProc;