#pragma once
#include "00main.h"

float absf(const float get)
{
	return get < 0.0f ? -get : get;
}
bool IsSameRect(const RECT &a, const RECT &b)
{
	return a.left == b.left  &&  a.top == b.top  &&  a.right == b.right  &&  a.bottom == b.bottom;
}
