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
		desc.NumDescriptors = u(ViewType::VT_MAX);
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
	}

	/*ルートシグニチャの生成*/{
		D3D12_ROOT_SIGNATURE_FLAGS flag = 
			D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS | 
			D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

		/*ルートパラメータの設定*/
		D3D12_ROOT_PARAMETER param = {};
		param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		param.Descriptor.ShaderRegister = 0;
		param.Descriptor.RegisterSpace = 0;
		param.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

		/*ルートシグニチャ*/
		D3D12_ROOT_SIGNATURE_DESC desc = {};
		desc.NumParameters = 1;
		desc.NumStaticSamplers = 0;
		desc.pParameters = &param;
		desc.pStaticSamplers = NULL;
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
		D3D12_INPUT_ELEMENT_DESC elements[2];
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
		for(UINT i = 0; i < arrayLen(pmPipelineState); i++){
			D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
			desc.InputLayout = {elements, _countof(elements)};
			desc.pRootSignature = pmRootSignature;
			desc.VS = {pVSBlob->GetBufferPointer(), pVSBlob->GetBufferSize()};
			desc.PS = {pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize()};
			desc.RasterizerState = descRS;
			desc.BlendState = descBS;
			desc.DepthStencilState = descDepthStencil;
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
			desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
			desc.SampleDesc.Count = 1;
			desc.SampleDesc.Quality = 0;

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
