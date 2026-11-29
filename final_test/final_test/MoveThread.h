#pragma once

#include <windows.h>
#include <stdlib.h>
#include <time.h>


typedef struct threadInfo
{
    HWND  hWnd;
    RECT* pEnemy;
    RECT* pHitBox;
    bool* pIsGameEnd;

} TINFO, * PTINFO;

/// 상대 객체의 히트박스 360도 회전을 위한 함수 \
		
DWORD WINAPI MoveThread(LPVOID param);