#include <windows.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>

volatile bool leftClicking = false;
volatile bool rightClicking = false;
volatile bool running = true;
volatile bool hotkeysEnabled = true;
volatile bool settingMode = false;

volatile long long intervalMicroseconds = 4000;//初始时间间隔 
const long long MIN_INTERVAL = 1;//时间间隔最小值 
const long long MAX_INTERVAL = 100000;//时间间隔最大值 

char inputBuffer[32];
int inputIndex = 0;

void LeftClick() {
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
}

void RightClick() {
    mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, 0);
}

DWORD WINAPI ClickThread(LPVOID lpParam) {
    LARGE_INTEGER frequency, counter, nextTick;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&nextTick);
    
    while (running) {
        if (leftClicking || rightClicking) {
            if (leftClicking) LeftClick();
            if (rightClicking) RightClick();
            
            long long currentInterval = intervalMicroseconds;
            long long intervalTicks = (frequency.QuadPart * currentInterval) / 1000000;
            
            QueryPerformanceCounter(&counter);
            nextTick.QuadPart += intervalTicks;
            if (counter.QuadPart < nextTick.QuadPart) {
                Sleep(0);
                while (counter.QuadPart < nextTick.QuadPart) {
                    QueryPerformanceCounter(&counter);
                }
            } else {
                QueryPerformanceCounter(&counter);
                nextTick.QuadPart = counter.QuadPart + intervalTicks;
            }
        } else {
            Sleep(1);
        }
    }
    return 0;
}
void ShowSpeedStatus() {
    long long interval = intervalMicroseconds;
    long long speed = 1000000 / interval;
    if (!settingMode) {
        printf("\r[速度] %lld 微秒 (%lld 次/秒)  ", interval, speed);
        if (!hotkeysEnabled) {
            printf("[快捷键已禁用]");
        }
        printf("    ");
        fflush(stdout);
    }
}

void ShowSettingPrompt() {
    printf("\n========================================\n");
    printf("  【速度设置模式】\n");
    printf("  请输入速度值（单位：微秒）\n");
    printf("  范围: %lld ~ %lld\n", MIN_INTERVAL, MAX_INTERVAL);
    printf("  常用参考:\n");
    printf("    5   = 极速 (约200,000次/秒)\n");
    printf("    50  = 快速 (约20,000次/秒) [默认]\n");
    printf("    100 = 适中 (约10,000次/秒)\n");
    printf("    500 = 较慢 (约2,000次/秒)\n");
    printf("  输入数字后按 Enter 确认，按 ESC 取消\n");
    printf("  当前值: %lld 微秒\n", intervalMicroseconds);
    printf("  > ");
    fflush(stdout);
}

void ApplySpeed() {
    if (inputIndex == 0) {
        printf("\n[未输入任何值，设置取消]\n");
        ShowSpeedStatus();
        return;
    }
    
    inputBuffer[inputIndex] = '\0';
    long long newSpeed = 0;
    int i;
    for (i = 0; i < inputIndex; i++) {
        if (!isdigit(inputBuffer[i])) {
            printf("\n[错误] 请输入纯数字\n");
            ShowSpeedStatus();
            return;
        }
    }
    
    for (i = 0; i < inputIndex; i++) {
        newSpeed = newSpeed * 10 + (inputBuffer[i] - '0');
    }
    
    if (newSpeed < MIN_INTERVAL) {
        printf("\n[数值太小] 已自动调整为最小值 %lld 微秒\n", MIN_INTERVAL);
        intervalMicroseconds = MIN_INTERVAL;
    } else if (newSpeed > MAX_INTERVAL) {
        printf("\n[数值太大] 已自动调整为最大值 %lld 微秒\n", MAX_INTERVAL);
        intervalMicroseconds = MAX_INTERVAL;
    } else {
        intervalMicroseconds = newSpeed;
        printf("\n[速度已更新] 间隔: %lld 微秒\n", intervalMicroseconds);
    }
    
    ShowSpeedStatus();
}

void HandleSettingInput(int key) {
    if (key == VK_ESCAPE) {
        settingMode = false;
        inputIndex = 0;
        printf("\n[设置已取消]\n");
        ShowSpeedStatus();
        return;
    }
    
    if (key == VK_RETURN) {
        settingMode = false;
        ApplySpeed();
        inputIndex = 0;
        return;
    }
    
    if (key == VK_BACK) {
        if (inputIndex > 0) {
            inputIndex--;
            printf("\b \b");
            fflush(stdout);
        }
        return;
    }
    
    if (key >= '0' && key <= '9') {
        if (inputIndex < sizeof(inputBuffer) - 1) {
            inputBuffer[inputIndex++] = (char)key;
            printf("%c", key);
            fflush(stdout);
        }
    }
}
int main() {
    SetConsoleTitle(TEXT("Trg连点器 v2.3"));
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, 10);
    
    printf("========================================\n");
    printf("       Trg连点器 v2.3\n");
    printf("========================================\n");
    printf("  Q键 : 左键连点  (再次按下停止)\n");
    printf("  Y键 : 右键连点  (再次按下停止)\n");
    printf("  ]键 : 禁用/启用所有快捷键\n");
    printf("  `键 : 输入数值设定速度\n");
    printf("  \\键 : 退出程序\n");
    printf("========================================\n");
    
    ShowSpeedStatus();
    printf("\n  状态: 等待按键...\n\n");
    
    HANDLE hThread = CreateThread(NULL, 0, ClickThread, NULL, 0, NULL);
    if (hThread == NULL) {
        printf("创建线程失败!\n");
        system("pause");
        return 1;
    }
    
    // ============================================
    //  按键定义
    // ============================================
    const int Q_KEY = 0x51;
    const int Y_KEY = 0x59;
    const int TOGGLE_KEY = VK_OEM_6;   // ] 键
    const int SETTING_KEY = VK_OEM_3;  // ` 键
    const int EXIT_KEY = VK_OEM_5;     // \ 键
    bool qPrev = false, yPrev = false;
    bool togglePrev = false, settingPrev = false, exitPrev = false;
    while (running) {
        bool toggleNow = (GetAsyncKeyState(TOGGLE_KEY) & 0x8000) != 0;
        if (toggleNow && !togglePrev) {
            hotkeysEnabled = !hotkeysEnabled;
            if (hotkeysEnabled) {
                printf("\r[快捷键已启用]                         ");
            } else {
                leftClicking = false;
                rightClicking = false;
                printf("\r[快捷键已禁用] 所有连点已停止          ");
            }
            fflush(stdout);
            if (settingMode) {
                settingMode = false;
                inputIndex = 0;
                printf("\n[已退出设置模式]\n");
            }
        }
        togglePrev = toggleNow;
        bool settingNow = (GetAsyncKeyState(SETTING_KEY) & 0x8000) != 0;
        if (settingNow && !settingPrev && hotkeysEnabled && !settingMode) {
            settingMode = true;
            inputIndex = 0;
            inputBuffer[0] = '\0';
            ShowSettingPrompt();
        }
        settingPrev = settingNow;
        if (settingMode) {
            for (int key = 8; key <= 255; key++) {
                if (GetAsyncKeyState(key) & 0x8000) {
                    Sleep(50);
                    HandleSettingInput(key);
                    break;
                }
            }
            Sleep(10);
            continue;
        }
        if (hotkeysEnabled) {
            bool qNow = (GetAsyncKeyState(Q_KEY) & 0x8000) != 0;
            if (qNow && !qPrev) {
                leftClicking = !leftClicking;
                if (leftClicking) {
                    rightClicking = false;
                    printf("\r[左键连点已开启] 按Q停止，按Y切换右键    ");
                } else {
                    printf("\r[左键连点已关闭]                      ");
                }
                fflush(stdout);
            }
            qPrev = qNow;
            bool yNow = (GetAsyncKeyState(Y_KEY) & 0x8000) != 0;
            if (yNow && !yPrev) {
                rightClicking = !rightClicking;
                if (rightClicking) {
                    leftClicking = false;
                    printf("\r[右键连点已开启] 按Y停止，按Q切换左键    ");
                } else {
                    printf("\r[右键连点已关闭]                      ");
                }
                fflush(stdout);
            }
            yPrev = yNow;
            bool exitNow = (GetAsyncKeyState(EXIT_KEY) & 0x8000) != 0;
            if (exitNow && !exitPrev) {
                running = false;
                printf("\n[程序退出]\n");
                break;
            }
            exitPrev = exitNow;
        } else {
            qPrev = false;
            yPrev = false;
            exitPrev = false;
        }
        
        Sleep(1);
    }
    if (hThread != NULL) {
        WaitForSingleObject(hThread, 1000);
        CloseHandle(hThread);
    }
    
    SetConsoleTextAttribute(hConsole, 7);
    return 0;
}
