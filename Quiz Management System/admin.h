#pragma once
#include "quiz.h"
#include "ui.h"
#include <vector>
#include <string>
#include <sstream>
#include <iostream>

class Admin {
private:
    std::string masterKey;
    std::string passKey;

public:
    Admin() = default;
    Admin(const std::string& m, const std::string& p) : masterKey(m), passKey(p) {}

    std::string getUsername() const { return masterKey; }
    std::string getPassword() const { return passKey; }
    void setUsername(const std::string& u) { masterKey = u; }
    void setPassword(const std::string& p) { passKey = p; }
};

class AdminManager {
private:
    std::vector<Admin> rootAccounts;
    std::string activeRootSession;

    void fetchRoots() {
        rootAccounts.clear();
        std::string doc = JsonParser::loadFileContents("admins.json");
        if (doc.empty()) return;

        size_t index = 0; JsonParser::trimWhitespace(doc, index);
        if (index >= doc.size() || doc[index] != '[') return;
        index++;

        while (index < doc.size()) {
            JsonParser::trimWhitespace(doc, index);
            if (index >= doc.size() || doc[index] == ']') break;
            if (doc[index] != '{') { index++; continue; }

            std::string scope = JsonParser::parseJsonObject(doc, index);
            Admin node;
            node.setUsername(JsonParser::getValueByKey(scope, "username"));
            node.setPassword(JsonParser::getValueByKey(scope, "password"));

            if (!node.getUsername().empty()) rootAccounts.push_back(node);
            JsonParser::trimWhitespace(doc, index);
            if (index < doc.size() && doc[index] == ',') index++;
        }
    }

    void dumpRoots() const {
        std::ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < rootAccounts.size(); i++) {
            oss << "  { \"username\": " << JsonParser::wrapInQuotes(rootAccounts[i].getUsername())
                << ", \"password\": " << JsonParser::wrapInQuotes(rootAccounts[i].getPassword()) << " }";
            if (i + 1 < rootAccounts.size()) oss << ",";
            oss << "\n";
        }
        oss << "]\n";
        JsonParser::writeToFile("admins.json", oss.str());
    }

    bool verifyExistence(const std::string& identity) const {
        for (const auto& entry : rootAccounts) {
            if (entry.getUsername() == identity) return true;
        }
        return false;
    }

    const Admin* matchingValidation(const std::string& rootName, const std::string& secret) const {
        for (const auto& val : rootAccounts) {
            if (val.getUsername() == rootName && val.getPassword() == secret) return &val;
        }
        return nullptr;
    }

    void invokeQuizDeletion() {
        auto currentList = QuizDatabase::loadQuizzes();
        UIManager::clearWindow();
        UIManager::displayHeader("İMTAHANIN SİLİNMƏSİ", CLR_ACCENT);

        if (currentList.empty()) {
            UIManager::showError("Silmək üçün heç bir imtahan tapılmadı.");
            UIManager::holdScreen();
            return;
        }

        std::vector<std::string> variantsArray;
        for (const auto& customQuiz : currentList) variantsArray.push_back(customQuiz.getTitle());
        variantsArray.push_back("İmtina et");

        int selectionId = UIManager::arrowMenu(variantsArray);
        if (selectionId == (int)currentList.size()) return;

        std::string deletedTitle = currentList[selectionId].getTitle();
        currentList.erase(currentList.begin() + selectionId);
        QuizDatabase::saveQuizzes(currentList);

        UIManager::showSuccess("\"" + deletedTitle + "\" imtahanı uğurla silindi.");
        UIManager::holdScreen();
    }

    void invokeQuizUpdate() {
        auto currentList = QuizDatabase::loadQuizzes();
        UIManager::clearWindow();
        UIManager::displayHeader("MÖVCUD İMTAHANIN YENİLƏNMƏSİ", CLR_ACCENT);

        if (currentList.empty()) {
            UIManager::showError("Yeniləmək üçün imtahan tapılmadı.");
            UIManager::holdScreen();
            return;
        }

        std::vector<std::string> variantsArray;
        for (const auto& customQuiz : currentList) variantsArray.push_back(customQuiz.getTitle());
        variantsArray.push_back("İmtina et");

        int selectionId = UIManager::arrowMenu(variantsArray);
        if (selectionId == (int)currentList.size()) return;

        Quiz& customQuiz = currentList[selectionId];

        while (true) {
            UIManager::clearWindow();
            UIManager::displayHeader("Redaktə edilir: " + customQuiz.getTitle(), CLR_ACCENT);

            int emeliyyat = UIManager::arrowMenu({
                "İmtahanın Adını Dəyişdir",
                "Bütün Sualları Sıfırla və Yenidən Qur",
                "Yadda Saxla və Geri Qayıt"
                });

            if (emeliyyat == 0) {
                std::string newName = UIManager::requestInput("  Yeni İmtahan Adını təyin edin: ");
                if (!newName.empty()) {
                    Quiz updatedQuiz(customQuiz.getId(), newName);
                    for (const auto& qn : customQuiz.getQuestions()) {
                        updatedQuiz.appendQuestion(qn);
                    }
                    customQuiz = updatedQuiz;
                    UIManager::showSuccess("İmtahan adı uğurla dəyişdirildi!");
                }
                else {
                    UIManager::showError("İmtahan adı boş ola bilməz.");
                }
                UIManager::holdScreen();
            }
            else if (emeliyyat == 1) {
                UIManager::showNotice("Bu əməliyyat mövcud sualları siləcək. Davam edilsin?");
                int confirm = UIManager::arrowMenu({ "Bəli, Sil və Yenidən Qur", "Xeyr, İmtina et" });
                if (confirm == 0) {
                    Quiz clearedQuiz(customQuiz.getId(), customQuiz.getTitle());

                    while (true) {
                        UIManager::clearWindow();
                        UIManager::displayHeader("Yeni Sual Əlavə Etmə Rejimi: " + customQuiz.getTitle(), CLR_ACCENT);

                        std::string content = UIManager::requestInput("  Sual mətni (Yadda saxlayıb çıxmaq üçün BOŞ buraxın): ");
                        if (content.empty()) break;

                        std::vector<std::string> yeniVariantlar;
                        for (int step = 0; step < 4; step++) {
                            std::string textVariant = UIManager::requestInput("    Variant (" + std::to_string(step + 1) + "): ");
                            yeniVariantlar.push_back(textVariant.empty() ? "[Boş variant sahəsi]" : textVariant);
                        }

                        UIManager::writeLine();
                        UIManager::showNotice("Bu sual üçün DOĞRU olan variantı seçin:");
                        int yeniSechim = UIManager::arrowMenu(yeniVariantlar);

                        clearedQuiz.appendQuestion(Question(content, yeniVariantlar, yeniSechim));
                        UIManager::showSuccess("Sual cari imtahan blokuna əlavə olundu.");
                        UIManager::holdScreen("  Növbəti suala keçmək üçün bir düyməyə basın...");
                    }

                    if (!clearedQuiz.getQuestions().empty()) {
                        customQuiz = clearedQuiz;
                        UIManager::showSuccess("Suallar uğurla yeniləndi!");
                    }
                    else {
                        UIManager::showNotice("Yeni sual əlavə edilmədi. Köhnə suallar saxlanıldı.");
                    }
                    UIManager::holdScreen();
                }
            }
            else {
                break;
            }
        }

        QuizDatabase::saveQuizzes(currentList);
        UIManager::showSuccess("Dəyişikliklər verilənlər bazasına həmişəlik yazıldı.");
        UIManager::holdScreen();
    }

    void invokeViewResults() const {
        UIManager::clearWindow();
        UIManager::displayHeader("ÜMUMİ TƏLƏBƏ NƏTİCƏLƏRİ", CLR_ACCENT);

        auto results = QuizDatabase::loadResults();
        if (results.empty()) {
            UIManager::showNotice("Heç bir tələbə nəticəsi tapılmadı.");
        }
        else {
            UIManager::showNotice("  İstifadəçi     | İmtahan             | Bal     | Tarix");
            UIManager::writeLine();
            for (auto& r : results) {
                std::cout << "  " << r.getUsername() << " - "
                    << r.getQuizTitle() << " - "
                    << r.getScore() << "/" << r.getTotal() << " - "
                    << r.getDate() << "\n";
            }
        }
        UIManager::writeLine();
        UIManager::holdScreen();
    }

public:
    AdminManager() {
        string data = JsonParser::loadFileContents("admins.json");

        if (data.empty()) {
            JsonParser::writeToFile("admins.json", "[]");
        }

        fetchRoots();
    }

    bool invokeAdminRegistration() {
        UIManager::clearWindow();
        UIManager::displayHeader("YENİ ADMİN QEYDİYYATI", CLR_ACCENT);

        std::string user = UIManager::requestInput("  Yeni Admin Giriş Adı: ");
        if (user.empty()) {
            UIManager::showError("Admin adı boş ola bilməz.");
            UIManager::holdScreen();
            return false;
        }

        if (verifyExistence(user)) {
            UIManager::showError("Bu admin adı artıq mövcuddur.");
            UIManager::holdScreen();
            return false;
        }

        std::string key1 = UIManager::requestPassword("  Şifrə təyin edin: ");
        std::string key2 = UIManager::requestPassword("  Şifrəni təsdiqləyin: ");

        if (key1 != key2 || key1.empty()) {
            UIManager::showError("Şifrələr uyğun gəlmir və ya boş buraxılıb.");
            UIManager::holdScreen();
            return false;
        }

        rootAccounts.push_back(Admin(user, key1));
        dumpRoots();
        fetchRoots();

        UIManager::showSuccess("Yeni admin ugurla qeydiyyatdan keçdi.");
        return true;
    }

    void invokeQuizCreation() {
        UIManager::clearWindow();
        UIManager::displayHeader("YENİ İMTAHANIN QURULMASI", CLR_ACCENT);

        std::string name = UIManager::requestInput("  İmtahanın (Quiz) Adını təyin edin: ");
        if (name.empty()) {
            UIManager::showError("İmtahan adı boş ola bilməz.");
            UIManager::holdScreen();
            return;
        }

        Quiz customQuiz(QuizDatabase::generateNewId(), name);

        while (true) {
            UIManager::clearWindow();
            UIManager::displayHeader("Sual Əlavə Etmə Rejimi: " + name, CLR_ACCENT);

            std::string content = UIManager::requestInput("  Sual mətni (Yadda saxlayıb çıxmaq üçün BOŞ buraxın): ");
            if (content.empty()) break;

            std::vector<std::string> variantsArray;
            for (int step = 0; step < 4; step++) {
                std::string textVariant = UIManager::requestInput("    Variant (" + std::to_string(step + 1) + "): ");
                variantsArray.push_back(textVariant.empty() ? "[Boş variant sahəsi]" : textVariant);
            }

            UIManager::writeLine();
            UIManager::showNotice("Bu sual üçün DOĞRU olan variantı oxlarla seçib Enter basın:");
            int selectionId = UIManager::arrowMenu(variantsArray);

            customQuiz.appendQuestion(Question(content, variantsArray, selectionId));
            UIManager::showSuccess("Sual cari imtahan blokuna əlavə olundu.");
            UIManager::holdScreen("  Növbəti suala keçmək üçün bir düyməyə basın...");
        }

        if (!customQuiz.getQuestions().empty()) {
            auto currentList = QuizDatabase::loadQuizzes();
            currentList.push_back(customQuiz);
            QuizDatabase::saveQuizzes(currentList);
            UIManager::showSuccess("Bütün məlumatlar verilənlər bazasına yazıldı və sinxronlaşdırıldı.");
        }
        else {
            UIManager::showNotice("İmtahan yaradılmasından imtina edildi (Sual əlavə olunmadı).");
        }
        UIManager::holdScreen();
    }

    bool enterAdminMode() {
        fetchRoots();
        UIManager::clearWindow();

        if (rootAccounts.empty()) {
            UIManager::displayHeader("SİSTEMİN İLKİN QURULMASI", CLR_ACCENT);
            UIManager::showNotice("Sistemdə heç bir admin hesabı tapılmadı.");
            UIManager::showNotice("Zəhmət olmasa ilk administrator hesabını yaradın.");
            UIManager::holdScreen("  Qeydiyyata başlamaq üçün bir düyməyə basın...");

            if (invokeAdminRegistration())
            {
                activeRootSession = rootAccounts.back().getUsername();
                invokeAdminMenu();
                return true;
            }
            return false;
        }

        UIManager::displayHeader("ADMİNİSTRATOR GİRİŞİ", CLR_ACCENT);
        for (int row = 1; row <= 3; row++) {
            std::string user = UIManager::requestInput("  Admin Giriş Adı: ");
            std::string key = UIManager::requestPassword("  Admin Şifrəsi: ");

            if (matchingValidation(user, key)) {
                UIManager::showSuccess("Doğrulama uğurludur. Admin hüquqları aktiv edildi.");
                UIManager::holdScreen();
                activeRootSession = user;

                invokeAdminMenu();
                return true;
            }

            int balance = 3 - row;
            if (balance > 0) {
                UIManager::showError("Giriş məlumatları səhvdir. Qalan cəhd: " + std::to_string(balance));
                UIManager::writeLine();
            }
        }
        return false;
    }

    void invokeAdminMenu() {
        if (activeRootSession.empty()) return;

        while (true) {
            UIManager::clearWindow();
            UIManager::displayHeader("ADMİN KONSOLU [" + activeRootSession + "]", CLR_ACCENT);

            int sechim = UIManager::arrowMenu({
                "Yeni imtahan yarat",
                "İmtahanı yenilə (Redaktə et)",
                "İmtahanı sil",
                "Əlavə yeni admin qeydiyyatdan keçir",
                "Tələbə nəticələrinə bax",
                "Sistemdən çıxış"
                });

            if (sechim == 0) invokeQuizCreation();
            else if (sechim == 1) invokeQuizUpdate();
            else if (sechim == 2) invokeQuizDeletion();
            else if (sechim == 3) invokeAdminRegistration();
            else if (sechim == 4) invokeViewResults();
            else {
                activeRootSession = "";
                break;
            }
        }
    }
};