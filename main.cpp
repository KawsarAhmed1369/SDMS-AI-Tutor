#include "user.h"
#include "utils.h"

#include <iostream>

int main() {
    loadAllData();

    while (true) {
        clearScreen();
        std::cout << "===== SDMS - School Development Management System =====\n";
        std::cout << "1. Login\n";
        std::cout << "0. Exit\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 1);

        if (choice == 1) {
            User* currentUser = loginUser();
            if (currentUser != nullptr) {
                currentUser->showMenu();
            }
        } else if (choice == 0) {
            saveAllData();
            std::cout << "Saving data and exiting system. Goodbye!\n";
            break;
        }
    }

    return 0;
}
