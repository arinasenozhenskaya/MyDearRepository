#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <limits>
#include <cstdlib>
#include "common.h"

using namespace std;

static const char* ENV_VAR_NAME = "Ivanov";

static void clearInput() {
    cin.clear();
    cin.ignore((numeric_limits<streamsize>::max)(), '\n');
}

static string chooseFileName() {
    while (true) {
        cout << "Выберите источник имени файла:\n"
             << "  1 - ввести с консоли\n"
             << "  2 - получить из переменной среды \"" << ENV_VAR_NAME << "\"\n> ";
        int choice;
        if (!(cin >> choice)) { clearInput(); continue; }

        if (choice == 1) {
            string name;
            cout << "Имя бинарного файла: ";
            cin >> name;
            return name;
        }
        if (choice == 2) {
            const char* envVal = std::getenv(ENV_VAR_NAME);
            if (envVal == nullptr) {
                cout << "Переменной среды \"" << ENV_VAR_NAME
                     << "\" не существует. Выберите другой вариант.\n";
                continue;
            }
            string name(envVal);
            cout << "Имя файла из переменной среды: " << name << "\n";
            return name;
        }
    }
}

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    string fileName = chooseFileName();

    int capacity;
    do {
        cout << "Количество записей в файле: ";
        if (!(cin >> capacity)) { clearInput(); capacity = 0; }
    } while (capacity <= 0);

    {
        fstream f(fileName, ios::binary | ios::out | ios::trunc);
        if (!f) { cerr << "Не удалось создать файл\n"; return 1; }
        Header h{ 0, 0, capacity };
        f.write(reinterpret_cast<char*>(&h), sizeof(h));
        char empty[MSG_LEN] = {};
        for (int i = 0; i < capacity; ++i) f.write(empty, MSG_LEN);
    }

    int senderCount;
    do {
        cout << "Количество процессов Sender: ";
        if (!(cin >> senderCount)) { clearInput(); senderCount = 0; }
    } while (senderCount <= 0);

    HANDLE hMutex = CreateMutexA(NULL, FALSE, MUTEX_NAME);
    HANDLE hEmpty = CreateSemaphoreA(NULL, capacity, capacity, EMPTY_NAME);
    HANDLE hFull  = CreateSemaphoreA(NULL, 0, capacity, FULL_NAME);
    HANDLE hReady = CreateSemaphoreA(NULL, 0, senderCount, READY_NAME);
    if (!hMutex || !hEmpty || !hFull || !hReady) {
        cerr << "Ошибка создания объектов синхронизации\n";
        return 1;
    }

    vector<HANDLE> processes;
    for (int i = 0; i < senderCount; ++i) {
        string cmd = "Sender.exe \"" + fileName + "\"";
        vector<char> cmdBuf(cmd.begin(), cmd.end());
        cmdBuf.push_back('\0');

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (!CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, FALSE,
                            CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            cerr << "Не удалось запустить Sender (код " << GetLastError() << ")\n";
            continue;
        }
        CloseHandle(pi.hThread);
        processes.push_back(pi.hProcess);
    }

    cout << "Ожидание готовности Sender...\n";
    for (size_t i = 0; i < processes.size(); ++i)
        WaitForSingleObject(hReady, INFINITE);
    cout << "Все Sender готовы.\n";

    while (true) {
        cout << "\nКоманда (r - прочитать сообщение, q - выход): ";
        string cmd;
        cin >> cmd;

        if (cmd == "q") break;
        if (cmd != "r") continue;

        if (WaitForSingleObject(hFull, 0) == WAIT_TIMEOUT) {
            cout << "Файл пуст, ожидание сообщения...\n";
            WaitForSingleObject(hFull, INFINITE);
        }

        WaitForSingleObject(hMutex, INFINITE);
        {
            fstream f(fileName, ios::binary | ios::in | ios::out);
            Header h = readHeader(f);

            char msg[MSG_LEN + 1] = {};
            f.seekg(recordOffset(h.head), ios::beg);
            f.read(msg, MSG_LEN);

            h.head = (h.head + 1) % h.capacity;
            writeHeader(f, h);

            cout << "Получено сообщение: " << msg << "\n";
        }
        ReleaseMutex(hMutex);
        ReleaseSemaphore(hEmpty, 1, NULL);
    }

    for (HANDLE p : processes) {
        TerminateProcess(p, 0);
        CloseHandle(p);
    }
    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady);
    return 0;
}
