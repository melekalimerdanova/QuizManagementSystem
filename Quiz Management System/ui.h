#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <windows.h>
#include <conio.h>

using namespace std;

enum ConsoleColors {
    CLR_RESET = 7,
    CLR_PRIMARY = 11,
    CLR_SUCCESS = 10,
    CLR_DANGER = 12,
    CLR_WARNING = 14,
    CLR_ACCENT = 13,
    CLR_LIGHT = 15,
    CLR_MUTED = 8
};

class UIManager {
private:
    static HANDLE getOutputHandle() {
        return GetStdHandle(STD_OUTPUT_HANDLE);
    }

public:
    static void applyColor(int color) {
        SetConsoleTextAttribute(getOutputHandle(), (WORD)color);
    }

    static void clearColor() {
        applyColor(CLR_RESET);
    }

    static void writeColored(const string& text, int color = CLR_RESET) {
        applyColor(color);
        cout << text;
        clearColor();
    }

    static void writeLine(const string& text = "") {
        cout << text << "\n";
    }

    static void drawDivider(int len = 50) {
        applyColor(CLR_MUTED);
        cout << "  " << string(len, '~') << "\n";
        clearColor();
    }

    static string formatLabel(const string& text, int width) {
        string res = text;
        if ((int)res.size() < width) {
            res.append(width - res.size(), ' ');
        }
        return res.substr(0, width);
    }

    static string getTimestamp() {
        time_t now = time(nullptr);
        tm tStruct;
        localtime_s(&tStruct, &now);
        char buf[24];
        strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", &tStruct);
        return string(buf);
    }

    static char fetchKey() {
        int key = _getch();
        if (key == 0 || key == 224) {
            int ext = _getch();
            if (ext == 72) return 'U';
            if (ext == 80) return 'D';
            return 0;
        }
        return (char)key;
    }

    static void clearWindow() {
        COORD startCoord = { 0, 0 };
        HANDLE hConsole = getOutputHandle();
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        DWORD written;

        GetConsoleScreenBufferInfo(hConsole, &csbi);
        DWORD size = csbi.dwSize.X * csbi.dwSize.Y;

        FillConsoleOutputCharacterA(hConsole, ' ', size, startCoord, &written);
        FillConsoleOutputAttribute(hConsole, FOREGROUND_GREEN | FOREGROUND_RED | FOREGROUND_BLUE, size, startCoord, &written);
        SetConsoleCursorPosition(hConsole, startCoord);
    }

    static void displayHeader(const string& title, int color = CLR_PRIMARY) {
        int w = 46;
        string lineBorder = "* " + string(w - 4, '-') + " *";
        int padLeft = (w - 4 - (int)title.size()) / 2;
        int padRight = w - 4 - (int)title.size() - padLeft;

        writeLine();
        writeColored("  " + lineBorder + "\n", color);
        writeColored("  |", color);
        applyColor(CLR_LIGHT);
        cout << string(padLeft, ' ') << title << string(padRight, ' ');
        writeColored("|\n", color);
        writeColored("  " + lineBorder + "\n", color);
        writeLine();
    }

    static string requestInput(const string& hint, int color = CLR_WARNING) {
        writeColored(hint, color);
        string buffer;
        getline(cin, buffer);
        return buffer;
    }

    static string requestPassword(const string& hint, int color = CLR_WARNING) {
        writeColored(hint, color);
        string pass;
        char ch;
        while ((ch = (char)_getch()) != '\r') {
            if (ch == '\b') {
                if (!pass.empty()) {
                    pass.pop_back();
                    cout << "\b \b";
                }
            }
            else if (ch >= 32) {
                pass += ch;
                cout << '#';
            }
        }
        cout << "\n";
        return pass;
    }

    static int arrowMenu(const vector<string>& options, int startIdx = 0) {
        int activeIdx = startIdx;
        int total = (int)options.size();
        HANDLE hConsole = getOutputHandle();
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        GetConsoleScreenBufferInfo(hConsole, &csbi);
        SHORT row = csbi.dwCursorPosition.Y;

        auto redraw = [&]() {
            for (int i = 0; i < total; i++) {
                COORD pos = { 0, (SHORT)(row + i) };
                SetConsoleCursorPosition(hConsole, pos);
                DWORD written;
                FillConsoleOutputCharacterA(hConsole, ' ', csbi.dwSize.X, pos, &written);
                SetConsoleCursorPosition(hConsole, pos);

                if (i == activeIdx) {
                    cout << "   ";
                    writeColored("-> ", CLR_SUCCESS);
                    applyColor(CLR_LIGHT);
                    cout << options[i] << "\n";
                    clearColor();
                }
                else {
                    cout << "      ";
                    writeColored(options[i] + "\n", CLR_MUTED);
                }
            }
            };

        for (int i = 0; i < total; i++) cout << "\n";
        redraw();

        while (true) {
            char key = fetchKey();
            if (key == 'U') {
                activeIdx = (activeIdx - 1 + total) % total;
            }
            else if (key == 'D') {
                activeIdx = (activeIdx + 1) % total;
            }
            else if (key == '\r' || key == '\n') {
                cout << "\n";
                return activeIdx;
            }
            redraw();
        }
    }

    static void holdScreen(const string& prompt = "  Davam etmək üçün HƏR HANSI BIR DUYMƏYƏ basın...") {
        writeLine();
        writeColored(prompt, CLR_MUTED);
        fetchKey();
        cout << "\n";
    }

    static void showSuccess(const string& msg) { writeLine("  [UĞURLU]   " + msg); }
    static void showError(const string& msg) { writeLine("  [XƏTA]     " + msg); }
    static void showNotice(const string& msg) { writeLine("  [MƏLUMAT]  " + msg); }
};