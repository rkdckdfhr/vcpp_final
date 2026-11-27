#pragma once
#include <windows.h>

#define OBJECT_CHAR     80
#define OBJECT_TRAP     60
#define OBJECT_ITEM     60
#define SCREEN_UI       120
#define HIT_SIZE        250
#define GRASS_COUNT     5

struct Player {
    RECT rect;
    int hp;
    int maxHp;
    bool inGrass; // 풀숲 중복 판정 방지 플래그
};

struct Enemy {
    RECT rect;
    RECT hitArea;
    int dir;          // 0: 상, 1: 우, 2: 하, 3: 좌
    bool isDefeated;  // 배틀 종료 여부 (true면 정지 및 시야 제거)
    int startX;       // 좌우 왕복 기준 X좌표
    int moveRange;    // 왕복 거리
    int moveDir;      // 1: 우측, -1: 좌측
};

struct GameState {
    Player player;
    Enemy enemy1;     // WM_TIMER 회전형 적
    Enemy enemy2;     // Thread 좌우 왕복형 적
    RECT grass[GRASS_COUNT];
    RECT goal;
    bool isGameOver;
};