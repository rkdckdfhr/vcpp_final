#pragma once
#include <windows.h>

typedef struct threadInfo
{
    HWND  hWnd;
    RECT* pEnemy;       // enemy2의 주소를 가리킴
    RECT* pHitBox;      // hitArea2의 주소를 가리킴
    bool* pIsDead;      // enemy2Dead의 주소를 가리킴
    bool* pIsGameEnd;   // 게임 종료 여부
} TINFO, * PTINFO;

DWORD WINAPI MoveThread(LPVOID param);