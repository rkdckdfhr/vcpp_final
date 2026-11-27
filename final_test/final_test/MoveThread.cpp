#include "MoveThread.h"
#include "Function.h"

DWORD WINAPI MoveThread(LPVOID param)
{
    PTINFO info = (PTINFO)param;

    int startX = info->pEnemy->left; // 처음 생성된 X위치 기억
    int moveRange = 200;             // 좌우로 움직일 최대 거리
    int dir = 1;                     // 1: 오른쪽 이동, -1: 왼쪽 이동

    while (!(*info->pIsGameEnd))
    {
        // 배틀이 종료되면 움직임 멈춤!
        if (*info->pIsDead)
        {
            break;
        }

        // 좌우 이동
        OffsetRect(info->pEnemy, 5 * dir, 0);

        // 정해진 거리에 도달하면 방향 반전
        if (info->pEnemy->left >= startX + moveRange)
        {
            dir = -1;
        }
        else if (info->pEnemy->left <= startX - moveRange)
        {
            dir = 1;
        }

        // 히트박스도 적을 따라 같이 이동 (위쪽 시야 기준)
        info->pHitBox->left = info->pEnemy->left;
        info->pHitBox->right = info->pEnemy->right;
        info->pHitBox->top = info->pEnemy->top - HIT_SIZE;
        info->pHitBox->bottom = info->pEnemy->top;

        InvalidateRect(info->hWnd, NULL, FALSE);
        Sleep(30); // 이동 속도 조절 (숫자가 작을수록 빨라짐)
    }

    return 0;
}