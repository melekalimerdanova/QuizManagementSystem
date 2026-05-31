#pragma once
#include "quiz.h"
#include "ui.h"
#include <vector>
#include <string>
#include <sstream>
#include <iostream>

using namespace std;

class Student {
private:
    string loginName;
    string passHash;

public:
    Student() = default;
    Student(const string& l, const string& p) : loginName(l), passHash(p) {}

    string getUsername() const { return loginName; }
    string getPassword() const { return passHash; }
    void setUsername(const string& u) { loginName = u; }
    void setPassword(const string& p) { passHash = p; }
};

class StudentManager {
private:
    vector<Student> entryList;
    string currentSessionUser;

    void readAllStudents() {
        entryList.clear();
        string data = JsonParser::loadFileContents("students.json");
        if (data.empty()) return;

        size_t idx = 0; JsonParser::trimWhitespace(data, idx);
        if (idx >= data.size() || data[idx] != '[') return;
        idx++;

        while (idx < data.size()) {
            JsonParser::trimWhitespace(data, idx);
            if (idx >= data.size() || data[idx] == ']') break;
            if (data[idx] != '{') { idx++; continue; }

            string token = JsonParser::parseJsonObject(data, idx);
            Student s;
            s.setUsername(JsonParser::getValueByKey(token, "username"));
            s.setPassword(JsonParser::getValueByKey(token, "password"));

            if (!s.getUsername().empty()) entryList.push_back(s);
            JsonParser::trimWhitespace(data, idx);
            if (idx < data.size() && data[idx] == ',') idx++;
        }
    }

    void writeAllStudents() const {
        ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < entryList.size(); i++) {
            oss << "  { \"username\": " << JsonParser::wrapInQuotes(entryList[i].getUsername())
                << ", \"password\": " << JsonParser::wrapInQuotes(entryList[i].getPassword()) << " }";
            if (i + 1 < entryList.size()) oss << ",";
            oss << "\n";
        }
        oss << "]\n";
        JsonParser::writeToFile("students.json", oss.str());
    }

    bool checkOccurrence(const string& name) const {
        for (const auto& item : entryList) {
            if (item.getUsername() == name) return true;
        }
        return false;
    }

    const Student* verifyMatch(const string& name, const string& key) const {
        for (const auto& item : entryList) {
            if (item.getUsername() == name && item.getPassword() == key) return &item;
        }
        return nullptr;
    }

    void startQuizSession() {
        auto activeQuizzes = QuizDatabase::loadQuizzes();
        UIManager::clearWindow();
        UIManager::displayHeader("IMTAHAN SEÇIMI", CLR_PRIMARY);

        if (activeQuizzes.empty()) {
            UIManager::showNotice("Sistem bazasında hələ ki, heç bir imtahan yoxdur.");
            UIManager::holdScreen();
            return;
        }

        vector<string> items;
        for (auto& quiz : activeQuizzes)
            items.push_back(quiz.getTitle() + " [" + to_string(quiz.getQuestions().size()) + " Sual]");
        items.push_back("< Panelə Qayıt");

        int selection = UIManager::arrowMenu(items);
        if (selection == (int)activeQuizzes.size()) return;

        const Quiz& selectedTest = activeQuizzes[selection];
        int correctHits = 0;
        vector<Question> questChain = selectedTest.getQuestions();

        for (size_t step = 0; step < questChain.size(); step++) {
            const Question& currentQ = questChain[step];
            UIManager::clearWindow();

            UIManager::applyColor(CLR_PRIMARY);
            cout << "  Aktiv Imtahan: " << selectedTest.getTitle() << "\n";
            UIManager::drawDivider();

            UIManager::applyColor(CLR_WARNING);
            cout << "  Gedişat: [" << (step + 1) << "/" << questChain.size() << "]\n  Sual: ";
            UIManager::applyColor(CLR_LIGHT);
            cout << currentQ.getText() << "\n\n";
            UIManager::clearColor();

            vector<string> options = currentQ.getOptions();
            int userChoice = UIManager::arrowMenu(vector<string>(options.begin(), options.end()));

            if (userChoice == currentQ.getCorrectIndex()) {
                UIManager::showSuccess("Cavabınız dogrudur!");
                correctHits++;
            }
            else {
                UIManager::showError("Səhv cavab! Doğru variant: " + options[currentQ.getCorrectIndex()]);
            }
            UIManager::holdScreen("  Növbəti suala keçmək üçün bir düyməyə basın...");
        }

        UIManager::clearWindow();
        UIManager::displayHeader("IMTAHANIN NƏTICƏSI", CLR_ACCENT);

        int scorePct = questChain.empty() ? 0 : (int)(100.0 * correctHits / questChain.size());

        UIManager::applyColor(CLR_LIGHT);
        cout << "  Yekun nəticə: " << questChain.size() << " sualdan " << correctHits
            << " düzgün cavab (" << scorePct << "%)\n\n";
        UIManager::clearColor();

        if (scorePct >= 90)      UIManager::showSuccess("Qiymət: Ela! Möhtəşəm nəticə.");
        else if (scorePct >= 70) UIManager::showSuccess("Qiymət: Yaxşı.");
        else if (scorePct >= 50) UIManager::showNotice("Qiymət: Kafi (Keçdi).");
        else                     UIManager::showError("Qiymət: Qeyri-kafi (Kəsildi).");

        Result rObj;
        rObj.setUsername(getLoggedStudent());
        rObj.setQuizTitle(selectedTest.getTitle());
        rObj.setScore(correctHits);
        rObj.setTotal((int)questChain.size());
        rObj.setDate(UIManager::getTimestamp());

        QuizDatabase::appendResult(rObj);
        UIManager::writeLine("\n  [Sistem] Imtahan protokolu tarixçəyə yazıldı.");
        UIManager::holdScreen();
    }

    void displayPersonalHistory() const {
        UIManager::clearWindow();
        UIManager::displayHeader("SIZIN IMTAHAN TARIXÇHƏNIZ", CLR_PRIMARY);
        auto logs = QuizDatabase::loadResults();
        bool activeRecord = false;

        for (auto& item : logs) {
            if (item.getUsername() == getLoggedStudent()) {
                int ratio = item.getTotal() ? (int)(100.0 * item.getScore() / item.getTotal()) : 0;
                UIManager::applyColor(CLR_LIGHT);   cout << "  " << UIManager::formatLabel(item.getQuizTitle(), 22);
                UIManager::applyColor(CLR_PRIMARY); cout << UIManager::formatLabel(to_string(item.getScore()) + "/" + to_string(item.getTotal()), 10);
                UIManager::applyColor(CLR_WARNING); cout << "[" << ratio << "%]";
                UIManager::applyColor(CLR_MUTED);   cout << "  " << item.getDate() << "\n";
                UIManager::clearColor();
                activeRecord = true;
            }
        }
        if (!activeRecord) UIManager::showNotice("Bu hesabla hələ heç bir imtahan verilməyib.");
        UIManager::holdScreen();
    }

public:
    StudentManager() {
        readAllStudents();
    }

    string getLoggedStudent() const { return currentSessionUser; }
    void setLoggedStudent(const string& name) { currentSessionUser = name; }

    bool registerAccount() {
        UIManager::clearWindow();
        UIManager::displayHeader("TƏLƏBƏ QEYDIYYATI", CLR_SUCCESS);
        UIManager::writeColored("  * Istifadəçi adları unikal ve böyük kiçik hərflərə həssasdır.\n\n", CLR_MUTED);

        string user = UIManager::requestInput("  Istifadəçi adı seçin: ");
        if (user.empty()) { UIManager::showError("Boş buraxmaq olmaz."); UIManager::holdScreen(); return false; }
        if (checkOccurrence(user)) {
            UIManager::showError("Bu istifadəçi adı artıq götürülüb .");
            UIManager::holdScreen(); return false;
        }

        string p1 = UIManager::requestPassword("  Şifrə yaradın: ");
        if (p1.empty()) { UIManager::showError("Şifrə boş ola bilməz."); UIManager::holdScreen(); return false; }

        string p2 = UIManager::requestPassword("  Şifrəni tekrar edin: ");
        if (p1 != p2) { UIManager::showError("Daxil edilən şifrələr üst-üste düşmür."); UIManager::holdScreen(); return false; }

        entryList.push_back(Student(user, p1));
        writeAllStudents();
        UIManager::showSuccess("Qeydiyyat tamamilə uğurla başa çatdı!");
        UIManager::holdScreen();
        setLoggedStudent(user);
        return true;
    }

    bool authenticateAccount() {
        UIManager::clearWindow();
        UIManager::displayHeader("TƏLƏBƏ GIRIŞI", CLR_PRIMARY);

        if (entryList.empty()) {
            UIManager::showNotice("Sistemdə heç bir tələbə yoxdur. Öncə qeydiyyatdan keçin.");
            UIManager::holdScreen(); return false;
        }

        for (int cycle = 1; cycle <= 3; cycle++) {
            string user = UIManager::requestInput("  Istifadəçi adı: ");
            string pass = UIManager::requestPassword("  Şifrə: ");

            if (verifyMatch(user, pass)) {
                UIManager::showSuccess("Giriş uğurludur. Portal yükləir...");
                UIManager::holdScreen();
                setLoggedStudent(user);
                return true;
            }

            int left = 3 - cycle;
            if (left > 0) {
                UIManager::showError("Məlumatlar yanlışdır. Qalan cəhd sayı: " + to_string(left));
                UIManager::writeLine();
            }
            else {
                UIManager::clearWindow();
                UIManager::displayHeader("GIRIŞ BLOKLANDI", CLR_DANGER);
                UIManager::writeColored("  Təhlükəsizlik səbəbindən proqram bağlanır.\n", CLR_DANGER);
                exit(0);
            }
        }
        return false;
    }

    void displayGlobalBoard() const {
        UIManager::clearWindow();
        UIManager::displayHeader("ÜMUMI REYTINQ CƏDVƏLI", CLR_ACCENT);
        auto scoreData = QuizDatabase::loadResults();

        if (scoreData.empty()) {
            UIManager::showNotice("Sistemdə hələ ki, heç bir nəticə qeydə alınmayıb.");
        }
        else {
            for (size_t i = 0; i < scoreData.size(); i++) {
                for (size_t j = i + 1; j < scoreData.size(); j++) {
                    double r1 = scoreData[i].getTotal() ? 1.0 * scoreData[i].getScore() / scoreData[i].getTotal() : 0;
                    double r2 = scoreData[j].getTotal() ? 1.0 * scoreData[j].getScore() / scoreData[j].getTotal() : 0;
                    if (r2 > r1) {
                        auto temp = scoreData[i];
                        scoreData[i] = scoreData[j];
                        scoreData[j] = temp;
                    }
                }
            }

            UIManager::writeColored("  " + UIManager::formatLabel("Tələbə", 14) + UIManager::formatLabel("Imtahan Adı", 22) + UIManager::formatLabel("Nəticə", 10) + "Faiz\n", CLR_MUTED);
            UIManager::drawDivider();

            for (size_t k = 0; k < scoreData.size(); k++) {
                int pct = scoreData[k].getTotal() ? (int)(100.0 * scoreData[k].getScore() / scoreData[k].getTotal()) : 0;
                UIManager::applyColor(CLR_LIGHT);   cout << "  " << UIManager::formatLabel(scoreData[k].getUsername(), 14);
                UIManager::applyColor(CLR_PRIMARY); cout << UIManager::formatLabel(scoreData[k].getQuizTitle(), 22);
                UIManager::applyColor(CLR_WARNING); cout << UIManager::formatLabel(to_string(scoreData[k].getScore()) + "/" + to_string(scoreData[k].getTotal()), 10);
                UIManager::applyColor(CLR_SUCCESS); cout << pct << "%\n";
                UIManager::clearColor();
            }
        }
        UIManager::holdScreen();
    }

    void openPanel() {
        if (getLoggedStudent().empty()) return;

        while (true) {
            UIManager::clearWindow();
            UIManager::displayHeader("TƏLƏBƏ PORTALI: " + getLoggedStudent(), CLR_PRIMARY);
            int action = UIManager::arrowMenu({
                "Imtahan Ver",
                "Şəxsi Tarixçəmə Bax",
                "Ümumi Liderlər Lövhəsi",
                "Sessiyanı Sonlandır (Çıxış)"
                });

            if (action == 0) startQuizSession();
            else if (action == 1) displayPersonalHistory();
            else if (action == 2) displayGlobalBoard();
            else {
                setLoggedStudent("");
                break;
            }
        }
    }
};