#include "Function.h"
#include <stdlib.h>

RECT CreateRect(RECT rectParam, int left, int top, int objType)
{
    rectParam.left = left;
    rectParam.top = top;

    if (1 == objType)
    {
        rectParam.right = left + OBJECT_CHAR;
        rectParam.bottom = top + OBJECT_CHAR;
    }
    else if (2 == objType)
    {
        rectParam.right = left + OBJECT_TRAP;
        rectParam.bottom = top + OBJECT_TRAP;
    }
    else
    {
        rectParam.right = left + OBJECT_ITEM;
        rectParam.bottom = top + OBJECT_ITEM;
    }
    return rectParam;
}

RECT CreateHit(RECT* enemy)
{
    RECT Area;
    if (enemy->top < 500)
    {
        Area.left = enemy->left;
        Area.top = enemy->bottom;
        Area.right = enemy->right;
        Area.bottom = Area.top + HIT_SIZE;
    }
    else
    {
        Area.left = enemy->left;
        Area.top = enemy->top - HIT_SIZE;
        Area.right = enemy->right;
        Area.bottom = enemy->top;
    }
    return Area;
}

// Function.cpp
void PlayerMove(RECT* player)
{
    int speed = 3; // 0.015초마다 3픽셀씩 부드럽게 이동 (속도 조절은 이 숫자로!)

    // 키가 현재 눌려있는 상태(& 0x8000)인지 확인
    if ((GetAsyncKeyState(VK_UP) & 0x8000) && player->top > SCREEN_UI)
    {
        OffsetRect(player, 0, -speed);
    }
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) && player->bottom < 860)
    {
        OffsetRect(player, 0, speed);
    }
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && player->left > 0)
    {
        OffsetRect(player, -speed, 0);
    }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && player->right < 1600)
    {
        OffsetRect(player, speed, 0);
    }
}

void CheckEvent(HWND hWnd, RECT* player, int* hp,
    RECT* hitArea, bool* enemy1Dead,
    RECT* hitArea2, bool* enemy2Dead,
    RECT grass[], bool* inGrass,
    RECT* goal, bool* isGameEnd)
{
    if (*isGameEnd) return;

    RECT temp; // 겹치는 영역을 임시로 담는 변수

    // 1. 첫 번째 적 히트박스에 닿았을 때
    if (!(*enemy1Dead) && IntersectRect(&temp, player, hitArea))
    {
        MessageBox(hWnd, L"상대1과 배틀 시작! (HP -20)", L"배틀", MB_OK);
        *hp -= 20;
        *enemy1Dead = true;         // 적1 정지 플래그
        SetRectEmpty(hitArea);      // 히트박스 사라짐
    }

    // 2. 두 번째 적 히트박스에 닿았을 때
    if (!(*enemy2Dead) && IntersectRect(&temp, player, hitArea2))
    {
        MessageBox(hWnd, L"상대2와 배틀 시작! (HP -20)", L"배틀", MB_OK);
        *hp -= 20;
        *enemy2Dead = true;         // 적2 정지 플래그 (스레드도 멈춤)
        SetRectEmpty(hitArea2);     // 히트박스 사라짐
    }

    // HP가 0 이하가 되면 게임 오버
    if (*hp <= 0)
    {
        *hp = 0;
        *isGameEnd = true;
        MessageBox(hWnd, L"포켓몬이 쓰러졌습니다! 게임 오버!", L"패배", MB_OK);
        return;
    }

    // 3. 풀숲 밟았을 때 (25% 확률 이벤트)
    bool touchGrass = false;
    for (int i = 0; i < GRASS_COUNT; i++)
    {
        if (IntersectRect(&temp, player, &grass[i]))
        {
            touchGrass = true;
            break;
        }
    }

    if (touchGrass && !(*inGrass)) // 풀숲에 새로 들어왔을 때만 1번 실행
    {
        *inGrass = true;
        if (rand() % 100 < 25) // 0~99 중 25 미만 = 25% 확률
        {
            if (rand() % 2 == 0)
            {
                *hp += 15;
                if (*hp > 100) *hp = 100;
                MessageBox(hWnd, L"풀숲에서 상처약을 주웠다! (HP +15)", L"풀숲 이벤트", MB_OK);
            }
            else
            {
                *hp -= 15;
                MessageBox(hWnd, L"야생 포켓몬의 공격! (HP -15)", L"풀숲 이벤트", MB_OK);
            }
        }
    }
    else if (!touchGrass)
    {
        *inGrass = false; // 풀숲에서 나오면 다시 판정 가능하도록 초기화
    }

    // 4. 도착점에 닿았을 때
    if (IntersectRect(&temp, player, goal))
    {
        *isGameEnd = true;
        MessageBox(hWnd, L"도착점에 무사히 도착했습니다! 클리어!", L"게임 클리어", MB_OK);
    }
}