#pragma once

#include "00main.h"
#include "00error.h"

/*QueueDef*/
template<typename T>
bool QueueDef<T>::Release(void)
{
	DelArray(array);
	nArrayLen = 0;
	nStartIndex = 0;
	nNextIndex = 0;
	return true;
}
template<typename T>
QueueDef<T>::~QueueDef(void)
{
	NRV(Release());
	return;
}
template<typename T>
bool QueueDef<T>::Load(UINT nLen)
{
	NR(nLen);
	NR(Release());
	NR(array = new T[nArrayLen = nLen]);
	return true;
}
template<typename T>
bool QueueDef<T>::Enqueue(const T *get)
{
	NR(array);
	NR(get);
	if(nCount >= nArrayLen){
		return StopError("QueueDef<T>::Enqueue(): これ以上Enqueue出来ません。");
	}
	array[nNextIndex++] = *get;
	nCount++;
	return true;
}
template<typename T>
bool QueueDef<T>::Dequeue(T *&pass)
{
	NR(array);
	if(!nCount){
		/*もう返すものがない*/
		pass = NULL;
	}else{
		pass = &array[nStartIndex++];
		nCount--;
	}
	return true;
}
template<typename T>
UINT QueueDef<T>::GetCount(void)
{
	return nCount;
}
template<typename T>
bool QueueDef<T>::ArrayIsMax(void)
{
	return nCount == nArrayLen;
}

////////////////////////////////////////////////////////////////////////////////////
/*StackDef*/
template<typename T>
bool StackDef<T>::Release(void)
{
	DelArray(array);
	nArrayLen = 0;
	nNextIndex = 0;
	return true;
}
template<typename T>
StackDef<T>::~StackDef(void)
{
	NRV(Release());
	return;
}
template<typename T>
bool StackDef<T>::Load(UINT nLen)
{
	NR(nLen);
	NR(Release());
	NR(array = new T[nArrayLen = nLen]);
	return true;
}
template<typename T>
bool StackDef<T>::Push(const T *get)
{
	NR(array);
	NR(get);
	if(nNextIndex >= nArrayLen){
		return StopError("StackDef<T>::Push(): これ以上Push出来ません。");
	}
	array[nNextIndex++] = *get;
	return true;
}
template<typename T>
bool StackDef<T>::Pop(T *&pass)
{
	NR(array);
	if(!nNextIndex){
		/*もう返すものがない*/
		pass = NULL;
	}else{
		pass = &array[--nNextIndex];
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////////
/*VariableLengthArray*/
template<typename T>
bool VariableLengthArray<T>::Release(void)
{
	DelArray(array);
	nUnitLen = 0;
	nArrayLen = 0;
	nUseLen = 0;

	return true;
}
template<typename T>
VariableLengthArray<T>::~VariableLengthArray(void)
{
	NRV(Release());
}
template<typename T>
bool VariableLengthArray<T>::Load(UINT __nUnitLen)
{
	NR(__nUnitLen);
	NR(Release());

	NR(array = new T[__nUnitLen]);
	nArrayLen = nUnitLen = __nUnitLen;
	nUseLen = 0;

	return true;
}
template<typename T>
T *VariableLengthArray<T>::GetArray(void)
{
	NRN(array);
	return array;
}
template<typename T>
UINT VariableLengthArray<T>::GetArraySize(void)
{
	return nArrayLen * u(sizeof(T));
}
template<typename T>
UINT VariableLengthArray<T>::GetUseLen(void)
{
	return nUseLen;
}
template<typename T>
bool VariableLengthArray<T>::IsMax(void)
{
	return nUseLen >= nArrayLen;
}
template<typename T>
bool VariableLengthArray<T>::Add(T newT)
{
	if(nUseLen >= nArrayLen){
		T *newArray = NULL;
		NR(newArray = new T[nArrayLen + nUnitLen]);
		for(UINT i = 0; i < nArrayLen; i++){
			newArray[i] = array[i];
		}
		nArrayLen += nUnitLen;
		DelArray(array);
		array = newArray;
	}
	array[nUseLen++] = newT;

	return true;
}


ErrorProc::ErrorProc(void)
{
	NRV(errorStack.Load(ERROR_STACK_LEN));
}
ErrorProc::~ErrorProc(void)
{
	NRV(errorStack.Release());
}
/*これだけ必ずfalseを返します*/
bool ErrorProc::Now(const TCHAR *tstrFileName, int nLine, const TCHAR *tstrMsg, const bool fValue, const LONG64 value)
{
	if(fValue){
		wsprintf(tstr, TEXT("file: %s\nline: %d\nmsg : %s\nvalue(int): %d\nvalue(16): 0x%X"), tstrFileName, nLine, tstrMsg, i(value), __sc(HRESULT, value));
	}else{
		wsprintf(tstr, TEXT("file: %s\nline: %d\nmsg : %s"), tstrFileName, nLine, tstrMsg);
	}
	MessageBox(NULL, tstr, TEXT("ErrorProc::Pop()"), MB_OK);
	return false;
}
bool ErrorProc::Push(const TCHAR *tstrFileName, int nLine, const TCHAR *tstrMsg, const bool fValue, const LONG64 value)
{
	static ErrorInfo get;
	get = {tstrFileName, nLine, tstrMsg, fValue, value};
	NR(errorStack.Push(&get));
	return true;
}
bool ErrorProc::Pop(bool *fRemain = NULL)
{
	static ErrorInfo *get = NULL;
	if(fRemain){
		*fRemain = false;
	}
	NR(errorStack.Pop(get));
	if(get){
		/*戻り値(必ずfalse)は無視*/
		Now(get->tstrFileName, get->nLine, get->tstrMsg);
		if(fRemain){
			*fRemain = true;
		}
	}
	return true;
}
bool ErrorProc::PopAll(void)
{
	static bool fRemain = false;
	do{
		NR(Pop(&fRemain));
	}while(fRemain);

	return true;
}

ErrorProc error;