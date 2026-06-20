#pragma once

#include "02main.h"

Vertex &Vertex::SetPosition(DirectX::XMFLOAT3 newPosition)
{
	position = newPosition;
	return *this;
}
Vertex &Vertex::SetColor(DirectX::XMFLOAT4 newColor)
{
	color = newColor;
	return *this;
}
Vertex &Vertex::SetTextureCoodinate(DirectX::XMFLOAT2 newTextureCoodinate)
{
	textureCoodinate = newTextureCoodinate;
	return *this;
}


bool D3DShader::Release(void)
{
	NR(state.IsEnabled());

	ReleaseP(pmRootSignature);
	for(UINT i = 0; i < arrayLen(pmPipelineState); i++){
		ReleaseP(pmPipelineState[i]);
	}

	for(UINT i = 0; i < u(ViewType::VT_MAX); i++)
    {
        if (pmConstantBuffer[i] != nullptr)
        {
            pmConstantBuffer[i]->Unmap(0, nullptr);
			/*structの方のメモリをゼロクリア*/
            memset(&constantBufferView[i], 0, sizeof(constantBufferView[i]));
        }
        ReleaseP(pmConstantBuffer[i]);
    }

	ReleaseP(pmDescriptorHeapConstBufferView);

	NR(state.Disable());

	return true;
}

bool D3DShader::Load(D3DBaseInfo &baseInfo, const WindowInfo &windowInfo)
{
	NR(!state.IsEnabled());

	ID3D12Device *&pmDevice = baseInfo.pmDevice;
	NR(pmDevice);

	/*定数バッファ用ディスクリプタヒープの生成*/{
		D3D12_DESCRIPTOR_HEAP_DESC desc = {};
		desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.NumDescriptors = u(ViewType::VT_MAX) + 1/*texture*/;
		desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		desc.NodeMask = 0;

		HRFR(pmDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&pmDescriptorHeapConstBufferView)));
	}

	/*定数バッファの生成*/{
		UINT incrementSize = pmDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

		D3D12_CPU_DESCRIPTOR_HANDLE stHandleCPUHeap = pmDescriptorHeapConstBufferView->GetCPUDescriptorHandleForHeapStart();
		D3D12_GPU_DESCRIPTOR_HANDLE stHandleGPUHeap = pmDescriptorHeapConstBufferView->GetGPUDescriptorHandleForHeapStart();

		DirectX::XMVECTOR defViewEyePos = DirectX::XMVectorSet(0.0f, 0.0f, -10.0f, 0.0f);
		DirectX::XMVECTOR defViewFocusPos = DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);
		DirectX::XMVECTOR defViewUpDirection = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

		/*変換行列*/
		for(UINT i = 0; i < u(ViewType::VT_MAX); i++){
			/*リソース生成*/
			NR(d3dTool.CreateCommittedResourceDef(pmDevice, sizeof(Transform), 1, pmConstantBuffer[i]));

			/*マッピング*/
			HRFR(pmConstantBuffer[i]->Map(0, NULL, __rp(void**, &constantBufferView[i].pBuffer)));

			/*定数バッファビューの設定*/
			constantBufferView[i].HandleCPU = stHandleCPUHeap;
			constantBufferView[i].HandleGPU = stHandleGPUHeap;
			constantBufferView[i].Desc.BufferLocation = pmConstantBuffer[i]->GetGPUVirtualAddress();
			constantBufferView[i].Desc.SizeInBytes = sizeof(Transform);

			/*定数バッファビューを生成*/
			pmDevice->CreateConstantBufferView(&constantBufferView[i].Desc, stHandleCPUHeap);

			constexpr float fovY = DirectX::XMConvertToRadians(37.5f);
			float flAspect = fl(windowInfo.clientSize.cx) / fl(ViewType::VT_MAX) / fl(windowInfo.clientSize.cy);

			/*変換行列の設定*/
			constantBufferView[i].pBuffer->world = DirectX::XMMatrixIdentity();
			constantBufferView[i].pBuffer->view = DirectX::XMMatrixLookAtLH(defViewEyePos, defViewFocusPos, defViewUpDirection);
			constantBufferView[i].pBuffer->projection = DirectX::XMMatrixPerspectiveFovLH(fovY, flAspect, 1.0f, 1000.0f);

			stHandleCPUHeap.ptr += incrementSize;
			stHandleGPUHeap.ptr += incrementSize;
		}

		///*MaterialCB*/
		///*リソース生成*/
		//NR(d3dTool.CreateCommittedResourceDef(pmDevice, sizeof(ConstantBufferFlag), 1, pmConstantBufferFlag));

		///*マッピング*/
		//HRFR(pmConstantBufferFlag->Map(0, NULL, __rp(void**, &constantBufferFlagView.pBuffer)));

		///*定数バッファビューの設定*/
		//constantBufferFlagView.HandleCPU = stHandleCPUHeap;
		//constantBufferFlagView.HandleGPU = stHandleGPUHeap;
		//constantBufferFlagView.Desc.BufferLocation = pmConstantBufferFlag->GetGPUVirtualAddress();
		//constantBufferFlagView.Desc.SizeInBytes = sizeof(ConstantBufferFlag);

		///*定数バッファビューを生成*/
		//pmDevice->CreateConstantBufferView(&constantBufferFlagView.Desc, stHandleCPUHeap);


		///*初期化*/
		//for(UINT i = 0; i < sizeof(constantBufferFlagView.pBuffer->fUseTexture) / sizeof(constantBufferFlagView.pBuffer->fUseTexture[0]); i++){
		//	constantBufferFlagView.pBuffer->fUseTexture[i] = 0;
		//}

		//stHandleCPUHeap.ptr += incrementSize;
		//stHandleGPUHeap.ptr += incrementSize;
	}

	/*ルートシグニチャの生成*/{
		D3D12_ROOT_SIGNATURE_FLAGS flag = 
			D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

		/*ルートパラメータの設定*/
		D3D12_ROOT_PARAMETER param[3] = {};
		param[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		param[0].Descriptor.ShaderRegister = 0;
		param[0].Descriptor.RegisterSpace = 0;
		param[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

		/*追加*/
		D3D12_DESCRIPTOR_RANGE range = {};
		range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		range.NumDescriptors = 1;
		range.BaseShaderRegister = 0;
		range.RegisterSpace = 0;
		range.OffsetInDescriptorsFromTableStart = 0;

		param[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		param[1].DescriptorTable.NumDescriptorRanges = 1;
		param[1].DescriptorTable.pDescriptorRanges = &range;
		param[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		param[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		param[2].Constants.ShaderRegister = 1;
		param[2].Constants.RegisterSpace = 0;
		param[2].Constants.Num32BitValues = 1;/*fUseTextureフラグ*/
		param[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		/*サンプラーを追加*/
		D3D12_STATIC_SAMPLER_DESC sampler = {};
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.MipLODBias = D3D12_DEFAULT_MIP_LOD_BIAS;
		sampler.MaxAnisotropy = 1;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
		sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
		sampler.MinLOD = -D3D12_FLOAT32_MAX;
		sampler.MaxLOD = +D3D12_FLOAT32_MAX;
		sampler.ShaderRegister = 0;
		sampler.RegisterSpace = 0;
		sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		/*ルートシグニチャ*/
		D3D12_ROOT_SIGNATURE_DESC desc = {};
		desc.NumParameters = 3;
		desc.NumStaticSamplers = 1;
		desc.pParameters = param;
		desc.pStaticSamplers = &sampler;
		desc.Flags = flag;

		ID3DBlob *pBlob = NULL;
		ID3DBlob *pErrorBlob = NULL;

		/*シリアライズ*/
		HRFR(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1_0, &pBlob, &pErrorBlob));

		/*ルートシグニチャを生成*/
		HRFR(pmDevice->CreateRootSignature(0, pBlob->GetBufferPointer(), pBlob->GetBufferSize(),
			IID_PPV_ARGS(&pmRootSignature)));

		ReleaseP(pBlob);
		ReleaseP(pErrorBlob);
	}

	/*パイプラインステートの生成*/{
		/*入力レイアウトの設定*/
		D3D12_INPUT_ELEMENT_DESC elements[5];
		elements[0].SemanticName = "POSITION";
		elements[0].SemanticIndex = 0;
		elements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		elements[0].InputSlot = 0;
		elements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
		elements[0].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
		elements[0].InstanceDataStepRate = 0;

		elements[1] = elements[0];
		elements[1].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
		elements[1].SemanticName = "COLOR";

		elements[2] = elements[0];
		elements[2].Format = DXGI_FORMAT_R32G32_FLOAT;
		elements[2].SemanticName = "TEXCOORD";

		elements[3] = elements[0];
		elements[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		elements[3].SemanticName = "NORMAL";

		elements[4] = elements[0];
		elements[4].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		elements[4].SemanticName = "TANGENT";

		/*ラスタライザーステートの設定*/
		D3D12_RASTERIZER_DESC descRS = {};
		descRS.FillMode = D3D12_FILL_MODE_SOLID;
		descRS.CullMode = D3D12_CULL_MODE_NONE;
		descRS.FrontCounterClockwise = false;
		descRS.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
		descRS.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
		descRS.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
		descRS.DepthClipEnable = false;
		descRS.MultisampleEnable = false;
		descRS.AntialiasedLineEnable = false;
		descRS.ForcedSampleCount = 0;
		descRS.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

		/*レンダーターゲットのブレンドの設定*/
		D3D12_RENDER_TARGET_BLEND_DESC descRTBS = {};
		descRTBS.BlendEnable = true;
		descRTBS.LogicOpEnable = false;
		descRTBS.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		descRTBS.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
		descRTBS.BlendOp  = D3D12_BLEND_OP_ADD;
		descRTBS.SrcBlendAlpha = D3D12_BLEND_ONE;
		descRTBS.DestBlendAlpha = D3D12_BLEND_ZERO;
		descRTBS.BlendOpAlpha = D3D12_BLEND_OP_ADD;
		descRTBS.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

		/*ブレンドステートの設定*/
		D3D12_BLEND_DESC descBS = {};
		descBS.AlphaToCoverageEnable = false;
		descBS.IndependentBlendEnable = false;
		for(UINT i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; i++){
			descBS.RenderTarget[i] = descRTBS; 
		}

		/*深度ステンシルシートの設定*/
		D3D12_DEPTH_STENCIL_DESC descDepthStencil = {};
		descDepthStencil.DepthEnable = true;
		descDepthStencil.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		descDepthStencil.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
		descDepthStencil.StencilEnable = false;


		/*シェーダ読み込み*/
		ID3DBlob *pVSBlob = NULL;
		ID3DBlob *pPSBlob = NULL;
		HRFR(D3DReadFileToBlob(TEXT("02main-vertex.cso"), &pVSBlob));
		HRFR(D3DReadFileToBlob(TEXT("02main-pixel.cso"), &pPSBlob));

		/*パイプラインステート読み込み*/
		//MessageBoxA(0, "入力レイアウトを設定", 0, 0);
		for(UINT i = 0; i < arrayLen(pmPipelineState); i++){
			D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
			desc.InputLayout = {elements, _countof(elements)};/*Vertex::inputLayout*/
			desc.pRootSignature = pmRootSignature;
			desc.VS = {pVSBlob->GetBufferPointer(), pVSBlob->GetBufferSize()};
			desc.PS = {pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize()};
			desc.RasterizerState = descRS;
			desc.BlendState = descBS;
			desc.DepthStencilState = descDepthStencil;
			//desc.DepthStencilState.DepthEnable = false;
			//desc.DepthStencilState.StencilEnable = false;
			desc.SampleMask = UINT_MAX;
			switch(__sc(TopologyTypeIndex, i)){
			case TopologyTypeIndex::TTI_LINE:
			case TopologyTypeIndex::TTI_LINE_STRIP:
				desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
				break;
			case TopologyTypeIndex::TTI_TRIANGLE:
			case TopologyTypeIndex::TTI_TRIANGLE_STRIP:
				desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
				break;
			default:
				return StopError("TopologyTypeIndexに対してD3D12_GRAPHICS_PIPELINE_STATE_DESC::PrimitiveTopologyTypeの指定漏れがあります。");
			}
			desc.NumRenderTargets = 1;
			desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			//desc.DSVFormat = DXGI_FORMAT_UNKOWN;
			desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
			desc.SampleDesc.Count = 1;
			desc.SampleDesc.Quality = 0;

			/*{
				D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
				desc.InputLayout                     = { elements, _countof(elements) };
				desc.pRootSignature                  = m_pRootSignature.Get();
				desc.VS                              = { pVSBlob->GetBufferPointer(), pVSBlob->GetBufferSize() };
				desc.PS                              = { pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize() };
				desc.RasterizerState                 = descRS;
				desc.BlendState                      = descBS;
				desc.DepthStencilState.DepthEnable   = FALSE;
				desc.DepthStencilState.StencilEnable = FALSE;
				desc.SampleMask                      = UINT_MAX;
				desc.PrimitiveTopologyType           = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
				desc.NumRenderTargets                = 1;
				desc.RTVFormats[0]                   = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
				desc.DSVFormat                       = DXGI_FORMAT_UNKNOWN;
				desc.SampleDesc.Count                = 1;
				desc.SampleDesc.Quality              = 0;
			}*/

			/*パイプラインステートを生成*/
			HRFR(pmDevice->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pmPipelineState[i])));
		}

		ReleaseP(pVSBlob);
		ReleaseP(pPSBlob);
	}

	NR(state.Enable());

	return true;
}

bool D3DShader::ReSize(const WindowInfo &windowInfo)
{
	return true;
}
bool D3DShader::RenderStart(D3DBaseInfo &baseInfo)
{
	return true;
}
bool D3DShader::RenderEnd(void)
{
	return true;
}
D3DShaderInfo &D3DShader::GetInfo(void)
{
	return *this;
}
//bool D3DShader::SetConstantBufferFlag(ConstantBufferFlag cbFlag)
//{
//	NR(pmConstantBufferFlag);
//	NR(constantBufferFlagView.pBuffer);
//	*__rp(ConstantBufferFlag*,constantBufferFlagView.pBuffer) = cbFlag;
//
//	return true;
//}

