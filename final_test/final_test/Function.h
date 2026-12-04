#pragma once

#include <Windows.h>

#define OBJECT_CHAR                     80              /// 나, 적 등 캐릭터에 대한 크기값 ( 좌상단 + 80 )
#define OBJECT_TRAP                     90              /// 잔디나 함정에 대한 크기값 ( 좌상단 + 60 )
#define OBJECT_ITEM                     40              /// 아이템에 대한 크기값 ( 좌상단 + 40 )
#define SCREEN_UI                       150             /// 캐릭터 정보창 Y 좌표
#define SCREEN_GAME                     850             /// 게임 화면 Y 좌표

#define KEY_COUNT                       3               /// 모아야 할 열쇠 갯수
#define HIDE_COUNT                      3               /// 은신처의 갯수
#define WALL_COUNT                      4               /// 벽의 갯수

#define HIT_SIZE                        350             /// 상대 객체와 마주치게 하는 히트박스 사이즈

/// 객체 생성을 지원해주는 함수 \
    인수 설명 : RECT rectParam = 생성하고자 하는 객체 \
               int left, top = 객체의 좌상단 값 지정 \
               int objType = 1: 캐릭터  2: 함정(잔디)  3: 아이템 ( 기본값 3 )
RECT CreateRect(RECT rectParam, int left, int top, int objType = 3);


/// 상대 객체를 받아와 히트스캔 생성
RECT CreateHit(RECT* enemy);


/// 플레이어 객체의 이동을 실행하는 함수 \
    윈도우프로시저에서 wParam ( 키보드 정보 ) \
                     hWnd ( 화면 정보 ) \
                     player ( 현재 캐릭터의 위치 정보 )
/// MOVE_SPEED로 이동속도 결정
void PlayerMove(RECT *player, RECT walls[]);

/// 적 객체가 벽을 바라볼 시 벽에 맞춰서 히트박스를 잘라주는 함수 \
    인수: enemy = 적, hitArea = 히트박스, dir = 방향, walls = 벽 정보
void CutHitBox(const RECT* enemy, RECT* hitArea, int dir, const RECT walls[]);

/// 모든 객체 정보를 가져와 충돌, 열쇠 얻기, 탈출구 개방 등 \
    게임의 전반적인 이벤트들을 실행하는 함수
void CheckHitGame(HWND hWnd, RECT* player, int* life,
                    RECT* hitArea, RECT* hitArea2,
                    RECT keys[], bool keyCollected[], int* collectedCount,
                    RECT hideSpots[], RECT* goal, bool* isGameEnd);