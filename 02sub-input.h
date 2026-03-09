#pragma once
#include <timeapi.h>
#pragma comment(lib, "Winmm")

/*key.cpp*/
enum class KeyIndex{
	KI_LEFT,
	KI_TOP,
	KI_RIGHT,
	KI_BOTTOM,

	KI_ENTER,
	KI_SPACE,
	KI_CONTROL,
	KI_SHIFT,

	KI_SCROLL_UP,
	KI_SCROLL_DOWN,

	KI_CLICK_LEFT,
	KI_CLICK_RIGHT,

	KI_A,
	KI_B,
	KI_C,
	KI_D,
	KI_E,
	KI_F,
	KI_G,
	KI_H,
	KI_I,
	KI_J,
	KI_K,
	KI_L,
	KI_M,
	KI_N,
	KI_O,
	KI_P,
	KI_Q,
	KI_R,
	KI_S,
	KI_T,
	KI_U,
	KI_V,
	KI_W,
	KI_X,
	KI_Y,
	KI_Z,

	KI_MAX,
};
#define KEYINFO_DOWNCOUNT_UP 0xFFFFFFFF

/*CheckAllKey()で、キーボード状態を反映しない(Set~()からの設定のみ反映)*/
#define VK_NONE 0x9F/*未使用キーコード*/

struct KeyInfo{
	KeyIndex kiCode = KeyIndex::KI_MAX;
	UINT vkCode = 0;
	UINT nDownCount = 0;
	bool fUp = false;/*キーを離した直後のみtrue*/
	bool fDownInheritance = false;/*キーを判定に使用した際、その後そのフレーム内で判定に使用されたくないならIsKeyDown()でfalseとする*/
	bool fUpInheritance = false;
	
	KeyInfo(KeyIndex __kiCode, UINT __vkCode);

	void Initialize(void);
};
class KeyProc{
	KeyInfo keyInfo[u(KeyIndex::KI_MAX)] = {
		{KeyIndex::KI_LEFT, VK_LEFT},
		{KeyIndex::KI_TOP, VK_UP},
		{KeyIndex::KI_RIGHT, VK_RIGHT},
		{KeyIndex::KI_BOTTOM, VK_DOWN},

		{KeyIndex::KI_ENTER, VK_RETURN},
		{KeyIndex::KI_SPACE, VK_SPACE},

		{KeyIndex::KI_CONTROL, VK_CONTROL},
		{KeyIndex::KI_SHIFT, VK_SHIFT},

		{KeyIndex::KI_SCROLL_UP, VK_NONE},
		{KeyIndex::KI_SCROLL_DOWN, VK_NONE},

		{KeyIndex::KI_CLICK_LEFT, VK_NONE},
		{KeyIndex::KI_CLICK_RIGHT, VK_NONE},


		{KeyIndex::KI_A, 'A'},
		{KeyIndex::KI_B, 'B'},
		{KeyIndex::KI_C, 'C'},
		{KeyIndex::KI_D, 'D'},
		{KeyIndex::KI_E, 'E'},
		{KeyIndex::KI_F, 'F'},
		{KeyIndex::KI_G, 'G'},
		{KeyIndex::KI_H, 'H'},
		{KeyIndex::KI_I, 'I'},
		{KeyIndex::KI_J, 'J'},
		{KeyIndex::KI_K, 'K'},
		{KeyIndex::KI_L, 'L'},
		{KeyIndex::KI_M, 'M'},
		{KeyIndex::KI_N, 'N'},
		{KeyIndex::KI_O, 'O'},
		{KeyIndex::KI_P, 'P'},
		{KeyIndex::KI_Q, 'Q'},
		{KeyIndex::KI_R, 'R'},
		{KeyIndex::KI_S, 'S'},
		{KeyIndex::KI_T, 'T'},
		{KeyIndex::KI_U, 'U'},
		{KeyIndex::KI_V, 'V'},
		{KeyIndex::KI_W, 'W'},
		{KeyIndex::KI_X, 'X'},
		{KeyIndex::KI_Y, 'Y'},
		{KeyIndex::KI_Z, 'Z'},
	};
	void AllKeyInitialize(void);

	bool fSetDown[u(KeyIndex::KI_MAX)] = {};

public:
	/*次のCheckAllKey()呼び出し時に論理和で反映されます*/
	void SetDown(KeyIndex kiCode);

	bool CheckAllKey(void);

	/*キーダウンならtrue*/
	const bool IsKeyDown(KeyIndex ki, bool __fInheritance = false, UINT nRepeatCount = 0);

	/*キーが上がった直後フレームならtrue*/
	const bool IsKeyUp(KeyIndex ki, bool __fInheritance = false);
};

enum class MouseButtonIndex{
	MBI_LEFT,
	MBI_CENTER,
	MBI_RIGHT,

	MBI_MAX,
};
struct CursorInfo{
	/*クリック位置.クリックされないと更新されない*/
	POINT clickPos[u(MouseButtonIndex::MBI_MAX)] = {};
	/*現在地*/
	POINT pos = {};
};
class CursorProc: private CursorInfo{
public:
	/*クライアント座標*/
	bool SetClickPos(MouseButtonIndex mbi, LONG x, LONG y);
	bool CheckState(void);
};

class InputProc{
public:
	KeyProc key;
	CursorProc cursor;

	/*一部ウィンドウメッセージを読み替えてkey.SetDown()等を呼びます*/
	bool CheckByMsg(MSG *msg);
	bool CheckAll(void);
};

extern class InputProc input;
