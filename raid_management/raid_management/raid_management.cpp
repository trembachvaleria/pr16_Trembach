// raid_management.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <conio.h>
#include <string>
using namespace std;


int main()
{
    setlocale(NULL, "Russian");

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    cout << "Запуск сервера.." << endl;

    if (!CreateProcessA(NULL, (LPSTR)"game_server.exe", NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi))
    {
        cout << "Процесс с сервером не запущен!" << endl;
        return 1;
    }

    HANDLE hStart = CreateEventA(NULL, TRUE, FALSE, "Local\\StartEvent");
    HANDLE hPause = CreateEventA(NULL, TRUE, FALSE, "Local\\PauseEvent");
    HANDLE hStop = CreateEventA(NULL, TRUE, FALSE, "Local\\StopEvent");

    while (true)
    {
        system("cls");
        cout << "УПРАВЛЕНИЕ РЕЙДОМ" << endl;
        cout << "1. Старт" << endl;
        cout << "2. Пауза" << endl;
        cout << "3. Продолжить" << endl;
        cout << "4. Досрочное завершение" << endl;
        cout << "0. Выход из управления" << endl;
        cout << "Выбор: ";

        int choice;
        cin >> choice;

        if (choice == 1)
        {
            SetEvent(hStart);
            cout << "СТАРТ!" << endl;
        }
        else if (choice == 2)
        {
            SetEvent(hPause);
            cout << "ПАУЗА!" << endl;
        }
        else if (choice == 3)
        {
            ResetEvent(hPause);
            cout << "ПРОДОЛЖЕНИЕ!" << endl;
        }
        else if (choice == 4)
        {
            SetEvent(hStop);
            cout << "ЗАВЕРШЕНИЕ!" << endl;
        }
        else if (choice == 0)
        {
            TerminateProcess(pi.hProcess, 0);
            break;
        }
        Sleep(1000);
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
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
