#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include "common.h"

using namespace std;

int main(int argc, char* argv[]) {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    if (argc < 2) {
        cerr << "Использование: Sender.exe <имя_файла>\n";
        return 1;
    }
    string fileName = argv[1];

    HANDLE hMutex = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, MUTEX_NAME);
    HANDLE hEmpty = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, EMPTY_NAME);
    HANDLE hFull  = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, FULL_NAME);
    HANDLE hReady = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, READY_NAME);
    if (!hMutex || !hEmpty || !hFull || !hReady) {
        cerr << "Не удалось открыть объекты синхронизации\n";
        return 1;
    }

    {
        fstream f(fileName, ios::binary | ios::in | ios::out);
        if (!f) { cerr << "Не удалось открыть файл\n"; return 1; }
    }

    ReleaseSemaphore(hReady, 1, NULL);
    cout << "Sender готов.\n";

    while (true) {
        cout << "\nКоманда (s - отправить сообщение, q - выход): ";
        string cmd;
        cin >> cmd;

        if (cmd == "q") break;
        if (cmd != "s") continue;

        string text;
        do {
            cout << "Сообщение (менее " << MSG_LEN << " символов): ";
            cin >> ws;
            getline(cin, text);
        } while (text.empty() || text.size() >= (size_t)MSG_LEN);

        if (WaitForSingleObject(hEmpty, 0) == WAIT_TIMEOUT) {
            cout << "Файл заполнен, ожидание...\n";
            WaitForSingleObject(hEmpty, INFINITE);
        }

        WaitForSingleObject(hMutex, INFINITE);
        {
            fstream f(fileName, ios::binary | ios::in | ios::out);
            Header h = readHeader(f);

            char msg[MSG_LEN] = {};
            memcpy(msg, text.c_str(), text.size());

            f.seekp(recordOffset(h.tail), ios::beg);
            f.write(msg, MSG_LEN);

            h.tail = (h.tail + 1) % h.capacity;
            writeHeader(f, h);
        }
        ReleaseMutex(hMutex);
        ReleaseSemaphore(hFull, 1, NULL);
        cout << "Сообщение отправлено.\n";
    }

    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady);
    return 0;
}