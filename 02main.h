#pragma once

/*01以上の全て*/
#include "01main.h"
#include "01side-constant.h"

/*02 - side*/

/*04main.cpp*/
LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc_Start(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc_Main(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc_End(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

/*application-state.cpp*/
enum class ApplicationState{
	AS_START,
	AS_MAIN,
	AS_END,

	AS_MAX,
};

class ApplicationStateProc
{
	ApplicationState state = ApplicationState::AS_START;
public:
	bool Set(ApplicationState newState);
	const ApplicationState &Get(void);
	const WNDPROC WndProcArray[u(ApplicationState::AS_MAX)] = {
		WndProc_Start, WndProc_Main, WndProc_End
	};
};
extern ApplicationStateProc applicationState;


//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*ui.cpp*/
struct ClientEreaInfoResultElement{
	D3D12_VIEWPORT viewport = {};
	D3D12_RECT scissor = {};
};
struct ClientEreaInfoResult{
	ClientEreaInfoResultElement buffer;/*バッファ上の値.描画の際は自動で実画面上に収まるように拡縮される.*/
	ClientEreaInfoResultElement client;/*実画面上の値.実画面上で見た時に綺麗に見えるようにバッファの描画を歪ませるためこれも計算する.*/
};
struct ClientEreaInfo{
	/*ウィンドウのxy各最大幅を1.0として持っておき、Get~()で受け取ったウィンドウのサイズに置き換えて返す*/
	RectFl viewportRect = {};/*描画領域*/
	LimitFl viewportDepth = {};
	RectFl scissorRect = {};/*クリッピング領域*/

	/*計算結果はここに収納、ClientEreaProc::GetInfo()ではこれが返される*/
	ClientEreaInfoResult result = {};

	bool SetViewPort(const WindowInfo &windowInfo);
	bool SetScissor(const WindowInfo &windowInfo);
};
class ClientEreaProc{
	ClientEreaInfo info[u(ViewType::VT_MAX)];
public:
	bool SetDefault(void);
	/*ウィンドウサイズを全てのビューポートに適用。ウィンドウサイズが変わるまでもう一度呼ばなくてもOK*/
	bool ReSize(const WindowInfo &windowInfo);
	ClientEreaInfoResult &GetInfo(UINT nViewType);
};


//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*d3dbase.cpp*/
struct D3DBaseInfo{
	ID3D12Device *pmDevice = NULL;
	ID3D12CommandQueue *pmQueue = NULL;
	IDXGISwapChain3 *pmSwapChain3 = NULL;
	ID3D12Resource *pmColorBuffer[d3dConstant.nFrameMax] = {};
	ID3D12CommandAllocator *pmCommandAllocator[d3dConstant.nFrameMax] = {};
	ID3D12GraphicsCommandList *pmGraphicsCommandList = NULL;
	ID3D12DescriptorHeap *pmDescriptorHeapRenderTargetView = NULL;
	ID3D12DescriptorHeap *pmDescriptorHeapDepthStencilView = NULL;
	ID3D12DescriptorHeap *pmDescriptorHeapTexture = NULL;
	ID3D12Resource *pmDepthBuffer = NULL;
	ID3D12Fence *pmFence = NULL;
	HANDLE hFenceEvent = NULL;
	ULONG64 nFenceCounter[d3dConstant.nFrameMax] = {};
	UINT nFrameIndex = 0;
	D3D12_CPU_DESCRIPTOR_HANDLE hCPUDescriptorRenderTargetView[d3dConstant.nFrameMax] = {};
	D3D12_CPU_DESCRIPTOR_HANDLE hCPUDescriptorDepthStencilView = {};

	UINT nRenderingState = 0;/*描画前が0, 描画中が1, 描画終了後が2, 表示したら0に戻る*/
	D3D12_RESOURCE_BARRIER barrier = {};
};
class D3DBase: private D3DBaseInfo{
	StateChangeable state;
	bool WaitGPU(void);

public:
	bool Release(void);
	bool Load(const WindowInfo &window);
	bool ReSize(const WindowInfo &windowInfo);
	bool RenderStart(void);
	bool RenderEnd(void);
	bool Present(UINT syncInterval);

	D3DBaseInfo &GetInfo(void);
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*d3dshader&d3dbuffer.cpp*/
#pragma pack(push, 1)
struct Vertex{
	DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT4 color = {0.0f, 0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT2 textureCoodinate = {0.0f, 0.0f};
	DirectX::XMFLOAT3 normal = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT3 tangent = {0.0f, 0.0f, 0.0f};

	//Vertex() = default;

	Vertex(
		DirectX::XMFLOAT3 const& __position = {},
		DirectX::XMFLOAT4 const& __color = {},
		DirectX::XMFLOAT2 const& ＿textureCoodinate = {},
		DirectX::XMFLOAT3 const& __normal = {},
		DirectX::XMFLOAT3 const& __tangent = {})
		: position (__position)
		, color (__color)
		, textureCoodinate (＿textureCoodinate)
		, normal (__normal)
		, tangent (__tangent)
	{/*do nothing*/};

	Vertex &SetPosition(DirectX::XMFLOAT3 newPosotion);
	Vertex &SetColor(DirectX::XMFLOAT4 newColor);
	Vertex &SetTextureCoodinate(DirectX::XMFLOAT2 newTextureCoodinate);

//private:
	static const int inputElementCount = 5;
	static const D3D12_INPUT_ELEMENT_DESC inputLayoutElements[inputElementCount];

//public:
	static const D3D12_INPUT_LAYOUT_DESC inputLayout;
};

struct Material{
	DirectX::XMFLOAT3 diffuse;/*拡散反射成分*/
	DirectX::XMFLOAT3 specular;/*鏡面反射成分*/
	float alpha;/*透過成分*/
	float shininess;/*鏡面反射強度*/
	char diffuseMapFilePath[TSTR_MAX+2];/*テクスチャファイルパス*/
};

struct Mesh{
	Vertex *vertexes = NULL;
	UINT uVertexesLen = 0;
	UINT *indexes = NULL;
	UINT uIndexesLen = 0;
	UINT materialID = 0;
};

struct Texture{
	ID3D12Resource *pResource = NULL;
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = {};
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = {};
};
#pragma pack(pop)

bool LoadMesh(const char *filePath, Mesh *&meshes, Material *&materiales);

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*d3dbuffer-memory.cpp*/
struct ResourceBufferInfo{
	UINT nElementByteSize = 0;
	UINT nUnitLen = 0;/*増分*/
	UINT nArrayLen = 0;
	UINT nUseLen = 0;
	void *map = NULL;
	bool fBufferReLoad = false;

	ID3D12Resource *pmResource = NULL;
};
class ResourceBufferProc: public ResourceBufferInfo{
public:
	bool Initialize(UINT __nElementByteSize, UINT __nUnitLen);
	bool Release(void);
	/*n**Len系を更新しないことに注意*/
	bool ReLoad(D3DBaseInfo &d3dBase, UINT nNewArrayLen);
	bool AddCheck(D3DBaseInfo &d3dBaseInfo);
};

struct ObjectVertexInfo{
	UINT nVertexLen = 0;
	UINT indexArray[3] = {};

	bool Initialize(UINT __nVertexLen);

	/*nVertexの数だけ設定される*/
	bool SetIndex(UINT v0, UINT v1 = 0, UINT v2 = 0);
};


struct VertexBufferInfo{
	D3D12_VERTEX_BUFFER_VIEW viewInfo = {};
};
class VertexBufferProc: private VertexBufferInfo, private ResourceBufferProc{
	bool AddCheck(D3DBaseInfo &d3dBaseInfo);
public:
	bool Initialize(UINT __nUnitLen);
	bool Release(void);
	VertexBufferInfo &GetInfo(void);
	UINT GetLen(void);
	/*末尾に追加*/
	bool Add(D3DBaseInfo &d3dBaseInfo, Vertex newV);
	/*indexを指定して取得*/
	bool GetVertex(UINT nIndex, Vertex &getV);
	/*indexを指定して追加*/
	bool SetVertex(D3DBaseInfo &d3dBaseInfo, UINT nIndex, Vertex newV, UINT nAllowAddLen = 0/*内部でAddすることを許す回数*/);
};


struct IndexBufferInfo{
	D3D12_INDEX_BUFFER_VIEW viewInfo = {};
};
class IndexBufferProc: private IndexBufferInfo, private ResourceBufferProc{
	bool AddCheck(D3DBaseInfo &d3dBaseInfo);
public:
	bool Initialize(UINT __nUnitLen);
	bool Release(void);
	IndexBufferInfo &GetInfo(void);
	UINT GetLen(void);
	bool Add(D3DBaseInfo &d3dBaseInfo, UINT newU);
	/*indexを指定して取得*/
	bool GetIndex(UINT nIndex, UINT &getI);
	/*indexを指定して追加*/
	bool SetIndex(D3DBaseInfo &d3dBaseInfo, UINT nIndex, UINT newI, UINT nAllowAddLen = 0/*内部でAddすることを許す回数*/);
	bool AddLastCopy(D3DBaseInfo &d3dBaseInfo);/*末尾に入っているものと同じものを末尾に追加*/
};

struct SelectObjectInfo: public ObjectVertexInfo{
	DirectX::XMFLOAT4 color = {};

	bool Initialize(UINT __nVertexLen, DirectX::XMFLOAT4 __color);
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*d3dshader.cpp*/
struct alignas(256) Transform{
	DirectX::XMMATRIX world;
	DirectX::XMMATRIX view;
	DirectX::XMMATRIX projection;
};
struct /*alignas(256)*/ ConstantBufferFlag{
	int fUseTexture = {};
};

template<typename T>
struct ConstantBufferView
{
    D3D12_CONSTANT_BUFFER_VIEW_DESC Desc;
    D3D12_CPU_DESCRIPTOR_HANDLE     HandleCPU;
    D3D12_GPU_DESCRIPTOR_HANDLE     HandleGPU;
    T*                              pBuffer;
};
struct D3DShaderInfo{
	ID3D12DescriptorHeap *pmDescriptorHeapConstBufferView = NULL;
	//ID3D12Resource *pmVertexBuffer = NULL;
	ID3D12Resource *pmConstantBuffer[u(ViewType::VT_MAX)] = {};
	ID3D12Resource *pmConstantBufferFlag = NULL;
	//ID3D12Resource *pmIndexBufferView = NULL;
	ID3D12RootSignature *pmRootSignature = NULL;
	ID3D12PipelineState *pmPipelineState[u(TopologyTypeIndex::TTI_MAX)] = {};

	//D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	//D3D12_VIEWPORT viewport[u(ViewType::VT_MAX)] = {};/*描画領域*/
	//D3D12_INDEX_BUFFER_VIEW indexBufferView;
	//D3D12_RECT scissor[u(ViewType::VT_MAX)] = {};/*クリッピング領域*/
	ConstantBufferView<Transform> constantBufferView[u(ViewType::VT_MAX)] = {};
	//ConstantBufferView<ConstantBufferFlag> constantBufferFlagView = {};
	float flRotateAngle = 0;
};
class D3DShader: private D3DShaderInfo{
	StateChangeable state;

public:
	bool Release(void);
	bool Load(D3DBaseInfo &baseInfo, const WindowInfo &windowInfo);
	bool ReSize(const WindowInfo &windowInfo);
	bool RenderStart(D3DBaseInfo &baseInfo);
	bool RenderEnd(void);
	D3DShaderInfo &GetInfo(void);
	//bool SetConstantBufferFlag(ConstantBufferFlag cbFlag);
};

/*d3dproc*/
class D3DProc{

public:
	D3DBase base;
	D3DShader shader;

	bool Release(void);
	bool Load(const WindowInfo &windowInfo);
	bool ReSize(const WindowInfo &windowInfo);
	bool RenderStart();
	bool RenderEnd(void);
	bool Present(void);
};