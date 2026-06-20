#pragma once

/*01の親であり最も上の階層。兄弟(同階層のヘッダ)はいない*/
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <crtdbg.h>
#include <DirectXMath.h>
#include <string>
#include <vector>/*メッシュで追加*/

/*開発モードフラグ*/
#define DEVELOPPED_MODE

#define APPNAME TEXT("AS-05")

#include "ResourceUploadBatch.h"
#include "DDSTextureLoader.h"
#include "VertexTypes.h"

//#include "./packages/Assimp_native_4.1_v142.4.1.0/build/native/include/assimp/Importer.hpp"
//#include "./packages/Assimp_native_4.1_v142.4.1.0/build/native/include/assimp/scene.h"
//#include "./packages/Assimp_native_4.1_v142.4.1.0/build/native/include/assimp/postprocess.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <codecvt>
#include <cassert>

#pragma comment(lib, "d2d1")
#pragma comment(lib, "d3d12")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "d3dcompiler")

#include <d3dcompiler.h>

/*ファイル依存構\造
* layer - filetype  fileName
* 
* 00: アプリケーションの核部分の定義とMessageBox()によるエラー処理
* 01: アプリケーション全体での共通処理(計算・文字列処理等、幅広く使われる汎用性の高い処理)
* 02: アプリケーション全体での共通処理(描画処理・データ管理等をそれぞれ分離したもの)
* 03: ユーザー入力と描画等の処理の中継
* 04: ユーザー入力を直接受け取り、必要なものを03層に渡す処理とアプリケーション全体での起動・終了の呼び出し
* 
* 00 - h              main.h           ----------- sub.h
*                      |              |              |
* 00 - cpp             |------------ cpp             |
*                      |                             |
*                      |-----------------------------
*                      |
*                      |
* 01 - h              main.h           ----------- sub.h
*                      |              |              |
* 01 - cpp             |------------ cpp             |
*                      |                             |
*                      |-----------------------------
*                      |
*                      |
* 02 - h    side.h -- main.h           ----------- sub.h
*                      |              |              |
* 02 - cpp             |------------ cpp             |
*                      |                             |
*                      |-----------------------------
*                      |
*                      |
* 03 - h              main.h           ----------- sub.h
*                      |              |              |
* 03 - cpp             |------------ cpp             |
*                      |                             |
*                      |-----------------------------
*                      |
*                      |
* 04 - h              main.h           ----------- sub.h
*                      |              |              
* 04 - cpp              ------------ cpp           
* 
* 
* 
* 注意
* 
* 各階層のsubヘッダ(そのcpp用のヘッダ)はない場合もある.
* より下層で使用されないsub.hは1階層下のmain.hでincludeされない場合がある
* 
*/

#define TSTR_MAX 1024
#define DelPointer(pointer) delete pointer;pointer = NULL;
#define DelArray(array) delete [] array;array = NULL;
#define ReleaseP(pointer) if(pointer){pointer->Release();pointer = NULL;}
#define CloseH(handle) if(handle){CloseHandle(handle);handle = NULL;}

#define __rp(type, value) reinterpret_cast<type>(value)
#define __sc(type, value) static_cast<type>(value)
#define i(value) __sc(int, value)
#define u(value) __sc(UINT, value)
#define fl(value) __sc(float, value)
#define f(value) __sc(bool, value)
#define dw(value) __sc(DWORD, value)
#define l(value) __sc(LONG, value)

#define arrayLen(array) (sizeof(array) / sizeof(array[0]))
#define topBit(type) __sc(type, 1u << (8u * u(sizeof(type)) - 1))

/*application.cpp*/
class StateChangeable{
	bool fEnabled = false;
public:
	bool Enable(void);
	bool IsEnabled(void);
	bool Disable(void);
};
struct WindowInfo{
	const TCHAR *tstrClassName = NULL;
	HINSTANCE hInstance = NULL;
	WNDPROC lpfnWndProc = NULL;

	SIZE bufferSize = {};/*バッファは個のサイズで作られる*/
	POINT pos = {0, 0};
	RECT rect = {};
	SIZE size = {0, 0};
	RECT clientRect = {};
	SIZE clientSize = {};
	bool fReSize = true;

	UINT fps = 60;
	HWND hwnd = NULL;
};
class WindowProc: private WindowInfo{
	StateChangeable state;
public:
	bool Open(const TCHAR *__tstrClassName, HINSTANCE __hInstance, WNDPROC __lpfnWndProc,
		POINT __pos, SIZE __size, SIZE __bufferSize, UINT __fps);
	bool Close(void);
	const WindowInfo &GetInfo(void);
	bool ReSizeCheck(bool fSaveBeforeSize = true );
};
class Application
{
public:
	WindowProc mainWindow;
	/*アプリケーションの有効/無効にウィンドウの状態は影響しない*/
};
extern Application application;

/*general.cpp*/
float absf(const float);
bool IsSameRect(const RECT &a, const RECT &b);
struct RectFl{
	float left;
	float top;
	float right;
	float bottom;
};
struct LimitFl{
	float min;
	float max;
};

/*error.cpp*/
template<typename T>
class QueueDef{
	T *array = NULL;
	UINT nArrayLen = 0;
	UINT nStartIndex = 0;
	UINT nNextIndex = 0;
	UINT nCount = 0;
public:
	bool Release(void);
	~QueueDef(void);
	bool Load(UINT nLen);
	bool Enqueue(const T *get);
	bool Dequeue(T *&pass);
	UINT GetCount(void);
	bool ArrayIsMax(void);
};
template<typename T>
class StackDef{
	T *array = NULL;
	UINT nArrayLen = 0;
	UINT nNextIndex = 0;
public:
	bool Release(void);
	~StackDef(void);
	bool Load(UINT nLen);
	bool Push(const T *get);
	bool Pop(T *&pass);
};
template<typename T>
class VariableLengthArray{
	T *array = NULL;
	UINT nUnitLen = 0;/*単位長.一回で確保するメモリ長*/
	UINT nArrayLen = 0;/*現在の総メモリ長*/
	UINT nUseLen = 0;/*現在使用中のメモリ長*/
public:
	bool Release(void);
	~VariableLengthArray(void);
	bool Load(UINT nUnitLen);
	T *GetArray(void);
	UINT GetArraySize(void);
	UINT GetUseLen(void);
	bool IsMax(void);
	bool Add(T newT);
};


/*error.cpp*/
struct ErrorInfo{
	const TCHAR *tstrFileName = NULL;
	int nLine = -1;
	const TCHAR *tstrMsg = NULL;
	bool fValue = false;
	LONG64 value = 0;
};
#define ERROR_STACK_LEN 256
class ErrorProc{
	StackDef<ErrorInfo> errorStack;
	TCHAR tstr[TSTR_MAX+2] = {};
public:
	ErrorProc(void);
	~ErrorProc(void);
	bool Push(const TCHAR *tstrFileName, int nLine, const TCHAR *tstrMsg, const bool fValue = false, const LONG64 value = 0);
	bool Pop(bool *fRemain);/*ハンドルを渡した場合はそれに描画とかにしたいね*/
	bool PopAll(void);
	bool Now(const TCHAR *tstrFileName, int nLine, const TCHAR *tstrMsg, const bool fValue = false, const LONG64 value = 0);

	LONG64 value = 0;
};
extern ErrorProc error;

/*エラー用マクロ*/
#define StopError(msg) error.Now(TEXT(__FILE__), __LINE__, TEXT(msg));
#define StopErrorTstr(msg) error.Now(TEXT(__FILE__), __LINE__, msg);
#define StopErrorEx(msg, fValue, value) error.Now(TEXT(__FILE__), __LINE__, TEXT(msg), fValue, value);
#define NR(value) if(!(value)){return StopError("NR()");}
#define NRV(value) if(!(value)){StopError("NRV()");return;}
#define NRN(value) if(!(value)){StopError("NRN()");return NULL;}
#define NE(value) if(!(value)){StopError("NE()");}

#define HRFR(hResult) if(FAILED(error.value = hResult)){return StopErrorEx("HRFR()", true, error.value);}
#define HRFRV(hResult) if(FAILED(error.value = hResult)){StopErrorEx("HRFRV()", true, error.value);return;}

#ifdef DEVELOPPED_MODE
/*debug*/
class DebugProc{
	ID3D12Debug *pmDebug = NULL;

	bool Release(void);
	bool Load(void);
public:
	DebugProc(void);
	~DebugProc(void);
};
extern DebugProc debug;
#endif