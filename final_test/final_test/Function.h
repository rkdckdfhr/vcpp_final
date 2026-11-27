#pragma once
#include <Windows.h>

#define OBJECT_CHAR     80      // 캐릭터 크기
#define OBJECT_TRAP     60      // 풀숲 크기
#define OBJECT_ITEM     60      // 도착점 크기
#define SCREEN_UI       120     // 상단 UI 높이
#define HIT_SIZE        250     // 적 시야(히트박스) 길이
#define GRASS_COUNT     4       // 풀숲 개수

// 객체 생성 함수 (원래 코드 유지)
RECT CreateRect(RECT rectParam, int left, int top, int objType = 3);

// 히트박스 생성 함수 (원래 코드 유지)
RECT CreateHit(RECT* enemy);

// Function.h
void PlayerMove(RECT* player);

// 충돌 및 이벤트(배틀, 풀숲 25%, 도착) 처리 함수
void CheckEvent(HWND hWnd, RECT* player, int* hp,
    RECT* hitArea, bool* enemy1Dead,
    RECT* hitArea2, bool* enemy2Dead,
    RECT grass[], bool* inGrass,
    RECT* goal, bool* isGameEnd);