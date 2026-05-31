#include <windows.h>
#include "quiz.h"
#include "ui.h"
#include "student.h"
#include "admin.h"
#include <iostream>

using namespace std;

int main() {
    SetConsoleTitleA("Imtahan Sistemi");

    StudentManager clientService;
    AdminManager securityService;

    while (true) {
        UIManager::clearWindow();
        UIManager::displayHeader("ƏSAS GİRİŞ PANElİ", CLR_PRIMARY);

        int primarySelection = UIManager::arrowMenu({
            "Tələbə Girişi",
            "Yeni Profil Yarat (Qeydiyyat)",
            "Admin Idareetmə Paneli",
            "Yeni Admin Yarat",
            "Sistemdən Çıxış"
            });

        if (primarySelection == 0) {
            if (clientService.authenticateAccount()) {
                clientService.openPanel();
            }
        }
        else if (primarySelection == 1) {
            if (clientService.registerAccount()) {
                clientService.openPanel();
            }
        }
        else if (primarySelection == 2) {
            if (securityService.enterAdminMode()) {
                while (true) {
                    UIManager::clearWindow();
                    UIManager::displayHeader("ADMINISTRATOR SAHƏSI", CLR_ACCENT);

                    int subMenuSelection = UIManager::arrowMenu({
                        "Yeni Imtahan (Quiz) Yarat",
                        "Mövcud Imtahanlara Baxış",
                        "Admin Panelindən Cıxış"
                        });

                    if (subMenuSelection == 0) {
                        securityService.invokeQuizCreation();
                    }
                    else if (subMenuSelection == 1) {
                        UIManager::clearWindow();
                        UIManager::displayHeader("SISTEMIN AUDIT HESABATI", CLR_ACCENT);
                        auto dataSet = QuizDatabase::loadQuizzes();
                        if (dataSet.empty()) {
                            UIManager::showNotice("Sistemdə aktiv imtahan tapılmadı.");
                        }
                        else {
                            for (const auto& record : dataSet) {
                                UIManager::writeLine("   => ID: " + to_string(record.getId()) + " | Imtahan Adı: " + record.getTitle());
                            }
                        }
                        UIManager::holdScreen();
                    }
                    else {
                        break;
                    }
                }
            }
        }
        else if (primarySelection == 3) {
            securityService.invokeAdminRegistration();
        }
        else if (primarySelection == 4) {
            UIManager::clearWindow();
            UIManager::displayHeader("SESSIYA BAĞLANDI", CLR_WARNING);
            UIManager::writeLine("  Sistemdəki bütün lokal resurslar uğurla azad edildi.");
            UIManager::writeLine("  Istifadə etdiyiniz üçün təşəkkürlər!");
            UIManager::writeLine();
            break;
        }
    }

    return 0;
}
