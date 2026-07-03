#include <iostream>
#include <string>
#include <windows.h>
#include <cctype>

std::string normalizeText(const std::string& input) {
    std::string res;
    bool space = false;

    for (unsigned char ch : input) {
        // Приведение к нижнему регистру с учетом кириллицы
        char lowerCh = ch;
        if (ch >= 'А' && ch <= 'Я') lowerCh = ch - 'А' + 'а';
        else if (ch >= 'A' && ch <= 'Z') lowerCh = ch - 'A' + 'a';
        else if (ch == 'Ё') lowerCh = 'ё';
        else lowerCh = std::tolower(ch);

        // Проверка на знаки препинания
        if (lowerCh == '.' || lowerCh == ',' || lowerCh == '!' ||
            lowerCh == '?' || lowerCh == ':' || lowerCh == ';') {

            // Удаляем пробел перед знаком, если он есть
            while (!res.empty() && res.back() == ' ')
                res.pop_back();

            res += lowerCh;
            res += ' '; // Всегда ставим пробел после знака
            space = false;
        }
        else if (lowerCh == ' ' || lowerCh == '\t' || lowerCh == '\n' || lowerCh == '\r') {
            // Если текущий символ - пробел, запоминаем, что нужно поставить пробел
            if (!res.empty()) {
                space = true;
            }
        }
        else {
            // Если это буква или цифра
            if (space) {
                res += ' ';
                space = false;
            }
            res += lowerCh;
        }
    }

    // Удаляем лишний пробел в конце, если он есть
    while (!res.empty() && res.back() == ' ')
        res.pop_back();

    return res;
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    std::string input;
    std::cout << "Введите текст: ";
    std::getline(std::cin, input);

    std::string output = normalizeText(input);

    std::cout << "\nОбработанный: " << output << std::endl;

    system("pause");
    return 0;
}