#include "Function.h"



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

    /// 첫 생성시 적의 위치가 위면 아래를 보게 아래면 위를 보게 선언
    /// 맵의 Y 좌표를 반으로 나눴을 때 중간 = 500
    /// 500 보다 낮으면 객체가 위에 존재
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

void PlayerMove(RECT *player, RECT walls[])
{
    /// 0.015초마다 4픽셀씩 이동 (더 빠르게 하려면 숫자를 키우세요)
    int speed = 4; 

    RECT temp;
    /// 이동 전 좌표 저장 ( 벽에 충돌 시 뛰어넘지 않게 하기 위함 )
    RECT prev = *player;

    /*
        GetAsyncKeyState() 함수는 키가 눌린 상태에서 누르지 않으면 0x0000 이전에 눌렀다 떼면 0x0001을
        누르는 중이면 0x8001과 0x8000을 반환하기 때문에 & 0x8000 and 연산을 사용하면 눌리고 있을 때만
        참을 반환함
    */

    if ((GetAsyncKeyState(VK_UP) & 0x8000) && player->top > SCREEN_UI)
    {
        player->top -= speed;
        player->bottom -= speed;
    }
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) && player->bottom < SCREEN_GAME)
    {
        player->top += speed;
        player->bottom += speed;
    }

    for (int i = 0; i < WALL_COUNT; i++)
    {
        if (IntersectRect(&temp, player, &walls[i]))
        {
            player->top = prev.top;
            player->bottom = prev.bottom;
            break;
        }
    }

    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && player->left > 0)
    {
        player->left -= speed;
        player->right -= speed;
    }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && player->right < 1600)
    {
        player->left += speed;
        player->right += speed;
    }

    for (int i = 0; i < WALL_COUNT; i++)
    {
        if (IntersectRect(&temp, player, &walls[i]))
        {
            player->left = prev.left;
            player->right = prev.right;
            break;
        }
    }

}

void CutHitBox(const RECT* enemy, RECT* hitArea, int dir, const RECT walls[])
{
    RECT temp;

    switch (dir)
    {
    case 0: /// 상
        *hitArea = { enemy->left, enemy->top - HIT_SIZE, enemy->right, enemy->top };
        for (int i = 0; i < WALL_COUNT; i++)
        {
            if (IntersectRect(&temp, hitArea, &walls[i]))
            {
                /// 벽의 아랫면(walls[i].bottom)까지만 시야 허용
                if (walls[i].bottom > hitArea->top) hitArea->top = walls[i].bottom;
            }
        }
        break;

    case 1: /// 우
        *hitArea = { enemy->right, enemy->top, enemy->right + HIT_SIZE, enemy->bottom };
        for (int i = 0; i < WALL_COUNT; i++)
        {
            if (IntersectRect(&temp, hitArea, &walls[i]))
            {
                /// 벽의 왼쪽면(walls[i].left)까지만 시야 허용
                if (walls[i].left < hitArea->right) hitArea->right = walls[i].left;
            }
        }
        break;

    case 2: /// 하
        *hitArea = { enemy->left, enemy->bottom, enemy->right, enemy->bottom + HIT_SIZE };
        for (int i = 0; i < WALL_COUNT; i++)
        {
            if (IntersectRect(&temp, hitArea, &walls[i]))
            {
                /// 벽의 윗면(walls[i].top)까지만 시야 허용
                if (walls[i].top < hitArea->bottom) hitArea->bottom = walls[i].top;
            }
        }
        break;

    case 3: /// 좌
        *hitArea = { enemy->left - HIT_SIZE, enemy->top, enemy->left, enemy->bottom };
        for (int i = 0; i < WALL_COUNT; i++)
        {
            if (IntersectRect(&temp, hitArea, &walls[i]))
            {
                /// 벽의 오른쪽면(walls[i].right)까지만 시야 허용
                if (walls[i].right > hitArea->left) hitArea->left = walls[i].right;
            }
        }
        break;
    }
}


void CheckHitGame(HWND hWnd, RECT* player, int* life,
    RECT* hitArea, RECT* hitArea2,
    RECT keys[], bool keyCollected[], int* collectedCount,
    RECT hideSpots[], RECT* goal, bool* isGameEnd)
{
    if (*isGameEnd) return;

    RECT temp;

    /// 1. 은신처(초록 수풀) 안에 숨어 있는지 먼저 확인
    bool isHiding = false;
    for (int i = 0; i < HIDE_COUNT; i++)
    {
        if (IntersectRect(&temp, player, &hideSpots[i]))
        {
            isHiding = true;
            break;
        }
    }

    /// 2. 숨어 있지 않을 때만 경비원 시야(hitArea, hitArea2)에 발각됨!
    if (!isHiding)
    {
        if (IntersectRect(&temp, player, hitArea) || IntersectRect(&temp, player, hitArea2))
        {
            (*life)--;
            if (*life <= 0)
            {
                *life = 0;
                *isGameEnd = true;
                MessageBox(hWnd, L"경비원에게 모두 들켰습니다! 게임 오버!", L"검거됨", MB_OK | MB_ICONERROR);
                return;
            }
            else
            {
                /// 경비원 손전등에 발각 시 현재까지 모은 열쇠 정보 ( collectedCount )를 0으로 만들고 \
                    keyCollected[ 0 ~ 3 ]을 전부 false로 바꿔 열쇠를 재생성
                *collectedCount = 0;
                for (int i = 0; i < KEY_COUNT; i++)
                {
                    keyCollected[i] = false;
                }

                MessageBox(hWnd, L"경비원의 손전등에 발각되었습니다! 시작 지점으로 돌아갑니다.", L"발각!", MB_OK | MB_ICONWARNING);
                // 시작 위치(30, 700)로 강제 이동
                *player = CreateRect(*player, 30, 700, 1);
                return;
            }
        }
    }

    /// 3. 열쇠 줍기 판정
    for (int i = 0; i < KEY_COUNT; i++)
    {
        if (!keyCollected[i] && IntersectRect(&temp, player, &keys[i]))
        {
            keyCollected[i] = true;
            (*collectedCount)++;
        }
    }

    /// 4. 탈출구 도착 판정 (열쇠 3개를 다 모았을 때만 탈출 가능)
    if (IntersectRect(&temp, player, goal))
    {
        if (*collectedCount >= KEY_COUNT)
        {
            *isGameEnd = true;
            MessageBox(hWnd, L"열쇠를 모두 모아 무사히 탈출했습니다! 클리어!", L"탈출 성공", MB_OK);
        }
    }
}