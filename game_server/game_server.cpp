// game_server.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <conio.h>
#include <string>
using namespace std;

struct Bayum {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player {
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    bool isAlive = true;
    long long totalDamage = 0;
};

Player players[10]; //массив игроков
Bayum boss; //босс
int playerCount = 0; //кол игроков
CRITICAL_SECTION cs;

HANDLE hStartEvent;
HANDLE hPauseEvent;
HANDLE hStopEvent;
HANDLE hBossNormalAttackEvent;
HANDLE hBossSpecialAttackEvent;
int currentIndex = -1;


DWORD WINAPI PlayerThread(LPVOID param)
{
    int index = (int)param;
    WaitForSingleObject(hStartEvent, INFINITE);
    while (true)
    {
        //если стоп то выход
        if (WaitForSingleObject(hStopEvent, 0) == WAIT_OBJECT_0)
        {
            break;
        }

        //если пауза то ждем ока снимут
        if (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0)
        {
            while (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0)
            {
                Sleep(100);
            }
        }

        //если игрок мертв или босс мертв то выход
        if (!players[index].isAlive || boss.health <= 0)
        {
            break;
        }

        //не выбрал этого игрока для удара
        if (currentIndex == index)
        {
            EnterCriticalSection(&cs);
            //есть ли уклонение
            if (rand() % 100 < players[index].dodgeChance)
            {
                cout << "[" << players[index].name << "] уклонился от атаки босса" << endl;
            }
            else
            {
                int incomingDamage = boss.damage * (100 - players[index].defense) / 100;
                players[index].health -= incomingDamage;
                cout << "[" << players[index].name << "] получил " << incomingDamage << " урона. HP: " << players[index].health << endl;
                if (players[index].health <= 0)
                {
                    players[index].isAlive = false;
                    cout << "[" << players[index].name << "] умер!" << endl;
                }
            }
            LeaveCriticalSection(&cs);
            currentIndex = -1; //сбрасываем цель
        }

        //игрок бьет босса в крит секции
        EnterCriticalSection(&cs);

        if (boss.health > 0 && players[index].isAlive)
        {
            int effectiveDamage = players[index].damage * (100 - boss.resist) / 100;
            boss.health -= effectiveDamage;
            players[index].totalDamage += effectiveDamage;
            cout << "[" << players[index].name << "] бьет босса на " << effectiveDamage << ". осталось HP: " << boss.health << endl;
        }
        LeaveCriticalSection(&cs);
        //время возобновл атаки
        Sleep(players[index].attackCooldown * 1000);
    }
    cout << "[" << players[index].name << "] завершил бой" << endl;
    return 0;
}

DWORD WINAPI BossThread(LPVOID param)
{
    WaitForSingleObject(hStartEvent, INFINITE);

    DWORD lastAttack = GetTickCount();
    DWORD lastSpecial = GetTickCount();

    while (boss.health > 0)
    {
        if (WaitForSingleObject(hStopEvent, 0) == WAIT_OBJECT_0)
        {
            break;
        }

        if (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0)
        {
            while (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0)
            {
                Sleep(100);
            }
            lastAttack = GetTickCount();
            lastSpecial = GetTickCount();
        }
        DWORD now = GetTickCount();

        if (now - lastAttack >= boss.attackCooldown * 1000)
        {
            lastAttack = now;
            int target = -1;
            while (target == -1)
            {
                int r = rand() % playerCount;
                if (players[r].isAlive)
                {
                    target = r;
                }
            }

            EnterCriticalSection(&cs);
            currentIndex = target;
            cout << "[босс] выбрал цель: " << players[target].name << endl;
            LeaveCriticalSection(&cs);
        }

        if (now - lastSpecial >= boss.specialCooldown * 1000)
        {
            lastSpecial = now;

            EnterCriticalSection(&cs);
            cout << "[босс] применяет массовую атаку" << endl;
            int alive = 0;
            for (int i = 0; i < playerCount; i++)
            {
                if (players[i].isAlive)
                {
                    alive++;
                }
            }

            for (int i = 0; i < playerCount; i++)
            {
                if (players[i].isAlive)
                {
                    double coef = 1.0 - 0.05 * (alive - 1);
                    if (coef < 0)
                    {
                        coef = 0;
                    }
                    int dmg = (int)(boss.specialDamage * coef * (100 - players[i].defense) / 100);
                    players[i].health -= dmg;
                    cout << "[" << players[i].name << "] получил " << dmg << " массового урона. HP: " << players[i].health << endl;
                    if (players[i].health <= 0)
                    {
                        players[i].isAlive = false;
                        cout << "[" << players[i].name << "] умер!" << endl;
                    }
                }
            }
            LeaveCriticalSection(&cs);
        }

        Sleep(100); //отдыхаем
    }
    return 0;
}

int main()
{
    setlocale(LC_ALL, "Russian");
    srand(GetTickCount());

    InitializeCriticalSection(&cs);

    hStartEvent = CreateEventA(NULL, TRUE, FALSE, "Local\\StartEvent");
    hPauseEvent = CreateEventA(NULL, TRUE, FALSE, "Local\\PauseEvent");
    hStopEvent = CreateEventA(NULL, TRUE, FALSE, "Local\\StopEvent");

    hBossNormalAttackEvent = CreateEventA(NULL, FALSE, FALSE, NULL); //автосброс
    hBossSpecialAttackEvent = CreateEventA(NULL, TRUE, FALSE, NULL);  //ручн сброс

    cout << "Введите количество игроков (1-10): ";
    cin >> playerCount;

    for (int i = 0; i < playerCount; i++)
    {
        sprintf_s(players[i].name, "игрок %d", i + 1);
    }

    //создаем потоки
    HANDLE threads[11];

    threads[0] = CreateThread(NULL, 0, BossThread, NULL, 0, NULL);
    for (int i = 0; i < playerCount; i++)
    {
        threads[i + 1] = CreateThread(NULL, 0, PlayerThread, (LPVOID)i, 0, NULL);
    }

    //ждем завершения всех потоков
    WaitForMultipleObjects(playerCount + 1, threads, TRUE, INFINITE);

    cout << "\nБОЙ ОКОНЧЕН" << endl;
    if (boss.health <= 0)
    {
        cout << "Победили игроки!" << endl;
    }
    else
    {
        cout << "Победил босс!" << endl;
    }

    system("pause");

    //очистка
    DeleteCriticalSection(&cs);
    for (int i = 0; i <= playerCount; i++)
    {
        CloseHandle(threads[i]);
    }

    return 0;
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
