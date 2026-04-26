﻿// mfc_demo.cpp : 定义应用程序的入口点。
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

// 游戏模式枚举
enum GameMode {
    MODE_SINGLE_PLAYER,
    MODE_VERSUS
};

// 按键配置结构体
struct KeyConfig {
    int up;
    int down;
    int left;
    int right;
    int punch;
    int kick;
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
    KeyConfig keys;     // 按键配置
    bool isPlayerControlled; // 是否玩家控制
};

// 全局变量:
HINSTANCE hInst;                                // 当前实例
WCHAR szTitle[MAX_LOADSTRING];                  // 标题栏文本
WCHAR szWindowClass[MAX_LOADSTRING];            // 主窗口类名

// 游戏相关全局变量
GameState g_gameState = GAME_NOT_STARTED;
GameMode g_gameMode = MODE_SINGLE_PLAYER;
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

// 按键设置对话框相关
int g_settingControlId = 0;
bool g_isWaitingForKey = false;
HWND g_hSettingsDlg = nullptr;

// 默认按键配置
KeyConfig g_defaultP1Keys = { 'W', 'S', 'A', 'D', 'J', 'K' };
KeyConfig g_defaultP2Keys = { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_NUMPAD1, VK_NUMPAD2 };
KeyConfig g_tempP1Keys;
KeyConfig g_tempP2Keys;

// 此代码模块中包含的函数的前向声明:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    SettingsDlgProc(HWND, UINT, WPARAM, LPARAM);

// 游戏相关函数声明
void InitGame(HWND hWnd);
void UpdateGame(HWND hWnd);
void DrawStickFigure(HDC hdc, StickFigure* fig);
void DrawGameUI(HDC hdc);
bool CheckCollision(StickFigure* attacker, StickFigure* defender);
void UpdateAI();
void EndGame(HWND hWnd, bool p1Won);
void UpdateMenuCheckmarks(HWND hWnd);
void InitDefaultKeys();
void KeyCodeToWChar(int vkCode, WCHAR* buf, int bufSize);
bool IsKeyAlreadyAssigned(int vkCode, KeyConfig* exclude = nullptr);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    InitDefaultKeys();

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

// 初始化默认按键
void InitDefaultKeys()
{
    g_tempP1Keys = g_defaultP1Keys;
    g_tempP2Keys = g_defaultP2Keys;
    g_player.keys = g_defaultP1Keys;
    g_enemy.keys = g_defaultP2Keys;
}

// 虚拟键码转字符串
void KeyCodeToWChar(int vkCode, WCHAR* buf, int bufSize)
{
    if (bufSize < 1) return;
    buf[0] = L'\0';

    UINT scanCode = MapVirtualKey(vkCode, MAPVK_VK_TO_VSC);

    // 特殊键处理
    switch (vkCode)
    {
    case VK_LEFT:
        wcscpy_s(buf, bufSize, L"←");
        return;
    case VK_RIGHT:
        wcscpy_s(buf, bufSize, L"→");
        return;
    case VK_UP:
        wcscpy_s(buf, bufSize, L"↑");
        return;
    case VK_DOWN:
        wcscpy_s(buf, bufSize, L"↓");
        return;
    case VK_NUMPAD0:
        wcscpy_s(buf, bufSize, L"Num0");
        return;
    case VK_NUMPAD1:
        wcscpy_s(buf, bufSize, L"Num1");
        return;
    case VK_NUMPAD2:
        wcscpy_s(buf, bufSize, L"Num2");
        return;
    case VK_NUMPAD3:
        wcscpy_s(buf, bufSize, L"Num3");
        return;
    case VK_NUMPAD4:
        wcscpy_s(buf, bufSize, L"Num4");
        return;
    case VK_NUMPAD5:
        wcscpy_s(buf, bufSize, L"Num5");
        return;
    case VK_NUMPAD6:
        wcscpy_s(buf, bufSize, L"Num6");
        return;
    case VK_NUMPAD7:
        wcscpy_s(buf, bufSize, L"Num7");
        return;
    case VK_NUMPAD8:
        wcscpy_s(buf, bufSize, L"Num8");
        return;
    case VK_NUMPAD9:
        wcscpy_s(buf, bufSize, L"Num9");
        return;
    case VK_SPACE:
        wcscpy_s(buf, bufSize, L"空格");
        return;
    case VK_CONTROL:
        wcscpy_s(buf, bufSize, L"Ctrl");
        return;
    case VK_SHIFT:
        wcscpy_s(buf, bufSize, L"Shift");
        return;
    case VK_MENU:
        wcscpy_s(buf, bufSize, L"Alt");
        return;
    }

    // 普通键
    GetKeyNameText(scanCode << 16, buf, bufSize);

    // 如果是字母键，转大写
    if (wcslen(buf) == 1 && buf[0] >= L'a' && buf[0] <= L'z') {
        buf[0] = buf[0] - 32;
    }
}

// 检查按键是否已被分配
bool IsKeyAlreadyAssigned(int vkCode, KeyConfig* exclude)
{
    // 检查P1按键
    if (exclude != &g_tempP1Keys) {
        if (vkCode == g_tempP1Keys.up || vkCode == g_tempP1Keys.down ||
            vkCode == g_tempP1Keys.left || vkCode == g_tempP1Keys.right ||
            vkCode == g_tempP1Keys.punch || vkCode == g_tempP1Keys.kick) {
            return true;
        }
    }

    // 检查P2按键
    if (exclude != &g_tempP2Keys) {
        if (vkCode == g_tempP2Keys.up || vkCode == g_tempP2Keys.down ||
            vkCode == g_tempP2Keys.left || vkCode == g_tempP2Keys.right ||
            vkCode == g_tempP2Keys.punch || vkCode == g_tempP2Keys.kick) {
            return true;
        }
    }

    return false;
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

// 更新菜单勾选状态
void UpdateMenuCheckmarks(HWND hWnd)
{
    HMENU hMenu = GetMenu(hWnd);
    if (!hMenu) return;

    HMENU hGameMenu = GetSubMenu(hMenu, 1);  // 游戏菜单
    if (!hGameMenu) return;

    HMENU hModeMenu = GetSubMenu(hGameMenu, 2);  // 游戏模式子菜单
    if (!hModeMenu) return;

    CheckMenuItem(hModeMenu, IDM_MODE_SINGLE, MF_BYCOMMAND | (g_gameMode == MODE_SINGLE_PLAYER ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hModeMenu, IDM_MODE_VERSUS, MF_BYCOMMAND | (g_gameMode == MODE_VERSUS ? MF_CHECKED : MF_UNCHECKED));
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

    // 初始化玩家1（蓝色）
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
    g_player.keys = g_tempP1Keys;
    g_player.isPlayerControlled = true;

    // 初始化玩家2/敌人（红色）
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
    g_enemy.moveSpeed = (g_gameMode == MODE_VERSUS) ? 5 : 4;
    g_enemy.isJumping = false;
    g_enemy.jumpVelocity = 0;
    g_enemy.groundY = g_windowHeight - g_groundHeight - 100;
    g_enemy.hitCooldown = 0;
    g_enemy.keys = g_tempP2Keys;
    g_enemy.isPlayerControlled = (g_gameMode == MODE_VERSUS);

    // 重置AI状态
    g_aiThinkTimer = 0;
    g_aiAction = 0;
    g_aiActionDuration = 0;

    // 设置定时器
    SetTimer(hWnd, GAME_TIMER_ID, GAME_TICK_INTERVAL, nullptr);

    // 重绘
    InvalidateRect(hWnd, nullptr, TRUE);
}

// 更新玩家控制
void UpdatePlayerControl(StickFigure* fig, bool* keyState)
{
    // 左右移动
    if (keyState[fig->keys.left]) {
        fig->x -= fig->moveSpeed;
        fig->facing = -1;
    }
    if (keyState[fig->keys.right]) {
        fig->x += fig->moveSpeed;
        fig->facing = 1;
    }

    // 跳跃
    if (keyState[fig->keys.up] && !fig->isJumping) {
        fig->isJumping = true;
        fig->jumpVelocity = -15;
    }

    // 应用重力
    if (fig->isJumping) {
        fig->y += fig->jumpVelocity;
        fig->jumpVelocity += 1;

        if (fig->y >= fig->groundY) {
            fig->y = fig->groundY;
            fig->isJumping = false;
            fig->jumpVelocity = 0;
        }
    }

    // 攻击
    if (keyState[fig->keys.punch] && !fig->isAttacking) {
        fig->isAttacking = true;
        fig->attackType = 1;
        fig->attackFrame = 0;
    }
    if (keyState[fig->keys.kick] && !fig->isAttacking) {
        fig->isAttacking = true;
        fig->attackType = 2;
        fig->attackFrame = 0;
    }

    // 更新攻击动画
    if (fig->isAttacking) {
        fig->attackFrame++;
        if (fig->attackFrame > 15) {
            fig->isAttacking = false;
            fig->attackType = 0;
            fig->attackFrame = 0;
        }
    }
}

// 更新游戏状态
void UpdateGame(HWND hWnd)
{
    if (g_gameState != GAME_PLAYING) return;

    // 更新玩家1
    UpdatePlayerControl(&g_player, g_keyState);

    // 更新玩家2或AI
    if (g_gameMode == MODE_VERSUS) {
        UpdatePlayerControl(&g_enemy, g_keyState);
    } else {
        UpdateAI();

        // 应用AI动作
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
    }

    // 边界限制
    if (g_player.x < 0) g_player.x = 0;
    if (g_player.x > g_windowWidth - g_player.width) g_player.x = g_windowWidth - g_player.width;
    if (g_enemy.x < 0) g_enemy.x = 0;
    if (g_enemy.x > g_windowWidth - g_enemy.width) g_enemy.x = g_windowWidth - g_enemy.width;

    // 更新朝向（根据相对位置，如果没有在移动）
    if (g_gameMode == MODE_SINGLE_PLAYER) {
        if (g_player.x < g_enemy.x) {
            if (!(g_keyState[g_player.keys.left] || g_keyState[g_player.keys.right])) {
                g_player.facing = 1;
            }
            if (g_aiAction != 1 && g_aiAction != 2) {
                g_enemy.facing = -1;
            }
        } else {
            if (!(g_keyState[g_player.keys.left] || g_keyState[g_player.keys.right])) {
                g_player.facing = -1;
            }
            if (g_aiAction != 1 && g_aiAction != 2) {
                g_enemy.facing = 1;
            }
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
        g_aiAction = 0;

        // 简单AI逻辑
        if (distance > 150) {
            // 距离太远，向玩家移动
            if (g_enemy.x > g_player.x) {
                g_aiAction = 1;
            } else {
                g_aiAction = 2;
            }
            g_aiActionDuration = 10;
        } else if (distance < 60) {
            // 距离太近，后退
            if (g_enemy.x > g_player.x) {
                g_aiAction = 2;
            } else {
                g_aiAction = 1;
            }
            g_aiActionDuration = 5;
        } else {
            // 距离适中，随机攻击或跳跃
            int randAction = rand() % 100;
            if (randAction < 35) {
                g_aiAction = 3;
                g_aiActionDuration = 20;
            } else if (randAction < 55) {
                g_aiAction = 4;
                g_aiActionDuration = 20;
            } else if (randAction < 70) {
                g_aiAction = 5;
                g_aiActionDuration = 15;
            } else {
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
    bool facingCorrect = false;
    if (attacker->facing == 1 && attacker->x < defender->x) {
        facingCorrect = true;
    }
    if (attacker->facing == -1 && attacker->x > defender->x) {
        facingCorrect = true;
    }

    if (!facingCorrect) return false;

    int attackReach = (attacker->attackType == 1) ? 60 : 80;
    int attackX1, attackX2;

    if (attacker->facing == 1) {
        attackX1 = attacker->x + attacker->width;
        attackX2 = attackX1 + attackReach;
    } else {
        attackX2 = attacker->x;
        attackX1 = attackX2 - attackReach;
    }

    int attackY1 = attacker->y;
    int attackY2 = attacker->y + attacker->height;

    int defX1 = defender->x;
    int defX2 = defender->x + defender->width;
    int defY1 = defender->y;
    int defY2 = defender->y + defender->height;

    bool horizontalOverlap = (attackX1 <= defX2 && attackX2 >= defX1);
    bool verticalOverlap = (attackY1 <= defY2 && attackY2 >= defY1);

    return horizontalOverlap && verticalOverlap;
}

// 游戏结束
void EndGame(HWND hWnd, bool p1Won)
{
    g_gameState = GAME_OVER;
    KillTimer(hWnd, GAME_TIMER_ID);

    if (g_gameMode == MODE_VERSUS) {
        if (p1Won) {
            MessageBox(hWnd, L"玩家1获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBox(hWnd, L"玩家2获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
        }
    } else {
        if (p1Won) {
            MessageBox(hWnd, L"恭喜你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBox(hWnd, L"你输了，再接再厉！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
        }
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

    Ellipse(hdc, centerX - headRadius, headY, centerX + headRadius, headY + headRadius * 2);

    int bodyTop = headY + headRadius * 2;
    int bodyBottom = bodyTop + 35;
    MoveToEx(hdc, centerX, bodyTop, nullptr);
    LineTo(hdc, centerX, bodyBottom);

    int armY = bodyTop + 10;
    int armLength = 30;

    if (fig->isAttacking && fig->attackType == 1) {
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
        MoveToEx(hdc, centerX, armY, nullptr);
        LineTo(hdc, centerX - armLength, armY + 20);
        MoveToEx(hdc, centerX, armY, nullptr);
        LineTo(hdc, centerX + armLength, armY + 20);
    }

    int legY = bodyBottom;
    int legLength = 40;

    if (fig->isAttacking && fig->attackType == 2) {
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
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX - 20, legY + 20);
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX + 20, legY + 20);
    } else {
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX - 15, legY + legLength);
        MoveToEx(hdc, centerX, legY, nullptr);
        LineTo(hdc, centerX + 15, legY + legLength);
    }

    if (fig->hitCooldown > 0 && (fig->hitCooldown / 3) % 2 == 0) {
        HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 0));
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
        SetBkMode(hdc, TRANSPARENT);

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
    HPEN hGroundPen = CreatePen(PS_SOLID, 2, RGB(100, 100, 100));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGroundPen);
    HBRUSH hGroundBrush = CreateSolidBrush(RGB(150, 150, 150));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hGroundBrush);

    Rectangle(hdc, 0, g_windowHeight - g_groundHeight, g_windowWidth, g_windowHeight);

    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hGroundPen);
    DeleteObject(hGroundBrush);

    int barX = 50;
    int barY = 30;
    int barWidth = 200;
    int barHeight = 25;

    HBRUSH hBgBrush = CreateSolidBrush(RGB(80, 80, 80));
    hOldBrush = (HBRUSH)SelectObject(hdc, hBgBrush);
    Rectangle(hdc, barX, barY, barX + barWidth, barY + barHeight);

    int playerHealthWidth = (int)((g_player.health / 100.0) * barWidth);
    HBRUSH hPlayerBrush = CreateSolidBrush(RGB(0, 150, 255));
    SelectObject(hdc, hPlayerBrush);
    Rectangle(hdc, barX, barY, barX + playerHealthWidth, barY + barHeight);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    WCHAR playerText[50];
    if (g_gameMode == MODE_VERSUS) {
        swprintf_s(playerText, L"玩家1: %d/100", g_player.health);
    } else {
        swprintf_s(playerText, L"玩家: %d/100", g_player.health);
    }
    TextOut(hdc, barX + 5, barY + 3, playerText, (int)wcslen(playerText));

    SelectObject(hdc, hBgBrush);

    barX = g_windowWidth - 250;

    Rectangle(hdc, barX, barY, barX + barWidth, barY + barHeight);

    int enemyHealthWidth = (int)((g_enemy.health / 100.0) * barWidth);
    HBRUSH hEnemyBrush = CreateSolidBrush(RGB(255, 80, 80));
    SelectObject(hdc, hEnemyBrush);
    Rectangle(hdc, barX, barY, barX + enemyHealthWidth, barY + barHeight);

    WCHAR enemyText[50];
    if (g_gameMode == MODE_VERSUS) {
        swprintf_s(enemyText, L"玩家2: %d/100", g_enemy.health);
    } else {
        swprintf_s(enemyText, L"敌人: %d/100", g_enemy.health);
    }
    TextOut(hdc, barX + 5, barY + 3, enemyText, (int)wcslen(enemyText));

    SelectObject(hdc, hOldBrush);
    DeleteObject(hBgBrush);
    DeleteObject(hPlayerBrush);
    DeleteObject(hEnemyBrush);

    SetTextColor(hdc, RGB(100, 100, 100));
    if (g_gameMode == MODE_VERSUS) {
        WCHAR hintText[] = L"双人模式: P1(WASD/JK) vs P2(方向键/小键盘12)";
        TextOut(hdc, g_windowWidth / 2 - 180, g_windowHeight - 40, hintText, (int)wcslen(hintText));
    } else {
        WCHAR hintText[] = L"WASD: 移动/跳跃 | J: 拳 | K: 脚";
        TextOut(hdc, g_windowWidth / 2 - 150, g_windowHeight - 40, hintText, (int)wcslen(hintText));
    }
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
    case WM_CREATE:
        UpdateMenuCheckmarks(hWnd);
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
            case IDM_GAME_START:
                InitGame(hWnd);
                break;
            case IDM_SETTINGS:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_SETTINGS_DIALOG), hWnd, SettingsDlgProc);
                break;
            case IDM_MODE_SINGLE:
                g_gameMode = MODE_SINGLE_PLAYER;
                UpdateMenuCheckmarks(hWnd);
                break;
            case IDM_MODE_VERSUS:
                g_gameMode = MODE_VERSUS;
                UpdateMenuCheckmarks(hWnd);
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

            RECT rect;
            GetClientRect(hWnd, &rect);
            g_windowWidth = rect.right - rect.left;
            g_windowHeight = rect.bottom - rect.top;

            HBRUSH hBgBrush = CreateSolidBrush(RGB(240, 240, 240));
            FillRect(hdc, &rect, hBgBrush);
            DeleteObject(hBgBrush);

            if (g_gameState == GAME_PLAYING || g_gameState == GAME_OVER) {
                DrawGameUI(hdc);
                DrawStickFigure(hdc, &g_player);
                DrawStickFigure(hdc, &g_enemy);
            } else {
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(80, 80, 80));

                WCHAR title[] = L"火柴人大乱斗";
                WCHAR hint[] = L"点击菜单 [游戏] -> [开始] 开始游戏";
                WCHAR modeText[100];
                if (g_gameMode == MODE_VERSUS) {
                    swprintf_s(modeText, L"当前模式: 双人对战");
                } else {
                    swprintf_s(modeText, L"当前模式: 单人模式");
                }
                WCHAR controls[] = L"P1: WASD移动 | J拳 | K脚 | P2: 方向键移动 | 小键盘1拳 | 小键盘2脚";

                int centerX = g_windowWidth / 2;
                int centerY = g_windowHeight / 2;

                HFONT hTitleFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
                HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);

                SIZE titleSize;
                GetTextExtentPoint32(hdc, title, (int)wcslen(title), &titleSize);
                TextOut(hdc, centerX - titleSize.cx / 2, centerY - 100, title, (int)wcslen(title));

                SelectObject(hdc, hOldFont);
                DeleteObject(hTitleFont);

                SetTextColor(hdc, RGB(120, 120, 120));
                SIZE hintSize;
                GetTextExtentPoint32(hdc, hint, (int)wcslen(hint), &hintSize);
                TextOut(hdc, centerX - hintSize.cx / 2, centerY - 20, hint, (int)wcslen(hint));

                SIZE modeSize;
                GetTextExtentPoint32(hdc, modeText, (int)wcslen(modeText), &modeSize);
                TextOut(hdc, centerX - modeSize.cx / 2, centerY + 20, modeText, (int)wcslen(modeText));

                SIZE controlsSize;
                GetTextExtentPoint32(hdc, controls, (int)wcslen(controls), &controlsSize);
                TextOut(hdc, centerX - controlsSize.cx / 2, centerY + 60, controls, (int)wcslen(controls));
            }

            EndPaint(hWnd, &ps);
        }
        break;
    case WM_SIZE:
        {
            g_windowWidth = LOWORD(lParam);
            g_windowHeight = HIWORD(lParam);

            if (g_gameState == GAME_PLAYING) {
                g_player.groundY = g_windowHeight - g_groundHeight - 100;
                g_enemy.groundY = g_windowHeight - g_groundHeight - 100;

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

// 设置对话框中的按键显示更新
void UpdateKeyEdit(HWND hDlg, int editId, int vkCode)
{
    WCHAR buf[32] = { 0 };
    KeyCodeToWChar(vkCode, buf, _countof(buf));
    SetDlgItemText(hDlg, editId, buf);
}

// 按键设置对话框过程
INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);

    switch (message)
    {
    case WM_INITDIALOG:
        g_hSettingsDlg = hDlg;
        g_isWaitingForKey = false;
        g_settingControlId = 0;

        UpdateKeyEdit(hDlg, IDC_EDIT_P1_UP, g_tempP1Keys.up);
        UpdateKeyEdit(hDlg, IDC_EDIT_P1_DOWN, g_tempP1Keys.down);
        UpdateKeyEdit(hDlg, IDC_EDIT_P1_LEFT, g_tempP1Keys.left);
        UpdateKeyEdit(hDlg, IDC_EDIT_P1_RIGHT, g_tempP1Keys.right);
        UpdateKeyEdit(hDlg, IDC_EDIT_P1_PUNCH, g_tempP1Keys.punch);
        UpdateKeyEdit(hDlg, IDC_EDIT_P1_KICK, g_tempP1Keys.kick);

        UpdateKeyEdit(hDlg, IDC_EDIT_P2_UP, g_tempP2Keys.up);
        UpdateKeyEdit(hDlg, IDC_EDIT_P2_DOWN, g_tempP2Keys.down);
        UpdateKeyEdit(hDlg, IDC_EDIT_P2_LEFT, g_tempP2Keys.left);
        UpdateKeyEdit(hDlg, IDC_EDIT_P2_RIGHT, g_tempP2Keys.right);
        UpdateKeyEdit(hDlg, IDC_EDIT_P2_PUNCH, g_tempP2Keys.punch);
        UpdateKeyEdit(hDlg, IDC_EDIT_P2_KICK, g_tempP2Keys.kick);

        return (INT_PTR)TRUE;

    case WM_SETFOCUS:
        if (g_isWaitingForKey) {
            SetFocus(GetDlgItem(hDlg, g_settingControlId));
        }
        return (INT_PTR)TRUE;

    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE && g_isWaitingForKey) {
            return (INT_PTR)TRUE;
        }
        break;

    case WM_COMMAND:
        {
            int cmd = LOWORD(wParam);
            int notify = HIWORD(wParam);

            if (notify == EN_SETFOCUS) {
                g_settingControlId = cmd;
                g_isWaitingForKey = true;
                SetDlgItemText(hDlg, cmd, L"请按新键...");
                return (INT_PTR)TRUE;
            }

            if (notify == EN_KILLFOCUS) {
                if (g_settingControlId == cmd && g_isWaitingForKey) {
                    int* pKey = nullptr;
                    KeyConfig* pConfig = nullptr;

                    switch (cmd) {
                    case IDC_EDIT_P1_UP: pKey = &g_tempP1Keys.up; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_DOWN: pKey = &g_tempP1Keys.down; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_LEFT: pKey = &g_tempP1Keys.left; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_RIGHT: pKey = &g_tempP1Keys.right; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_PUNCH: pKey = &g_tempP1Keys.punch; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_KICK: pKey = &g_tempP1Keys.kick; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P2_UP: pKey = &g_tempP2Keys.up; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_DOWN: pKey = &g_tempP2Keys.down; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_LEFT: pKey = &g_tempP2Keys.left; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_RIGHT: pKey = &g_tempP2Keys.right; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_PUNCH: pKey = &g_tempP2Keys.punch; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_KICK: pKey = &g_tempP2Keys.kick; pConfig = &g_tempP2Keys; break;
                    }

                    if (pKey) {
                        UpdateKeyEdit(hDlg, cmd, *pKey);
                    }
                    g_isWaitingForKey = false;
                }
                return (INT_PTR)TRUE;
            }

            switch (cmd)
            {
            case IDOK:
                g_player.keys = g_tempP1Keys;
                g_enemy.keys = g_tempP2Keys;
                EndDialog(hDlg, LOWORD(wParam));
                return (INT_PTR)TRUE;

            case IDCANCEL:
                EndDialog(hDlg, LOWORD(wParam));
                return (INT_PTR)TRUE;

            case IDC_BTN_DEFAULTS:
                g_tempP1Keys = g_defaultP1Keys;
                g_tempP2Keys = g_defaultP2Keys;

                UpdateKeyEdit(hDlg, IDC_EDIT_P1_UP, g_tempP1Keys.up);
                UpdateKeyEdit(hDlg, IDC_EDIT_P1_DOWN, g_tempP1Keys.down);
                UpdateKeyEdit(hDlg, IDC_EDIT_P1_LEFT, g_tempP1Keys.left);
                UpdateKeyEdit(hDlg, IDC_EDIT_P1_RIGHT, g_tempP1Keys.right);
                UpdateKeyEdit(hDlg, IDC_EDIT_P1_PUNCH, g_tempP1Keys.punch);
                UpdateKeyEdit(hDlg, IDC_EDIT_P1_KICK, g_tempP1Keys.kick);

                UpdateKeyEdit(hDlg, IDC_EDIT_P2_UP, g_tempP2Keys.up);
                UpdateKeyEdit(hDlg, IDC_EDIT_P2_DOWN, g_tempP2Keys.down);
                UpdateKeyEdit(hDlg, IDC_EDIT_P2_LEFT, g_tempP2Keys.left);
                UpdateKeyEdit(hDlg, IDC_EDIT_P2_RIGHT, g_tempP2Keys.right);
                UpdateKeyEdit(hDlg, IDC_EDIT_P2_PUNCH, g_tempP2Keys.punch);
                UpdateKeyEdit(hDlg, IDC_EDIT_P2_KICK, g_tempP2Keys.kick);

                return (INT_PTR)TRUE;
            }
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// 全局按键捕获 - 用于设置对话框
LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && g_isWaitingForKey && g_hSettingsDlg) {
        KBDLLHOOKSTRUCT* pKeyboard = (KBDLLHOOKSTRUCT*)lParam;

        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            int vkCode = (int)pKeyboard->vkCode;

            if (vkCode == VK_ESCAPE || vkCode == VK_TAB || vkCode == VK_RETURN) {
                if (g_settingControlId > 0) {
                    int* pKey = nullptr;
                    KeyConfig* pConfig = nullptr;

                    switch (g_settingControlId) {
                    case IDC_EDIT_P1_UP: pKey = &g_tempP1Keys.up; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_DOWN: pKey = &g_tempP1Keys.down; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_LEFT: pKey = &g_tempP1Keys.left; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_RIGHT: pKey = &g_tempP1Keys.right; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_PUNCH: pKey = &g_tempP1Keys.punch; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P1_KICK: pKey = &g_tempP1Keys.kick; pConfig = &g_tempP1Keys; break;
                    case IDC_EDIT_P2_UP: pKey = &g_tempP2Keys.up; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_DOWN: pKey = &g_tempP2Keys.down; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_LEFT: pKey = &g_tempP2Keys.left; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_RIGHT: pKey = &g_tempP2Keys.right; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_PUNCH: pKey = &g_tempP2Keys.punch; pConfig = &g_tempP2Keys; break;
                    case IDC_EDIT_P2_KICK: pKey = &g_tempP2Keys.kick; pConfig = &g_tempP2Keys; break;
                    }

                    if (pKey) {
                        UpdateKeyEdit(g_hSettingsDlg, g_settingControlId, *pKey);
                    }
                }
                g_isWaitingForKey = false;
                return 1;
            }

            if (vkCode >= VK_LBUTTON && vkCode <= VK_RBUTTON) {
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            int* pKey = nullptr;
            KeyConfig* pConfig = nullptr;

            switch (g_settingControlId) {
            case IDC_EDIT_P1_UP: pKey = &g_tempP1Keys.up; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P1_DOWN: pKey = &g_tempP1Keys.down; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P1_LEFT: pKey = &g_tempP1Keys.left; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P1_RIGHT: pKey = &g_tempP1Keys.right; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P1_PUNCH: pKey = &g_tempP1Keys.punch; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P1_KICK: pKey = &g_tempP1Keys.kick; pConfig = &g_tempP1Keys; break;
            case IDC_EDIT_P2_UP: pKey = &g_tempP2Keys.up; pConfig = &g_tempP2Keys; break;
            case IDC_EDIT_P2_DOWN: pKey = &g_tempP2Keys.down; pConfig = &g_tempP2Keys; break;
            case IDC_EDIT_P2_LEFT: pKey = &g_tempP2Keys.left; pConfig = &g_tempP2Keys; break;
            case IDC_EDIT_P2_RIGHT: pKey = &g_tempP2Keys.right; pConfig = &g_tempP2Keys; break;
            case IDC_EDIT_P2_PUNCH: pKey = &g_tempP2Keys.punch; pConfig = &g_tempP2Keys; break;
            case IDC_EDIT_P2_KICK: pKey = &g_tempP2Keys.kick; pConfig = &g_tempP2Keys; break;
            }

            if (pKey) {
                if (IsKeyAlreadyAssigned(vkCode, pConfig)) {
                    MessageBox(g_hSettingsDlg, L"该按键已被占用，请选择其他按键！", L"错误", MB_OK | MB_ICONWARNING);
                    UpdateKeyEdit(g_hSettingsDlg, g_settingControlId, *pKey);
                    g_isWaitingForKey = false;
                    return 1;
                }

                *pKey = vkCode;
                UpdateKeyEdit(g_hSettingsDlg, g_settingControlId, vkCode);
                g_isWaitingForKey = false;
            }

            return 1;
        }
    }

    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

// 注意：为了简化，实际项目中可能需要设置键盘钩子来捕获按键
// 这里使用简单的方式，在对话框的消息循环中处理

// "关于"框的消息处理程序。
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
