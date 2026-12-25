#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

std::vector<std::string> splitLine(const std::string& line, char sep);
std::string trim(const std::string& s);
std::string toLower(const std::string& s);
std::string currentTimestamp();
std::string currentYear();

int readInt(int minVal, int maxVal);
std::string readLineNonEmpty(const std::string& prompt);
bool readYesNo(const std::string& prompt);
std::string readPhone(const std::string& prompt);
std::string readName(const std::string& prompt);

std::string maskedPasswordInput(const std::string& prompt);
void clearScreen();
void pauseScreen();

std::string hashPassword(const std::string& id, const std::string& password);
bool isStrongPassword(const std::string& password);
bool isValidName(const std::string& name);
bool isValidPhone(const std::string& phone);
bool containsSeparator(const std::string& s);

#endif

