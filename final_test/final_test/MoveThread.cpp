#include "MoveThread.h"
#include "Function.h"

int randNum1 = 0;			/// 랜덤으로 숫자를 받아 숫자로 방향 결정 1 = 상 ( x, y- ) , 2 = 하 ( x, y+ ) , 3 = 좌 ( x-, y ) , 4 = 우 ( x+, y )



DWORD WINAPI MoveThread(LPVOID param)
{
    PTINFO info = (PTINFO)param;

    int startX = info->pEnemy->left; /// 초기 X 좌표 (1020)
    int moveRange = 220;             /// 좌우 순찰 거리
    int dir = -1;                    /// 처음엔 왼쪽으로 순찰  dir이 마이너스면 왼쪽 플러스면 오른쪽

    RECT temp;

    while (!(*info->pIsGameEnd))
    {
        RECT prevEnemy = *info->pEnemy;         /// 이동 전 마지막 위치를 저장


        // 경비원2 이동
        info->pEnemy->left += 4 * dir;
        info->pEnemy->right += 4 * dir;

        // 범위에 닿으면 방향 전환
        if (info->pEnemy->left <= startX - moveRange)
        {
            dir = 1;  // 오른쪽으로 전환
        }
        else if (info->pEnemy->left >= startX + moveRange)
        {
            dir = -1; // 왼쪽으로 전환
        }

        switch (*info->pDir)
        {
            case 0: /// 상
                *info->pHitBox = { info->pEnemy->left, info->pEnemy->top - HIT_SIZE, info->pEnemy->right, info->pEnemy->top };
                break;
            case 1: /// 우
                *info->pHitBox = { info->pEnemy->right, info->pEnemy->top, info->pEnemy->right + HIT_SIZE, info->pEnemy->bottom };
                break;
            case 2: /// 하
                *info->pHitBox = { info->pEnemy->left, info->pEnemy->bottom, info->pEnemy->right, info->pEnemy->bottom + HIT_SIZE };
                break;
            case 3: /// 좌
                *info->pHitBox = { info->pEnemy->left - HIT_SIZE, info->pEnemy->top, info->pEnemy->left, info->pEnemy->bottom };
                break;
        }
        
        /// 벽과 부딪힐 시 적의 객체가 반대로 이동
        for (int i = 0; i < WALL_COUNT; i++)
        {   
            /// 반복문을 사용하여 벽 3개를 한 번에 비교
            if (IntersectRect(&temp, info->pEnemy, &info->pWalls[i]))
            {
                *info->pEnemy = prevEnemy;
                dir *= -1;      /// 음수를 곱하여 방향을 반대로 바꿈

                break;
            }
        }

        //// 이동 방향에 맞춰 손전등 시야도 앞쪽(위쪽 또는 진행 방향)으로 갱신
        //info->pHitBox->left = info->pEnemy->left;
        //info->pHitBox->right = info->pEnemy->right;
        //info->pHitBox->top = info->pEnemy->top - HIT_SIZE;
        //info->pHitBox->bottom = info->pEnemy->top;

        CutHitBox(info->pEnemy, info->pHitBox, *info->pDir, info->pWalls);

        InvalidateRect(info->hWnd, NULL, FALSE);
        Sleep(25);
    }

    ExitThread(0);
    return 0;
}