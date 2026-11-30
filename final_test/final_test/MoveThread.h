#pragma once

#include <windows.h>
#include <stdlib.h>
#include <time.h>


typedef struct threadInfo
{
    HWND  hWnd;
    RECT* pEnemy;
    RECT* pHitBox;
    int* pDir;
    bool* pIsGameEnd;

} TINFO, * PTINFO;

/// 적을 이동시키는 스레드
		
DWORD WINAPI MoveThread(LPVOID param);