#pragma once

#include "03main.h"

/*messageloop.cpp*/
/*直前1秒間で受け取ったfpsになるように調整する*/
class FPSManager{
	UINT fps = 1;
	///*過去1秒間の描画した時刻Array*/
	//QueueDef<DWORD> dwFrameTimeQueueArray;
	//DWORD dwBaseTime = 0;/*1オリジンで60フレーム前の時刻(直前にDequeueで取得した値)*/
	//DWORD dwNextFrameTime = 0;
	DWORD dwBeforeFrameTime = 0;
public:
	bool Start(UINT __fps);
	/*現在時刻 >= 次に描画すべき時刻-nForwardTime　なら、キューを更新しtrueを返す*/
	bool ItsNextFrameTime(DWORD dwNow/*ユーザー定義時刻でOK*/, DWORD nForwardTime = 0/*前倒しカウント*/);
};
class MessageLoop{
	MSG msg = {};
	FPSManager fpsManager;

	bool StartUpLoop(void);
public:
	bool MainLoop(UINT fps);
	int GetExitCode(void);
};

extern MessageLoop messageloop;