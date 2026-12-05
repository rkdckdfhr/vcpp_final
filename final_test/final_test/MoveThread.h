#pragma once

#include <windows.h>
#include <stdlib.h>
#include <time.h>


typedef struct threadInfo
{
    HWND  hWnd;         /// 넘겨 받을 윈도우 핸들 
    RECT* pEnemy;       /// 넘겨 받을 적의 정보 ( 위치 값 RECT 구조체 )
    RECT* pHitBox;      /// 넘겨 받을 히트박스의 정보
    RECT* pWalls;       /// 넘겨 받을 벽의 정보
    int* pDir;          /// 적 히트박스를 생성하기 위한 현재 바라보는 곳   0 : 상, 1 : 우, 2 : 하, 3 : 좌

    bool* pIsGameEnd;   /// 게임 진행 판별 플래그 true = 게임오버

} TINFO, * PTINFO;

/// 적을 이동시키는 스레드
		
DWORD WINAPI MoveThread(LPVOID param);