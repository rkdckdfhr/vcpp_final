// final_test.cpp : 애플리케이션에 대한 진입점을 정의합니다.
//

#include "framework.h"
#include "final_test.h"

#define MAX_LOADSTRING 100

#include "Function.h"
#include "MoveThread.h"
#include <time.h>
#include <stdlib.h>

#define HIT_SIZE                        400             /// 상대 객체와 마주치게 하는 히트박스 사이즈


// 전역 변수:
HINSTANCE hInst;                                // 현재 인스턴스입니다.
WCHAR szTitle[MAX_LOADSTRING];                  // 제목 표시줄 텍스트입니다.
WCHAR szWindowClass[MAX_LOADSTRING];            // 기본 창 클래스 이름입니다.

// 이 코드 모듈에 포함된 함수의 선언을 전달합니다:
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

    // TODO: 여기에 코드를 입력합니다.

    // 전역 문자열을 초기화합니다.
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_FINALTEST, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 애플리케이션 초기화를 수행합니다:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_FINALTEST));

    MSG msg;

    // 기본 메시지 루프입니다:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  함수: MyRegisterClass()
//
//  용도: 창 클래스를 등록합니다.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_FINALTEST));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_FINALTEST);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   함수: InitInstance(HINSTANCE, int)
//
//   용도: 인스턴스 핸들을 저장하고 주 창을 만듭니다.
//
//   주석:
//
//        이 함수를 통해 인스턴스 핸들을 전역 변수에 저장하고
//        주 프로그램 창을 만든 다음 표시합니다.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 인스턴스 핸들을 전역 변수에 저장합니다.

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

//
//  함수: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  용도: 주 창의 메시지를 처리합니다.
//
//  WM_COMMAND  - 애플리케이션 메뉴를 처리합니다.
//  WM_PAINT    - 주 창을 그립니다.
//  WM_DESTROY  - 종료 메시지를 게시하고 반환합니다.
//
// 





/// 움직이거나 이벤트가 발생하는 객체들 생성 ex ) 캐릭터, 풀숲 등

RECT player;                /// 게임을 플레이하는 자신 객체
int playerLife = 3;         /// 목숨 3개로 시작

RECT keys[KEY_COUNT];       /// 열쇠 3개
bool keyCollected[KEY_COUNT] = { false, };
int collectedCount = 0;


RECT enemy;                 /// 게임에 나오는 상대에 대한 객체
RECT enemy2;

RECT hitArea;               /// 상대의 시야 범위 ( 마주치면 배틀 )에 대한 객체
RECT hitArea2;         

int hitDir;                 /// 시야 방향 0 : 상, 1 : 우, 2 : 하, 3 : 좌
int hitDir2;                

RECT gameScreen;            /// 실제 게임이 이루어지는 화면

RECT hideSpots[HIDE_COUNT]; /// 은신처 3개
RECT walls[WALL_COUNT];     /// 벽 4개

RECT goal;                  /// 탈출구
RECT statUi;                /// 캐릭터 정보가 나올 UI 화면


bool isGameOver = false;    /// 게임오버 플래그 변수
int randNum = 0;            /// 0: 상, 1: 우, 2: 하, 3: 좌


TINFO tInfo;                /// 스레드에 넘길 정보 구조체s

int gameTime = 40;          /// 제한시간 40초 안에 클리어


HBRUSH goalBrush = CreateSolidBrush(RGB(200, 200, 200));    /// 기본 탈출구 : 회색, 열쇠 3개 모을 시 색을 바꿔주기 위해 전역변수로 선언

/// hitDir = 현재 객체가 바라보는 방향이기 때문에 이전 좌표와 비교했을때
/// 거짓 ( 바라보는 방향이 다름 )이 나올 때까지 반복문을 작성.
int prevHitDir;             /// 이전 방향 저장용 변수
int prevHitDir2;


LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {

        /// 1 = 적1 (왼쪽) 2 = 적2 (오른쪽) 1.2초마다 히트박스 재생성
    case WM_TIMER:
    {
        if (1 == wParam && !isGameOver)
        {
            hitDir = rand() % 3 + 1;

            while (prevHitDir == hitDir)
            {
                hitDir = rand() % 3 + 1;
            }

            prevHitDir = hitDir;            /// 이전 방향 저장

            switch (hitDir)
            {
            case 1: /// 우
                hitArea = { enemy.right, enemy.top, enemy.right + HIT_SIZE, enemy.bottom };
                break;
            case 2: /// 하
                hitArea = { enemy.left, enemy.bottom, enemy.right, enemy.bottom + HIT_SIZE };
                break;
            case 3: /// 좌
                hitArea = { enemy.left - HIT_SIZE, enemy.top, enemy.left, enemy.bottom };
                break;
            }

            CutHitBox(&enemy, &hitArea, hitDir, walls);
            /// 히트박스 재생성
            InvalidateRect(hWnd, nullptr, FALSE);
        }

        else if (2 == wParam && !isGameOver)
        {
            hitDir2= rand() % 4;

            while (prevHitDir2 == hitDir2)
            {
                hitDir2 = rand() % 4;
            }

            prevHitDir2 = hitDir2;            /// 이전 방향 저장


            /// 히트박스 재생성
            InvalidateRect(hWnd, nullptr, FALSE);
        }

        else if (3 == wParam && !isGameOver)
        {
            PlayerMove(&player, walls);
            if (GetActiveWindow() == hWnd)
            {
                CheckHitGame(hWnd, &player, &playerLife,
                    &hitArea, &hitArea2,
                    keys, keyCollected, &collectedCount,
                    hideSpots, &goal, &isGameOver);
            }
            InvalidateRect(hWnd, nullptr, FALSE);
        }
        else if (4 == wParam && !isGameOver)
        {
            gameTime--;
            InvalidateRect(hWnd, nullptr, FALSE);
            if (gameTime <= 0)
            {
                isGameOver = true;
                MessageBox(hWnd, L"제한 시간이 초과 되었습니다.", L"게임 오버", MB_OK);
            }
        }
    }
        break;

    case WM_CREATE:
    {
        statUi.left = 0;
        statUi.top = 0;
        statUi.right = statUi.left + 2000;
        statUi.bottom = statUi.top + SCREEN_UI;

        player = CreateRect(player, 30, 700, 1);
        enemy = CreateRect(enemy, 250, 170, 1);
        enemy2 = CreateRect(enemy2, 1180, 680, 1);

        // 열쇠 3개 위치 배치
        keys[0] = CreateRect(keys[0], 430, 320, 3);
        keys[1] = CreateRect(keys[1], 1460, 430, 3);
        keys[2] = CreateRect(keys[2], 1280, 770, 3);

        /// 은신처 3개 위치 배치 (경비원 시야 근처에 전략적 배치)
        //hideSpots[0] = CreateRect(hideSpots[0], 345, 520, 2);
        //hideSpots[1] = CreateRect(hideSpots[1], 760, 280, 2);
        hideSpots[2] = CreateRect(hideSpots[2], 1045, 480, 2);


        walls[0] = { 150, 420, 480, 460 };      /// 왼쪽 가로 벽
        walls[1] = { 560, 150, 600, 520 };      /// 중앙 세로 벽
        walls[2] = { 880, 380, 920, 850 };      /// 오른쪽 세로 벽
        walls[3] = { 1150, 330, 1650, 370 };    /// 탈출구 앞 가로 벽


        /// 탈출구 (오른쪽 상단)
        goal = { 1480, 180, 1580, 280 };
            
        hitArea = { enemy.left, enemy.bottom, enemy.right, enemy.bottom + HIT_SIZE };
        hitArea2 = { enemy2.left, enemy2.top - HIT_SIZE, enemy2.right, enemy2.top };

        

        /// 1초마다 WM_TIMER 호출 ( 히트박스 회전 )
        SetTimer(hWnd, 1, 1000, nullptr);
        SetTimer(hWnd, 2, 1000, nullptr);

        /// 0.015초마다 플레이어 객체 이동
        SetTimer(hWnd, 3, 15, nullptr);

        /// 제한시간 감소
        SetTimer(hWnd, 4, 1000, nullptr);

        
        /// 스레드에서 사용할 정보들을 넘김 ( 매게변수가 하나기 때문에 구조체 선언 후 넘김 )

        tInfo.hWnd = hWnd;
        tInfo.pEnemy = &enemy2;
        tInfo.pHitBox = &hitArea2;
        tInfo.pDir = &hitDir2;
        tInfo.pWalls = walls;
        tInfo.pIsGameEnd = &isGameOver;
        
        HANDLE hThread = CreateThread(nullptr, 0, MoveThread, (LPVOID)&tInfo, 0, nullptr);

        srand(time(NULL));

    }
        break;


    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 메뉴 선택을 구문 분석합니다:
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
        HDC realHdc = BeginPaint(hWnd, &ps);

        /// 더블 버퍼링 제작
        /// 화면 깜빡거림이 심하여 사용
        HDC hdc = CreateCompatibleDC(realHdc);
        HBITMAP memBit = CreateCompatibleBitmap(realHdc, 1650, 920);
        HBITMAP oldBit = (HBITMAP)SelectObject(hdc, memBit);
        PatBlt(hdc, 0, 0, 1650, 920, WHITENESS);

        /// 2. 은신처 그리기 (초록색)
        HBRUSH greenBrush = CreateSolidBrush(RGB(140, 230, 140));
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, greenBrush);
        for (int i = 0; i < HIDE_COUNT; i++)
        {
            Rectangle(hdc, hideSpots[i].left, hideSpots[i].top, hideSpots[i].right, hideSpots[i].bottom);
        }
        DeleteObject(greenBrush);


        /// 기본 회색


        /// 3. 탈출구 그리기 (열쇠 다 모으면 파란색, 아니면 회색)
        if (collectedCount >= KEY_COUNT)
        {
            goalBrush = CreateSolidBrush(RGB(80, 150, 255));
        }
        else
        {
            goalBrush = CreateSolidBrush(RGB(200, 200, 200));
        }

        SelectObject(hdc, goalBrush);
        Rectangle(hdc, goal.left, goal.top, goal.right, goal.bottom);
        DeleteObject(goalBrush);


        /// 4. 열쇠 그리기 (노란색, 아직 안 먹은 것만)
        HBRUSH yellowBrush = CreateSolidBrush(RGB(255, 220, 50));
        SelectObject(hdc, yellowBrush);
        for (int i = 0; i < KEY_COUNT; i++)
        {
            if (!keyCollected[i])
            {
                Rectangle(hdc, keys[i].left, keys[i].top, keys[i].right, keys[i].bottom);
            }
        }
        DeleteObject(yellowBrush);


        /// 5. 경비원 손전등 시야(히트박스) 그리기 (연분홍색)
        HBRUSH lightBrush = CreateSolidBrush(RGB(255, 210, 210));
        SelectObject(hdc, lightBrush);
        Rectangle(hdc, hitArea.left, hitArea.top, hitArea.right, hitArea.bottom);
        Rectangle(hdc, hitArea2.left, hitArea2.top, hitArea2.right, hitArea2.bottom);
        DeleteObject(lightBrush);


        /// 6. 플레이어(하늘색 원) & 경비원(빨간색 원) 그리기
        HBRUSH playerBrush = CreateSolidBrush(RGB(100, 200, 255));
        SelectObject(hdc, playerBrush);
        Ellipse(hdc, player.left, player.top, player.right, player.bottom);
        DeleteObject(playerBrush);


        HBRUSH enemyBrush = CreateSolidBrush(RGB(230, 70, 70));
        SelectObject(hdc, enemyBrush);
        Ellipse(hdc, enemy.left, enemy.top, enemy.right, enemy.bottom);
        Ellipse(hdc, enemy2.left, enemy2.top, enemy2.right, enemy2.bottom);
        DeleteObject(enemyBrush);


        /// 7. 벽 생성
        HBRUSH wallBrush = CreateSolidBrush(RGB(70, 70, 80));
        SelectObject(hdc, wallBrush);
        for (int i = 0; i < WALL_COUNT; i++)
        {
            Rectangle(hdc, walls[i].left, walls[i].top, walls[i].right, walls[i].bottom);
        }
        DeleteObject(wallBrush); // (SelectObject(hdc, oldBrush) 복구 후 해제)

        /// 1. 상단 상태 UI
        HBRUSH uiBrush = CreateSolidBrush(RGB(255, 255, 255));
        SelectObject(hdc, uiBrush);
        Rectangle(hdc, statUi.left, statUi.top, statUi.right, statUi.bottom);
        WCHAR uiText[128];
        wsprintf(uiText, L"남은 목숨 : %d / 3   |   수집한 열쇠 : %d / %d   |   초록색 수풀에 숨으면 시야에 안 들킵니다!",
            playerLife, collectedCount, KEY_COUNT);
        TextOut(hdc, 30, 40, uiText, lstrlen(uiText));
        DeleteObject(uiBrush);

        WCHAR timeText[128];
        wsprintf(timeText, L"제한 시간 : %d초 남았습니다.", gameTime);
        TextOut(hdc, 30, 70, timeText, lstrlen(timeText));
        
        /// 40초 기준으로 제작 기본 민트색
        /// 남은 시간이 10~20초면 주황색
        /// 1~10초면 빨간색으로 변경되게 변수 선언 후 조건문으로 색 지정 ( InvalidateRect가 매초 불리기 때문에 가능 )
        COLORREF barColor = RGB(45, 190, 150);
        if (gameTime <= 20 && gameTime > 10)
        {
            barColor = RGB(255, 150, 40);
        }
        else if (gameTime <= 10)
        {
            barColor = RGB(230, 60, 60);
        }
        HBRUSH timeBar = CreateSolidBrush(barColor);
        SelectObject(hdc, timeBar);
        Rectangle(hdc, 30, 95, 30 + (gameTime * 10), 120);
        DeleteObject(timeBar);

        /// 브러시 정리
        SelectObject(hdc, oldBrush);

        /// 실제 화면으로 복사
        BitBlt(realHdc, 0, 0, 1650, 920, hdc, 0, 0, SRCCOPY);
        SelectObject(hdc, oldBit);
        DeleteObject(memBit);
        DeleteDC(hdc);

        EndPaint(hWnd, &ps);
    }
    break;


    case WM_DESTROY:
    {
        isGameOver = TRUE;

        KillTimer(hWnd, 1);
        KillTimer(hWnd, 2);
        KillTimer(hWnd, 3);
        KillTimer(hWnd, 4);

        PostQuitMessage(0);
    }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// 정보 대화 상자의 메시지 처리기입니다.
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
