#pragma once
#include "02main.h"


bool ApplicationStateProc::Set(ApplicationState newState)
{
	NR(ApplicationState::AS_START <= newState && newState <= ApplicationState::AS_END);
	state = newState;
	return true;
}
const ApplicationState &ApplicationStateProc::Get(void)
{
	return state;
}
ApplicationStateProc applicationState;