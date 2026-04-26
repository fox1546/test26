// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"

#define MAX_LOADSTRING 100
#define GAME_TIMER_ID 1
#define GAME_TICK_INTERVAL 30

// 游戏状态枚举
enum GameState {
    GAME_NOT_STARTED,
    GAME_PLAYING,
    GAME_OVER
};

// 角色结构体
struct StickFigure {
    int x, y;           // 位置
    int width, height;  // 尺寸
    int health;         // 生命值
    COLORREF color;     // 颜色
    int facing;         // 朝向: 1=右, -1=左
    bool isAttacking;   // 是否在攻击
    int attackType;     // 攻击类型: 0=无, 1=拳, 2=脚
    int attackFrame;    // 攻击动画帧
    int moveSpeed;      // 移动速度
    bool isJumping;     // 是否在跳跃
    int jumpVelocity;   // 跳跃速度
    int groundY;        // 地面Y坐标
    int hitCooldown;    // 受击冷却
};

// 全局变量:
HINSTANCE hInst;                                // 当前实例
WCHAR szTitle[MAX_LOADSTRING];                  // 标题栏文本
WCHAR szWindowClass[MAX_LOADSTRING];            // 主窗口类名

// 游戏相关全局变量
GameState g_gameState = GAME_NOT_STARTED;
StickFigure g_player;
StickFigure g_enemy;
bool g_keyState[256] = { false };  // 键盘状态
int g_windowWidth = 800;
int g_windowHeight = 600;
int g_groundHeight = 100;

// AI相关变量
int g_aiThinkTimer = 0;
int g_aiAction = 0;          // 0=无, 1=左, 2=右, 3=拳, 4=脚, 5=跳
int g_aiActionDuration = 0;

// 此代码模块中包含的函数的前向声明:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

// 游戏相关函数声明
void InitGame(HWND hWnd);
void UpdateGame(HWND hWnd);
void DrawStickFigure(HDC hdc, StickFigure* fig);
void DrawGameUI(HDC hdc);
bool CheckCollision(StickFigure* attacker, StickFigure* defender);
void UpdateAI();
void EndGame(HWND hWnd, bool playerWon);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: 在此处放置代码。

    // 初始化全局字符串
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 执行应用程序初始化:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    // 主消息循环:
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
//  函数: MyRegisterClass()
//
//  目标: 注册窗口类。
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
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   函数: InitInstance(HINSTANCE, int)
//
//   目标: 保存实例句柄并创建主窗口
//
//   注释:
//
//        在此函数中，我们在全局变量中保存实例句柄并
//        创建和显示主程序窗口。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 将实例句柄存储在全局变量中

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, g_windowWidth, g_windowHeight, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

// 初始化游戏
void InitGame(HWND hWnd)
{
    g_gameState = GAME_PLAYING;

    // 获取窗口尺寸
    RECT rect;
    GetClientRect(hWnd, &rect);
    g_windowWidth = rect.right - rect.left;
    g_windowHeight = rect.bottom - rect.top;

    // 初始化玩家（蓝色）
    g_player.x = 200;
    g_player.y = g_windowHeight - g_groundHeight - 100;
    g_player.width = 40;
    g_player.height = 100;
    g_player.health = 100;
    g_player.color = RGB(0, 100, 255);
    g_player.facing = 1;
    g_player.isAttacking = false;
    g_player.attackType = 0;
    g_player.attackFrame = 0;
    g_player.moveSpeed = 5;
    g_player.isJumping = false;
    g_player.jumpVelocity = 0;
    g_player.groundY = g_windowHeight - g_groundHeight - 100;
    g_player.hitCooldown = 0;

    // 初始化敌人（红色）
    g_enemy.x = g_windowWidth - 250;
    g_enemy.y = g_windowHeight - g_groundHeight - 100;
    g_enemy.width = 40;
    g_enemy.height = 100;
    g_enemy.health = 100;
    g_enemy.color = RGB(255, 50, 50);
    g_enemy.facing = -1;
    g_enemy.isAttacking = false;
    g_enemy.attackType = 0;
    g_enemy.attackFrame = 0;
    g_enemy.moveSpeed = 4;
    g_enemy.isJumping = false;
    g_enemy.jumpVelocity = 0;
    g_enemy.groundY = g_windowHeight - g_groundHeight - 100;
    g_enemy.hitCooldown = 0;

    // 重置AI状态
    g_aiThinkTimer = 0;
    g_aiAction = 0;
    g_aiActionDuration = 0;

    // 设置定时器
    SetTimer(hWnd, GAME_TIMER_ID, GAME_TICK_INTERVAL, nullptr);

    // 重绘
    InvalidateRect(hWnd, nullptr, TRUE);
}

// 更新游戏状态
void UpdateGame(HWND hWnd)
{
    if (g_gameState != GAME_PLAYING) return;

    // 更新玩家位置
    // 左右移动
    if (g_keyState['A'] || g_keyState['a']) {
        g_player.x -= g_player.moveSpeed;
        g_player.facing = -1;
    }
    if (g_keyState['D'] || g_keyState['d']) {
        g_player.x += g_player.moveSpeed;
        g_player.facing = 1;
    }

    // 跳跃
    if ((g_keyState['W'] || g_keyState['w']) && !g_player.isJumping) {
        g_player.isJumping = true;
        g_player.jumpVelocity = -15;
    }

    // 应用重力
    if (g_player.isJumping) {
        g_player.y += g_player.jumpVelocity;
        g_player.jumpVelocity += 1;  // 重力加速度

        if (g_player.y >= g_player.groundY) {
            g_player.y = g_player.groundY;
            g_player.isJumping = false;
            g_player.jumpVelocity = 0;
        }
    }

    // 攻击（J=拳, K=脚）
    if ((g_keyState['J'] || g_keyState['j']) && !g_player.isAttacking) {
        g_player.isAttacking = true;
        g_player.attackType = 1;
        g_player.attackFrame = 0;
    }
    if ((g_keyState['K'] || g_keyState['k']) && !g_player.isAttacking) {
        g_player.isAttacking = true;
        g_player.attackType = 2;
        g_player.attackFrame = 0;
    }

    // 更新玩家攻击动画
    if (g_player.isAttacking) {
        g_player.attackFrame++;
        if (g_player.attackFrame > 15) {
            g_player.isAttacking = false;
            g_player.attackType = 0;
            g_player.attackFrame = 0;
        }
    }

    // 更新AI
    UpdateAI();

    // 应用AI动作
    // 左右移动
    if (g_aiAction == 1) {  // 左
        g_enemy.x -= g_enemy.moveSpeed;
        g_enemy.facing = -1;
    }
    if (g_aiAction == 2) {  // 右
        g_enemy.x += g_enemy.moveSpeed;
        g_enemy.facing = 1;
    }

    // 跳跃
    if (g_aiAction == 5 && !g_enemy.isJumping) {
        g_enemy.isJumping = true;
        g_enemy.jumpVelocity = -15;
    }

    // 应用重力给敌人
    if (g_enemy.isJumping) {
        g_enemy.y += g_enemy.jumpVelocity;
        g_enemy.jumpVelocity += 1;

        if (g_enemy.y >= g_enemy.groundY) {
            g_enemy.y = g_enemy.groundY;
            g_enemy.isJumping = false;
            g_enemy.jumpVelocity = 0;
        }
    }

    // AI攻击
    if (g_aiAction == 3 && !g_enemy.isAttacking) {  // 拳
        g_enemy.isAttacking = true;
        g_enemy.attackType = 1;
        g_enemy.attackFrame = 0;
    }
    if (g_aiAction == 4 && !g_enemy.isAttacking) {  // 脚
        g_enemy.isAttacking = true;
        g_enemy.attackType = 2;
        g_enemy.attackFrame = 0;
    }

    // 更新敌人攻击动画
    if (g_enemy.isAttacking) {
        g_enemy.attackFrame++;
        if (g_enemy.attackFrame > 15) {
            g_enemy.isAttacking = false;
            g_enemy.attackType = 0;
            g_enemy.attackFrame = 0;
        }
    }

    // 边界限制
    if (g_player.x < 0) g_player.x = 0;
    if (g_player.x > g_windowWidth - g_player.width) g_player.x = g_windowWidth - g_player.width;
    if (g_enemy.x < 0) g_enemy.x = 0;
    if (g_enemy.x > g_windowWidth - g_enemy.width) g_enemy.x = g_windowWidth - g_enemy.width;

    // 更新朝向（根据相对位置）
    if (g_player.x < g_enemy.x) {
        // 如果玩家没在移动，根据敌人位置调整朝向
        if (!(g_keyState['A'] || g_keyState['a'] || g_keyState['D'] || g_keyState['d'])) {
            g_player.facing = 1;
        }
        if (g_aiAction != 1 && g_aiAction != 2) {
            g_enemy.facing = -1;
        }
    } else {
        if (!(g_keyState['A'] || g_keyState['a'] || g_keyState['D'] || g_keyState['d'])) {
            g_player.facing = -1;
        }
        if (g_aiAction != 1 && g_aiAction != 2) {
            g_enemy.facing = 1;
        }
    }

    // 更新受击冷却
    if (g_player.hitCooldown > 0) g_player.hitCooldown--;
    if (g_enemy.hitCooldown > 0) g_enemy.hitCooldown--;

    // 碰撞检测 - 玩家攻击敌人
    if (g_player.isAttacking && g_player.attackFrame >= 5 && g_player.attackFrame <= 10 && g_enemy.hitCooldown == 0) {
        if (CheckCollision(&g_player, &g_enemy)) {
            g_enemy.health -= (g_player.attackType == 1) ? 8 : 12;
            g_enemy.hitCooldown = 20;
            if (g_enemy.health <= 0) {
                g_enemy.health = 0;
                EndGame(hWnd, true);
            }
        }
    }

    // 碰撞检测 - 敌人攻击玩家
    if (g_enemy.isAttacking && g_enemy.attackFrame >= 5 && g_enemy.attackFrame <= 10 && g_player.hitCooldown == 0) {
        if (CheckCollision(&g_enemy, &g_player)) {
            g_player.health -= (g_enemy.attackType == 1) ? 8 : 12;
            g_player.hitCooldown = 20;
            if (g_player.health <= 0) {
                g_player.health = 0;
                EndGame(hWnd, false);
            }
        }
    }

    // 重绘
    InvalidateRect(hWnd, nullptr, TRUE);
}

// AI逻辑
void UpdateAI()
{
    g_aiThinkTimer++;
    g_aiActionDuration--;

    if (g_aiActionDuration <= 0) {
        // 计算与玩家的距离
        int distance = abs(g_enemy.x - g_player.x);
        g_aiAction = 0;  // 默认无动作

        // 简单AI逻辑
        if (distance > 150) {
            // 距离太远，向玩家移动
            if (g_enemy.x > g_player.x) {
                g_aiAction = 1;  // 左
            } else {
                g_aiAction = 2;  // 右
            }
            g_aiActionDuration = 10;
        } else if (distance < 60) {
            // 距离太近，后退
            if (g_enemy.x > g_player.x) {
                g_aiAction = 2;  // 右
            } else {
                g_aiAction = 1;  // 左
            }
            g_aiActionDuration = 5;
        } else {
            // 距离适中，随机攻击或跳跃
            int randAction = rand() % 100;
            if (randAction < 35) {
                g_aiAction = 3;  // 拳
                g_aiActionDuration = 20;
            } else if (randAction < 55) {
                g_aiAction = 4;  // 脚
                g_aiActionDuration = 20;
            } else if (randAction < 70) {
                g_aiAction = 5;  // 跳
                g_aiActionDuration = 15;
            } else {
                // 随机左右移动
                if (g_enemy.x > g_player.x) {
                    g_aiAction = (rand() % 2 == 0) ? 1 : 2;
                } else {
                    g_aiAction = (rand() % 2 == 0) ? 2 : 1;
                }
                g_aiActionDuration = 8;
            }
        }
    }
}

// 碰撞检测
bool CheckCollision(StickFigure* attacker, StickFigure* defender)
{
    // 检查朝向是否正确（必须面对对方才能击中）
    bool facingCorrect = false;
    if (attacker->facing == 1 && attacker->x < defender->x) {
        facingCorrect = true;
    }
    if (attacker->facing == -1 && attacker->x > defender->x) {
        facingCorrect = true;
    }

    if (!facingCorrect) return false;

    // 计算攻击范围
    int attackReach = (attacker->attackType == 1) ? 60 : 80;  // 拳60，脚80
    int attackX1, attackX2;

    if (attacker->facing == 1) {
        attackX1 = attacker->x + attacker->width;
        attackX2 = attackX1 + attackReach;
    } else {
        attackX2 = attacker->x;
        attackX1 = attackX2 - attackReach;
    }

    // 垂直范围
    int attackY1 = attacker->y;
    int attackY2 = attacker->y + attacker->height;

    // 检查是否与防御者重叠
    int defX1 = defender->x;
    int defX2 = defender->x + defender->width;
    int defY1 = defender->y;
    int defY2 = defender->y + defender->height;

    // 水平重叠
    bool horizontalOverlap = (attackX1 <= defX2 && attackX2 >= defX1);
    // 垂直重叠
    bool verticalOverlap = (attackY1 <= defY2 && attackY2 >= defY1);

    return horizontalOverlap && verticalOverlap;
}

// 游戏结束
void EndGame(HWND hWnd, bool playerWon)
{
    g_gameState = GAME_OVER;
    KillTimer(hWnd, GAME_TIMER_ID);

    if (playerWon) {
        MessageBox(hWnd, L"恭喜你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBox(hWnd, L"你输了，再接再厉！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
    }
}

// 绘制火柴人
void DrawStickFigure(HDC hdc, StickFigure* fig)
{
    HPEN hPen = CreatePen(PS_SOLID, 3, fig->color);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    int centerX = fig->x + fig->width / 2;
    int headY = fig->y;
    int headRadius = 15;

    // 头
    Ellipse(hdc, centerX - headRadius, headY, centerX + headRadius, headY + headRadius * 2);

    // 身体
    int bodyTop = headY + headRadius * 2;
    int bodyBottom = bodyTop + 35;
    MoveToEx(hdc, centerX, bodyTop, nullptr);
    LineTo(hdc, centerX, bodyBottom);

    // 手臂
    int armY = bodyTop + 10;
    int armLength = 30;

    if (fig->isAttacking && fig->attackType == 1) {
        // 出拳动画
        int punchExtend = min(fig->attackFrame, 8);
        if (fig->facing == 1) {
            MoveToEx(hdc, centerX, armY, nullptr);
            LineTo(hdc, centerX + 15 + punchExtend * 5, armY - 10);
            MoveToEx(hdc, centerX, armY, nullptr);
            LineTo(hdc, centerX - 15, armY + 10);
        } else {
            MoveToEx(hdc, centerX, armY, nullptr);
            LineTo(hdc, centerX - 15 - punchExtend * 5, armY - 10);
            MoveToEx(hdc, centerX, armY, nullptr);
            LineTo(hdc, centerX + 15, armY + 10);
        }
    } else {
        // 正常站立
        MoveToEx(hdc, centerX, armY, nullptr);
        LineTo(hdc, centerX - armLength, armY + 20);
        MoveToEx(hdc, centerX, armY, nullptr);
        LineTo(hdc, centerX + armLength, armY + 20);
    }

    // 腿
    int legY = bodyBottom;
    int legLength = 40;

    if (fig->isAttacking && fig->attackType == 2) {
        // 踢腿动画
        int kickExtend = min(fig->attackFrame, 8);
        if (fig->facing == 1) {
            MoveToEx(hdc, centerX, legY, nullptr);
            LineTo(hdc, centerX + 20 + kickExtend * 6, legY + 15);
            MoveToEx(hdc, centerX, legY, nullptr);
            LineTo(hdc, centerX - 10, legY + legLength);
        } else {
            MoveToEx(hdc, centerX, legY, nullptr);
            LineTo(hdc, centerX - 20 - kickExtend * 6, legY + 15);
            MoveToEx(hdc, centerX, legY, nullptr);
            LineTo(hdc, centerX + 10, legY + legLength);
        }
    } else if (fig->isJumping) {
        // 跳跃姿势
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX - 20, legY + 20);
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX + 20, legY + 20);
    } else {
        // 正常站立
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX - 15, legY + legLength);
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX + 15, legY + legLength);
    }

    // 受击闪烁效果
    if (fig->hitCooldown > 0 && (fig->hitCooldown / 3) % 2 == 0) {
        HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 0));
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
        SetBkMode(hdc, TRANSPARENT);

        // 简单闪烁效果
        HPEN hFlashPen = CreatePen(PS_SOLID, 5, RGB(255, 255, 0));
        SelectObject(hdc, hFlashPen);
        Ellipse(hdc, centerX - headRadius, headY, centerX + headRadius, headY + headRadius * 2);

        DeleteObject(hFlashPen);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hBrush);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

// 绘制游戏UI
void DrawGameUI(HDC hdc)
{
    // 绘制地面
    HPEN hGroundPen = CreatePen(PS_SOLID, 2, RGB(100, 100, 100));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGroundPen);
    HBRUSH hGroundBrush = CreateSolidBrush(RGB(150, 150, 150));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hGroundBrush);

    Rectangle(hdc, 0, g_windowHeight - g_groundHeight, g_windowWidth, g_windowHeight);

    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hGroundPen);
    DeleteObject(hGroundBrush);

    // 绘制生命值条
    // 玩家生命值（蓝色）
    int barX = 50;
    int barY = 30;
    int barWidth = 200;
    int barHeight = 25;

    // 背景
    HBRUSH hBgBrush = CreateSolidBrush(RGB(80, 80, 80));
    hOldBrush = (HBRUSH)SelectObject(hdc, hBgBrush);
    Rectangle(hdc, barX, barY, barX + barWidth, barY + barHeight);

    // 生命值
    int playerHealthWidth = (int)((g_player.health / 100.0) * barWidth);
    HBRUSH hPlayerBrush = CreateSolidBrush(RGB(0, 150, 255));
    SelectObject(hdc, hPlayerBrush);
    Rectangle(hdc, barX, barY, barX + playerHealthWidth, barY + barHeight);

    // 文字
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    WCHAR playerText[50];
    swprintf_s(playerText, L"玩家: %d/100", g_player.health);
    TextOut(hdc, barX + 5, barY + 3, playerText, (int)wcslen(playerText));

    SelectObject(hdc, hBgBrush);

    // 敌人生命值（红色）
    barX = g_windowWidth - 250;

    Rectangle(hdc, barX, barY, barX + barWidth, barY + barHeight);

    int enemyHealthWidth = (int)((g_enemy.health / 100.0) * barWidth);
    HBRUSH hEnemyBrush = CreateSolidBrush(RGB(255, 80, 80));
    SelectObject(hdc, hEnemyBrush);
    Rectangle(hdc, barX, barY, barX + enemyHealthWidth, barY + barHeight);

    WCHAR enemyText[50];
    swprintf_s(enemyText, L"敌人: %d/100", g_enemy.health);
    TextOut(hdc, barX + 5, barY + 3, enemyText, (int)wcslen(enemyText));

    SelectObject(hdc, hOldBrush);
    DeleteObject(hBgBrush);
    DeleteObject(hPlayerBrush);
    DeleteObject(hEnemyBrush);

    // 操作提示
    SetTextColor(hdc, RGB(100, 100, 100));
    WCHAR hintText[] = L"WASD: 移动/跳跃 | J: 拳 | K: 脚";
    TextOut(hdc, g_windowWidth / 2 - 150, g_windowHeight - 40, hintText, (int)wcslen(hintText));
}

//
//  函数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目标: 处理主窗口的消息。
//
//  WM_COMMAND  - 处理应用程序菜单
//  WM_PAINT    - 绘制主窗口
//  WM_DESTROY  - 发送退出消息并返回
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 分析菜单选择:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_GAME_START:
                InitGame(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_KEYDOWN:
        {
            g_keyState[(BYTE)wParam] = true;
            return 0;
        }
        break;
    case WM_KEYUP:
        {
            g_keyState[(BYTE)wParam] = false;
            return 0;
        }
        break;
    case WM_TIMER:
        {
            if (wParam == GAME_TIMER_ID) {
                UpdateGame(hWnd);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            // 填充背景
            RECT rect;
            GetClientRect(hWnd, &rect);
            g_windowWidth = rect.right - rect.left;
            g_windowHeight = rect.bottom - rect.top;

            HBRUSH hBgBrush = CreateSolidBrush(RGB(240, 240, 240));
            FillRect(hdc, &rect, hBgBrush);
            DeleteObject(hBgBrush);

            if (g_gameState == GAME_PLAYING || g_gameState == GAME_OVER) {
                // 绘制地面
                DrawGameUI(hdc);

                // 绘制角色
                DrawStickFigure(hdc, &g_player);
                DrawStickFigure(hdc, &g_enemy);
            } else {
                // 游戏未开始，显示提示
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(80, 80, 80));

                WCHAR title[] = L"火柴人大乱斗";
                WCHAR hint[] = L"点击菜单 [游戏] -> [开始] 开始游戏";
                WCHAR controls[] = L"WASD: 移动/跳跃 | J: 拳 | K: 脚";

                // 居中显示
                int centerX = g_windowWidth / 2;
                int centerY = g_windowHeight / 2;

                // 标题
                HFONT hTitleFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
                HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);

                SIZE titleSize;
                GetTextExtentPoint32(hdc, title, (int)wcslen(title), &titleSize);
                TextOut(hdc, centerX - titleSize.cx / 2, centerY - 80, title, (int)wcslen(title));

                SelectObject(hdc, hOldFont);
                DeleteObject(hTitleFont);

                // 提示文字
                SetTextColor(hdc, RGB(120, 120, 120));
                SIZE hintSize;
                GetTextExtentPoint32(hdc, hint, (int)wcslen(hint), &hintSize);
                TextOut(hdc, centerX - hintSize.cx / 2, centerY, hint, (int)wcslen(hint));

                SIZE controlsSize;
                GetTextExtentPoint32(hdc, controls, (int)wcslen(controls), &controlsSize);
                TextOut(hdc, centerX - controlsSize.cx / 2, centerY + 40, controls, (int)wcslen(controls));
            }

            EndPaint(hWnd, &ps);
        }
        break;
    case WM_SIZE:
        {
            g_windowWidth = LOWORD(lParam);
            g_windowHeight = HIWORD(lParam);

            // 更新地面位置
            if (g_gameState == GAME_PLAYING) {
                g_player.groundY = g_windowHeight - g_groundHeight - 100;
                g_enemy.groundY = g_windowHeight - g_groundHeight - 100;

                // 如果不在跳跃，更新Y位置
                if (!g_player.isJumping) {
                    g_player.y = g_player.groundY;
                }
                if (!g_enemy.isJumping) {
                    g_enemy.y = g_enemy.groundY;
                }
            }
        }
        break;
    case WM_DESTROY:
        KillTimer(hWnd, GAME_TIMER_ID);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// “关于”框的消息处理程序。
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
