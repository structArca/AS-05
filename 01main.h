#pragma once

#define _USE_MATH_DEFINES
#include <math.h>

/*00層*/
#include "00main.h"
#include "00error.h"

/*01層*/
#include "01side-constant.h"

#define radf(value) (fl(value) * fl(M_PI) / 180.0f)
/*d3dtool.cpp*/
struct VectorParam{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 0.0f;

	DirectX::XMVECTOR toVector(void)
	{
		return DirectX::XMVectorSet(x, y, z, w);
	}
	DirectX::XMFLOAT3 toPosition(void)
	{
		return {x, y, z};
	}

	bool operator==(VectorParam &r)
	{
		return x == r.x  &&  y == r.y  &&  z == r.z  &&  w == r.w;
	}
};
/*球座標で、デカルトでのxy平面上での角度をthetaXY,xz平面上での角度をthetaXZとしてthetaXY, thetaXZともにx軸との交点での値は
x>0のとき0, x<0のときπとして計算*/
struct PolarCoodinateParam{
private:
	float thetaXY = 0.0f;/*現在(度)*/
	float thetaXZ = -90.0f;/*現在(度): 正面は-90度の位置にあたる*/

public:
	float r = 1.0f;
	float moveX = 0.0f;/*度: 保持されるので更新する必要はない*/
	float moveY = 0.0f;/*度*/

	VectorParam toVectorParam(void);
};
struct ProjectionVectorParam{
	float flFovAngleY = 0.0f;
	float flAspect = 0.0f;
	float flNearZ = 0.0f;
	float flFarZ = 0.0f;
};
struct ViewMatrixInfo{
	VectorParam eye = {0.0f, 0.0f, 5.0f, 0.0f};
	VectorParam target = {0.0f, 0.0f, 0.0f, 0.0f};
	VectorParam upward = {0.0f, 1.0f, 0.0f, 0.0f};

	PolarCoodinateParam eyePolar = {};
};
class ViewMatrixProc: public ViewMatrixInfo{
	DirectX::XMMATRIX beforeReturnMatrix = {};
public:
	DirectX::XMMATRIX &toMatrix(bool fUseEyePolar = false);
};
struct WorldMatrixInfo{
	VectorParam transition = {0.0f, 0.0f, 0.0f, 0.0f};
};
class WorldMatrixProc: public WorldMatrixInfo{
public:
	DirectX::XMMATRIX toMatrix(void);
};
struct ProjectionMatrixInfo{
	ProjectionVectorParam projection = {0.0f, 0.0f, 0.0f, 0.0f};
};
class ProjectionMatrixProc: public ProjectionMatrixInfo{
public:
	DirectX::XMMATRIX toMatrix(void);
};

struct ResourceBufferIndexInfo{
	UINT vertexBufferIndex = 0;
	UINT indexBufferIndex = 0;
	UINT topologyTypeIndex = u(TopologyTypeIndex::TTI_LINE);
	D3D_PRIMITIVE_TOPOLOGY d3dPrimitiveTopologyType = D3D_PRIMITIVE_TOPOLOGY_LINELIST;
};
struct ViewTypeInfo{
	StateChangeable state;
	ViewMatrixProc view;
	WorldMatrixProc world;
	ProjectionMatrixProc projection;
};
class ViewTypeProc{
public:
	ViewTypeInfo info;
	ResourceBufferIndexInfo resource[d3dConstant.nViewTypeResourArrayLen] = {};
	UINT nResourceLen = 0;
	bool ResourceIndexAdd(UINT __vertexBufferIndex, UINT __indexBufferIndex, UINT __topologyTypeIndex);
};
struct ViewTypeProcArrayInfo{
	ViewTypeProc array[u(ViewType::VT_MAX)];
	ViewType cursor = ViewType::VT_SPHERE;
};
class ViewTypeProcArrayProc: private ViewTypeProcArrayInfo{
public:
	ViewTypeProc &operator[](UINT nIndex);
	/*既定に設定*/
	bool CursorDown(void);
	ViewType GetCursor(void);
};
/*表示方法に関する情報*/
struct DisplayInfo{
	VectorParam stvpEye;
};
class DisplayProc: private DisplayInfo{
};
class D3DTool{
public:
	bool CreateCommittedResourceDef(ID3D12Device *&pmDevice, UINT64 heapWidth, UINT heapHeight, ID3D12Resource *&pmResource);
	bool MapSetDef(ID3D12Resource *&pmResource, void *pSrc, UINT srcSize);
	
};
extern D3DTool d3dTool;

