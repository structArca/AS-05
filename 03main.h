#pragma once

/*02以上の全て*/
#include "02main.h"
#include "02sub-input.h"

/*03の全て*/



/*03main*/
enum class VertexBufferIndex{
	VBI_AXIS,
	VBI_MODEL,
	VBI_SELECT_OBJECT,/*selectObjectが指すVBI_MODELの頂点をコピーし色をselectObject.colorにしたものを収納、常に3つ*/
	VBI_TEXTURE,
	VBI_MESH,

	VBI_MAX,
};
enum class IndexBufferIndex{
	IBI_AXIS,
	IBI_MODEL,
	IBI_SELECT_OBJECT,/*selectObject.indexArray[]が指すのはVBI_MODELの頂点のindexであり、IBI_SELECT_OBJECTに入るのは常に0, 1 ,2*/
	IBI_TEXTURE,
	IBI_MESH,

	IBI_MAX,
};
class MainProc{
	D3DProc d3d;
	VertexBufferProc vertexBuffer[u(VertexBufferIndex::VBI_MAX)];
	IndexBufferProc indexBuffer[u(IndexBufferIndex::IBI_MAX)];
	Texture texture = {};
	StateChangeable state;
	DisplayProc preView;

	ViewTypeProcArrayProc viewType;
	ClientEreaProc clientErea;

	Mesh *pMeshes = NULL;
	Material *pMateriales = NULL;

	Vertex vFree = {};

	/*今のところVBI_MODELを参照、TopologyTypeIndex::TTI_TRIANGLE_STRIPにすること*/
	SelectObjectInfo selectObject = {};

	/*viewType[iViewType].resource[iResource]で指定されている頂点・インデックスバッファの末尾に頂点をAdd*/
	bool AddVertexAtLast(ResourceBufferIndexInfo resourceIndex, Vertex v, UINT &nIndexGet);
	bool AddVertexAtLast(ResourceBufferIndexInfo resourceIndex, Vertex v);
	bool AddVertexOfTetrahedronTop(ResourceBufferIndexInfo resourceIndex, ObjectVertexInfo buttomSurface, Vertex v, bool fReSetSelect = false);
	/*選択頂点(VBI_SELECT_OBJECT)をselectObjectに応じて再設定*/
	bool ReSetSelectObjectResource(void);

	bool InputReflect(void);

public:
	bool Release(void);
	bool Load(WindowProc &window);
	bool Render(const WindowInfo &windowInfo);
};

extern MainProc mainProc;