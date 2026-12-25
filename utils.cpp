#include "utils.h"

#include <iostream>
#include <ctime>
#include <cctype>
#include <cstdlib>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

std::vector<std::string> splitLine(const std::string& line, char sep) {
    std::vector<std::string> tokens;
    std::string token;
    for (char ch : line) {
        if (ch == sep) {
            tokens.push_back(token);
            token.clear();
        } else {
            token += ch;
        }
    }
    tokens.push_back(token);
    return tokens;
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string toLower(const std::string& s) {
    std::string result = s;
    for (char& ch : result) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

std::string currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", localTime);
    return std::string(buffer);
}

std::string currentYear() {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y", localTime);
    return std::string(buffer);
}

int readInt(int minVal, int maxVal) {
    int value;
    while (true) {
        if (std::cin >> value) {
            std::string remainder;
            std::getline(std::cin, remainder);
            if (trim(remainder).empty() && value >= minVal && value <= maxVal) {
                return value;
            }
            std::cout << "Invalid input. Please enter a number between " << minVal << " and " << maxVal << ": ";
        } else {
            if (std::cin.eof()) {
                return minVal;
            }
            std::cin.clear();
            std::string discard;
            std::getline(std::cin, discard);
            std::cout << "Invalid input. Please enter a valid number: ";
        }
    }
}

std::string readLineNonEmpty(const std::string& prompt) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return "";
        }
        line = trim(line);
        if (line.empty()) {
            std::cout << "Input cannot be empty. Please try again.\n";
            continue;
        }
        if (containsSeparator(line)) {
            std::cout << "Input cannot contain the '|' character. Please try again.\n";
            continue;
        }
        return line;
    }
}

bool readYesNo(const std::string& prompt) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        line = trim(line);
        if (line == "y" || line == "Y") {
            return true;
        }
        if (line == "n" || line == "N") {
            return false;
        }
        std::cout << "Please enter 'y' for yes or 'n' for no: ";
    }
}

std::string readPhone(const std::string& prompt) {
    std::string phone;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, phone)) {
            return "";
        }
        phone = trim(phone);
        if (isValidPhone(phone)) {
            return phone;
        }
        std::cout << "Invalid phone number. Must be 11 digits starting with 01.\n";
    }
}

std::string readName(const std::string& prompt) {
    std::string name;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, name)) {
            return "";
        }
        name = trim(name);
        if (isValidName(name)) {
            return name;
        }
        std::cout << "Invalid name. Letters and spaces only, cannot be empty.\n";
    }
}

std::string maskedPasswordInput(const std::string& prompt) {
    std::cout << prompt;
    std::cout.flush();
    std::string password;
#ifdef _WIN32
    while (true) {
        int ch = _getch();
        if (ch == 13 || ch == 10) {
            std::cout << "\n";
            break;
        } else if (ch == 8) {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b";
                std::cout.flush();
            }
        } else if (ch == 0 || ch == 224) {
            _getch();
        } else if (ch >= 32 && ch <= 126) {
            password.push_back(static_cast<char>(ch));
            std::cout << '*';
            std::cout.flush();
        }
    }
#else
    struct termios oldSettings;
    struct termios newSettings;
    if (tcgetattr(STDIN_FILENO, &oldSettings) != 0) {
        std::getline(std::cin, password);
        return password;
    }
    newSettings = oldSettings;
    newSettings.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);

    while (true) {
        int ch = getchar();
        if (ch == '\n' || ch == '\r') {
            std::cout << "\n";
            break;
        } else if (ch == 127 || ch == 8) {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b";
                std::cout.flush();
            }
        } else if (ch >= 32 && ch <= 126) {
            password.push_back(static_cast<char>(ch));
            std::cout << '*';
            std::cout.flush();
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
#endif
    return password;
}

void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void pauseScreen() {
    std::cout << "\nPress Enter to continue...";
    std::cout.flush();
    std::string line;
    std::getline(std::cin, line);
}

std::string hashPassword(const std::string& id, const std::string& password) {
    std::string combined = id + password;
    unsigned long long hashValue = 5381ULL;
    for (char ch : combined) {
        hashValue = ((hashValue << 5) + hashValue) + static_cast<unsigned char>(ch);
    }
    return std::to_string(hashValue);
}

bool isStrongPassword(const std::string& password) {
    if (password.length() < 6) {
        return false;
    }
    bool hasLetter = false;
    bool hasDigit = false;
    for (char ch : password) {
        if (ch == '|' || ch == ' ' || ch == '\t') {
            return false;
        }
        if (isalpha(static_cast<unsigned char>(ch))) {
            hasLetter = true;
        }
        if (isdigit(static_cast<unsigned char>(ch))) {
            hasDigit = true;
        }
    }
    return hasLetter && hasDigit;
}

bool isValidName(const std::string& name) {
    if (name.empty()) {
        return false;
    }
    bool hasLetter = false;
    for (char ch : name) {
        if (isalpha(static_cast<unsigned char>(ch))) {
            hasLetter = true;
        } else if (ch != ' ') {
            return false;
        }
    }
    return hasLetter;
}

bool isValidPhone(const std::string& phone) {
    if (phone.length() != 11) {
        return false;
    }
    if (phone[0] != '0' || phone[1] != '1') {
        return false;
    }
    for (char ch : phone) {
        if (!isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

bool containsSeparator(const std::string& s) {
    return s.find('|') != std::string::npos;
}

