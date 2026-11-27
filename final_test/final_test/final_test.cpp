#include "framework.h"
#include "final_test.h"
#include "Function.h"
#include "MoveThread.h"
#include <time.h>
#include <stdlib.h>

#define MAX_LOADSTRING 100

// 전역 변수:
HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

/*
캐릭터가 뚝뚝 끊기지 않고 부드럽게 움직이는 구조는 **① 빠른 타이머(15ms 간격)**,
**② 실시간 키 상태 감지(`GetAsyncKeyState`)**, **③ 더블 버퍼링(깜빡임 제거)** 세 가지가 맞물려 돌아가는 원리입니다.

### 1. 기존 방식(`WM_KEYDOWN` + `Sleep`)이 끊겼던 이유

    * **OS 키 입력 지연:** `WM_KEYDOWN`은 메모장에 글자를 꾹 누를 때처럼 처음 한 번 입력된 뒤 약 0.5초 쉬었다가 연속 입력되는 운영체제(Windows) 규칙을 따릅니다.
    * **스레드 정지:** 반복문 안에서 `Sleep()`을 걸면 프로그램 전체가 그 시간 동안 얼어붙어 다른 입력이나 화면 갱신을 처리하지 못합니다.
    
---

### 2. 부드럽게 움직이는 3단계 동작 구조

1. **초당 약 60회 호출되는 전용 타이머 (`SetTimer(hWnd, 2, 15, NULL)`)**
    * `WM_CREATE`에서 2번 타이머를 **15ms(0.015초)** 간격으로 설정합니다.
    * 키보드를 누르든 안 누르든, 게임이 실행되는 동안 1초에 약 66번씩 `WM_TIMER`의 `2 == wParam` 블록이 규칙적으로 실행됩니다.


2. **실시간 키 눌림 확인 (`GetAsyncKeyState` + `OffsetRect`)**
    * 타이머가 울릴 때마다 `PlayerMove(&player)`가 호출됩니다.
    * `GetAsyncKeyState(VK_UP) & 0x8000`은 메시지가 올 때까지 기다리지 않고, 지금 이 순간 키보드가 물리적으로 눌려 있는지(`0x8000`)를 즉시 확인합니다.
    * 눌려 있다면 `OffsetRect`로 좌표를 **3픽셀씩** 아주 작게 이동시킵니다. "0.015초마다 3픽셀씩"
    계속 밀어주기 때문에 사람 눈에는 미끄러지듯 연속으로 움직이는 것처럼 보입니다.
    * 또한 `else if` 대신 `if`를 각각 사용했기 때문에 위쪽(`VK_UP`)과 오른쪽(`VK_RIGHT`)을 동시에 누르면
    X, Y 좌표가 함께 변해 대각선 이동도 자연스럽게 이루어집니다.


3. **가상 도화지로 깜빡임 제거 (`BitBlt` 더블 버퍼링)**
    * 15ms마다 화면을 새로 그리면(`InvalidateRect(..., FALSE)`) 기존 그림을 지우고 다시 그리는 과정 때문에 화면이 파르르 떨립니다.
    * 이를 막기 위해 `WM_PAINT`에서는 실제 모니터(`realHdc`)에 바로 그리지 않고, 메모리 상의 가상 도화지(`hdc`)에
    배경, 풀숲, 캐릭터를 모두 완성한 뒤 `BitBlt` 함수로 실제 화면에 도장 찍듯 한 번에 복사합니다.



---

### 전체 실행 흐름 요약

    > **[2번 타이머 발동 (0.015초마다)]** → **`GetAsyncKeyState`로 눌린 방향키 확인** →
    **`OffsetRect`로 3픽셀 이동** → **`CheckEvent`로 풀숲/적/도착점 충돌 검사** →
    **`InvalidateRect(..., FALSE)` 호출** → **`WM_PAINT`에서 가상 도화지에 그린 후 `BitBlt`로 화면 출력**

    발표나 보고서에 적으실 때는 "운영체제의 키 반복 지연을 피하기 위해 15ms 주기의 타이머와
    `GetAsyncKeyState`를 결합하여 프레임 단위로 3픽셀씩 좌표를 갱신하고, 메모리 DC를 이용한 더블 버퍼링(`BitBlt`)으로
    고속 갱신 시 발생하는 화면 깜빡임을 해결했다"고 설명하시면 완벽합니다.
*/

// --- 게임 객체들 ---
RECT player;
int playerHP = 100;             // 내 포켓몬 체력

RECT enemy;                     // 적 1 (제자리 4방향 회전)
RECT hitArea;
bool enemy1Dead = false;        // 적 1 배틀 종료 여부

RECT enemy2;                    // 적 2 (스레드로 좌우 이동)
RECT hitArea2;
bool enemy2Dead = false;        // 적 2 배틀 종료 여부

RECT grass[GRASS_COUNT];        // 풀숲 4개
bool inGrass = false;           // 풀숲 중복 발동 방지

RECT goal;                      // 도착점
RECT statUi;                    // 상단 UI 화면
bool isGameEnd = false;         // 게임 클리어/오버 여부

int randNum = 0;                // 0: 상, 1: 우, 2: 하, 3: 좌
TINFO tInfo;                    // 스레드에 넘길 정보

// 함수 선언:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_FINALTEST, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_FINALTEST));
    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_FINALTEST));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_FINALTEST);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        0, 0, 1650, 920, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        srand((unsigned int)time(NULL));

        // ★ 이 좌표 초기화 코드들이 WM_CREATE 안에 꼭 있어야 도형이 그려집니다!
        statUi = { 0, 0, 2000, SCREEN_UI };

        player = CreateRect(player, 50, 700, 1);
        enemy = CreateRect(enemy, 300, 250, 1);
        enemy2 = CreateRect(enemy2, 950, 650, 1);

        // 풀숲 4개 배치
        grass[0] = CreateRect(grass[0], 200, 650, 2);
        grass[1] = CreateRect(grass[1], 260, 650, 2);
        grass[2] = CreateRect(grass[2], 650, 400, 2);
        grass[3] = CreateRect(grass[3], 710, 400, 2);

        // 도착점 배치
        goal = CreateRect(goal, 1450, 200, 3);

        hitArea = { enemy.left, enemy.top - HIT_SIZE, enemy.right, enemy.top };
        hitArea2 = CreateHit(&enemy2);

        // 1번 타이머: 적 1 회전 (1.5초)
        SetTimer(hWnd, 1, 1500, NULL);

        // 2번 타이머: 캐릭터 부드러운 이동 (15ms)
        SetTimer(hWnd, 2, 15, NULL);

        // 적 2 좌우 이동 스레드 시작
        tInfo.hWnd = hWnd;
        tInfo.pEnemy = &enemy2;
        tInfo.pHitBox = &hitArea2;
        tInfo.pIsDead = &enemy2Dead;
        tInfo.pIsGameEnd = &isGameEnd;
        CreateThread(NULL, 0, MoveThread, (LPVOID)&tInfo, 0, NULL);
    }
    break;

    case WM_TIMER:
    {
        // 1번 타이머: 적 1 시야 회전 (기존 코드 그대로)
        if (1 == wParam && !enemy1Dead && !isGameEnd)
        {
            randNum = rand() % 4;
            switch (randNum)
            {
            case 0: hitArea = { enemy.left, enemy.top - HIT_SIZE, enemy.right, enemy.top }; break;
            case 1: hitArea = { enemy.right, enemy.top, enemy.right + HIT_SIZE, enemy.bottom }; break;
            case 2: hitArea = { enemy.left, enemy.bottom, enemy.right, enemy.bottom + HIT_SIZE }; break;
            case 3: hitArea = { enemy.left - HIT_SIZE, enemy.top, enemy.left, enemy.bottom }; break;
            }
            InvalidateRect(hWnd, NULL, FALSE);
        }
        // ★ 추가: 2번 타이머 (캐릭터 부드러운 이동 & 충돌 체크)
        else if (2 == wParam && !isGameEnd)
        {
            // 메시지 박스(배틀/이벤트 창)가 떠 있을 때는 움직이지 않도록 창 활성화 확인
            if (GetActiveWindow() == hWnd)
            {
                PlayerMove(&player);
                CheckEvent(hWnd, &player, &playerHP,
                    &hitArea, &enemy1Dead,
                    &hitArea2, &enemy2Dead,
                    grass, &inGrass,
                    &goal, &isGameEnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
    }
    break;

   

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC realHdc = BeginPaint(hWnd, &ps); // 1. 실제 모니터 화면

        // 2. 깜빡임 방지용 가상 도화지(hdc) 만들기
        HDC hdc = CreateCompatibleDC(realHdc);
        HBITMAP memBit = CreateCompatibleBitmap(realHdc, 1650, 920);
        HBITMAP oldBit = (HBITMAP)SelectObject(hdc, memBit);

        // 가상 도화지를 하얀색으로 깨끗이 칠하기
        PatBlt(hdc, 0, 0, 1650, 920, WHITENESS);

        // ================= [여기서부터 그림 그리기] =================

        // 상단 UI 창 및 HP 표시
        Rectangle(hdc, statUi.left, statUi.top, statUi.right, statUi.bottom);
        WCHAR hpText[64];
        wsprintf(hpText, L"내 포켓몬 HP : %d / 100", playerHP);
        TextOut(hdc, 30, 50, hpText, lstrlen(hpText));

        // 풀숲 그리기 (초록색)
        HBRUSH greenBrush = CreateSolidBrush(RGB(150, 230, 150));
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, greenBrush);
        for (int i = 0; i < GRASS_COUNT; i++)
        {
            Rectangle(hdc, grass[i].left, grass[i].top, grass[i].right, grass[i].bottom);
        }

        // 도착점 그리기 (파란색)
        HBRUSH blueBrush = CreateSolidBrush(RGB(130, 180, 255));
        SelectObject(hdc, blueBrush);
        Rectangle(hdc, goal.left, goal.top, goal.right, goal.bottom);

        // 히트박스 그리기 (배틀이 끝나지 않은 적만 그리기)
        HBRUSH pinkBrush = CreateSolidBrush(RGB(255, 200, 200));
        SelectObject(hdc, pinkBrush);
        if (!enemy1Dead) Rectangle(hdc, hitArea.left, hitArea.top, hitArea.right, hitArea.bottom);
        if (!enemy2Dead) Rectangle(hdc, hitArea2.left, hitArea2.top, hitArea2.right, hitArea2.bottom);

        // 브러시 복구 및 삭제
        SelectObject(hdc, oldBrush);
        DeleteObject(greenBrush);
        DeleteObject(blueBrush);
        DeleteObject(pinkBrush);

        // 플레이어 및 적 객체 그리기
        Ellipse(hdc, player.left, player.top, player.right, player.bottom);
        Ellipse(hdc, enemy.left, enemy.top, enemy.right, enemy.bottom);
        Ellipse(hdc, enemy2.left, enemy2.top, enemy2.right, enemy2.bottom);

        // ================= [여기까지 그림 그리기] =================

        // 3. ★중요★ 가상 도화지(hdc)의 그림을 실제 화면(realHdc)으로 복사!
        BitBlt(realHdc, 0, 0, 1650, 920, hdc, 0, 0, SRCCOPY);

        // 4. 가상 도화지 정리
        SelectObject(hdc, oldBit);
        DeleteObject(memBit);
        DeleteDC(hdc);

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        isGameEnd = true;
        KillTimer(hWnd, 1);
        KillTimer(hWnd, 2); // ★ 2번 타이머도 종료 시 해제
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}