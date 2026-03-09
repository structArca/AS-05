#pragma once
#include "00main.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*d3dconstant.cpp*/
enum class ViewType{
	VT_SPHERE,
	VT_CAMERA_FIXED,

	VT_MAX,
};
enum class TopologyTypeIndex{
	TTI_LINE,
	TTI_LINE_STRIP,
	TTI_TRIANGLE,
	TTI_TRIANGLE_STRIP,

	TTI_MAX,
};
struct D3DConstant{
	static const UINT nFrameMax = 2;
	//static const UINT nObjectMax = 5;/*ìØàÍÉ|ÉäÉSÉìÇÃï°êªå„ÇÃëçêî*/
	static const UINT nVertexBufferUnitLen = 4;
	static const UINT nIndexBufferUnitLen = 4;
	static const UINT nViewTypeResourArrayLen = 20;
};
extern D3DConstant d3dConstant;
struct D3DDefStruct{
	static constexpr D3D12_HEAP_PROPERTIES heapPropertiesDef = {
		D3D12_HEAP_TYPE_UPLOAD,
		D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
		D3D12_MEMORY_POOL_UNKNOWN,
		1,
		1,
	};
	static constexpr D3D12_RESOURCE_DESC resourceDescDef = {
		D3D12_RESOURCE_DIMENSION_BUFFER,
		0,
		1,/*Width*/
		1,/*Height*/
		1,
		1,
		DXGI_FORMAT_UNKNOWN,
		1,
		0,
		D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
		D3D12_RESOURCE_FLAG_NONE,
	};
};
extern D3DDefStruct d3dDefStruct;
//////////////////////////////////////////////////////////////////////////////////////////////////////////////
