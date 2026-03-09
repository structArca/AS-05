#pragma once
#include "02main.h"
#include "02sub-input.h"


KeyInfo::KeyInfo(KeyIndex __kiCode, UINT __vkCode)
{
	kiCode = __kiCode;
	vkCode = __vkCode;
	Initialize();
}
void KeyInfo::Initialize(void)
{
	nDownCount = 0;
	fUp = false;
}

void KeyProc::AllKeyInitialize(void)
{
	for(UINT i = 0; i < u(KeyIndex::KI_MAX); i++){
		keyInfo[i].Initialize();
	}
	return;
}
bool KeyProc::CheckAllKey(void)
{
	static BYTE fKeyState[256] = {};

	/*ここのキー状態を取得*/
	NR(GetKeyboardState(fKeyState));
		
	/*keyStateに反映*/
	BYTE vkState = 0;

	for(UINT i = 0; i < u(KeyIndex::KI_MAX); i++){
		keyInfo[i].fUp = false;
		keyInfo[i].fUpInheritance = false;
		keyInfo[i].fDownInheritance = false;

		if(keyInfo[i].vkCode == VK_NONE){
			vkState = 0;
		}else{
			vkState = fKeyState[keyInfo[i].vkCode];
		}

		if(fSetDown[i]){
			vkState |= topBit(BYTE);
			fSetDown[i] = false;
		}

		if(vkState & topBit(BYTE)){
			keyInfo[i].nDownCount++;
			keyInfo[i].fDownInheritance = true;
		}else{
			if(keyInfo[i].nDownCount){/*キーアップ*/
				keyInfo[i].nDownCount = 0;
				keyInfo[i].fUp = true;
				keyInfo[i].fUpInheritance = true;
			}
		}
	}

	return true;
}
void KeyProc::SetDown(KeyIndex kiCode)
{
	fSetDown[u(kiCode)] = true;
	return;
}

/*キーダウンならtrue*/
const bool KeyProc::IsKeyDown(KeyIndex ki, bool __fInheritance, UINT nRepeatCount)
{
	NR(0 <= u(ki) && u(ki) < u(KeyIndex::KI_MAX));
	static UINT nCount;
	static bool fReturn;
	nCount = keyInfo[u(ki)].nDownCount;
	fReturn = false;

	if(nCount && keyInfo[u(ki)].fDownInheritance){
		if(nCount == 1){
			fReturn = true;
		}else{
			if(nRepeatCount){
				fReturn = !f(nCount % nRepeatCount);
			}
		}
	}

	if(fReturn){
		keyInfo[u(ki)].fDownInheritance = __fInheritance;
	}

	return fReturn;
}

/*キーが上がった直後フレームならtrue*/
const bool KeyProc::IsKeyUp(KeyIndex ki, bool __fInheritance)
{
	NR(0 <= u(ki) && u(ki) < u(KeyIndex::KI_MAX));
	static bool fReturn;
	fReturn = false;

	if(keyInfo[u(ki)].fUp && keyInfo[u(ki)].fUpInheritance){
		fReturn = true;
	}

	if(fReturn){
		keyInfo[u(ki)].fUpInheritance = __fInheritance;
	}

	return fReturn;
}

bool CursorProc::SetClickPos(MouseButtonIndex mbi, LONG x, LONG y)
{
	NR(u(mbi) < u(MouseButtonIndex::MBI_MAX));
	clickPos[u(mbi)].x = x;
	clickPos[u(mbi)].y = y;

	return true;
}
bool CursorProc::CheckState(void)
{
	GetCursorPos(&pos);
	return true;
}

bool InputProc::CheckByMsg(MSG *msg)
{
	static WORD hiWord, loWord;
	switch(msg->message){
	case WM_LBUTTONDOWN:
		key.SetDown(KeyIndex::KI_CLICK_LEFT);
		NR(cursor.SetClickPos(MouseButtonIndex::MBI_LEFT, l(LOWORD(msg->lParam)), l(HIWORD(msg->lParam))));
		break;
	case WM_RBUTTONDOWN:
		key.SetDown(KeyIndex::KI_CLICK_RIGHT);
		NR(cursor.SetClickPos(MouseButtonIndex::MBI_RIGHT, l(LOWORD(msg->lParam)), l(HIWORD(msg->lParam))));
		break;
	case WM_MOUSEWHEEL:
		if(hiWord = HIWORD(msg->wParam)){
			if(hiWord & topBit(WORD)){
				key.SetDown(KeyIndex::KI_SCROLL_UP);
			}else{
				key.SetDown(KeyIndex::KI_SCROLL_DOWN);
			}
		}
		break;
	}
	return true;
}

bool InputProc::CheckAll(void)
{
	NR(key.CheckAllKey());
	NR(cursor.CheckState());

	return true;
}

class InputProc input;
