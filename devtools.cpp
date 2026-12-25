#include "devtools.h"
#include "config.h"
#include "utils.h"

#include <cctype>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

bool devParseDate(const std::string& text, int& y, int& m, int& d) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    for (size_t i = 0; i < text.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    y = std::atoi(text.substr(0, 4).c_str());
    m = std::atoi(text.substr(5, 2).c_str());
    d = std::atoi(text.substr(8, 2).c_str());
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) {
        return false;
    }
    static const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) {
        maxDay = 29;
    }
    return d <= maxDay;
}

bool devIsValidDate(const std::string& text) {
    int y = 0, m = 0, d = 0;
    return devParseDate(text, y, m, d);
}

static int devDaysFromCivil(int y, int m, int d) {
    if (m <= 2) {
        y -= 1;
    }
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int mp = (m + 9) % 12;
    int doy = (153 * mp + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void devCivilFromDays(int z, int& y, int& m, int& d) {
    z += 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    if (m <= 2) {
        y += 1;
    }
}

bool devDateToDays(const std::string& text, int& days) {
    int y = 0, m = 0, d = 0;
    if (!devParseDate(text, y, m, d)) {
        return false;
    }
    days = devDaysFromCivil(y, m, d);
    return true;
}

std::string devDaysToDate(int days) {
    int y = 0, m = 0, d = 0;
    devCivilFromDays(days, y, m, d);
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << y << "-"
        << std::setw(2) << std::setfill('0') << m << "-"
        << std::setw(2) << std::setfill('0') << d;
    return oss.str();
}

int devDaysBetween(const std::string& startDate, const std::string& endDate) {
    int d1 = 0, d2 = 0;
    if (!devDateToDays(startDate, d1) || !devDateToDays(endDate, d2)) {
        return 0;
    }
    return d2 - d1;
}

std::string devAddDays(const std::string& dateStr, int daysToAdd) {
    int d = 0;
    if (!devDateToDays(dateStr, d)) {
        return dateStr;
    }
    return devDaysToDate(d + daysToAdd);
}

std::string devToday() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    char buffer[16] = "2000-01-01";
    if (local != nullptr) {
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    }
    return std::string(buffer);
}

int devWeekdayIndex(const std::string& dateStr) {
    int y = 0, m = 0, d = 0;
    if (!devParseDate(dateStr, y, m, d)) {
        return 0;
    }
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) {
        y -= 1;
    }
    int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
    return (w < 0) ? (w + 7) : w;
}

std::string devWeekdayName(const std::string& dateStr) {
    const std::vector<std::string>& days = devWeekdays();
    int idx = devWeekdayIndex(dateStr);
    if (idx < 0 || idx >= static_cast<int>(days.size())) {
        return "Unknown";
    }
    return days[idx];
}

bool devIsValidTime(const std::string& text) {
    if (text.size() != 5 || text[2] != ':') {
        return false;
    }
    if (!std::isdigit(static_cast<unsigned char>(text[0])) ||
        !std::isdigit(static_cast<unsigned char>(text[1])) ||
        !std::isdigit(static_cast<unsigned char>(text[3])) ||
        !std::isdigit(static_cast<unsigned char>(text[4]))) {
        return false;
    }
    int hh = std::atoi(text.substr(0, 2).c_str());
    int mm = std::atoi(text.substr(3, 2).c_str());
    return hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59;
}

int devTimeToMinutes(const std::string& text) {
    if (!devIsValidTime(text)) {
        return -1;
    }
    int hh = std::atoi(text.substr(0, 2).c_str());
    int mm = std::atoi(text.substr(3, 2).c_str());
    return hh * 60 + mm;
}

const std::vector<std::string>& devTalentCategories() {
    static const std::vector<std::string> list = {
        "Sports", "Arts", "Music", "Science", "Debate", "Other"
    };
    return list;
}

const std::vector<std::string>& devTalentLevels() {
    static const std::vector<std::string> list = {
        "School", "District", "National"
    };
    return list;
}

int devTalentPoints(const std::string& level) {
    if (level == "School") {
        return TALENT_POINT_SCHOOL;
    }
    if (level == "District") {
        return TALENT_POINT_DISTRICT;
    }
    if (level == "National") {
        return TALENT_POINT_NATIONAL;
    }
    return 0;
}

const std::vector<std::string>& devEventTypes() {
    static const std::vector<std::string> list = {
        "Sports", "Cultural", "Academic"
    };
    return list;
}

const std::vector<std::string>& devStudentEventRoles() {
    static const std::vector<std::string> list = {
        "Performer", "Host", "Volunteer"
    };
    return list;
}

const std::vector<std::string>& devTeacherEventRoles() {
    static const std::vector<std::string> list = {
        "Organizer", "Judge", "Coordinator"
    };
    return list;
}

const std::vector<std::string>& devWeekdays() {
    static const std::vector<std::string> list = {
        "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    };
    return list;
}

std::vector<std::string> devReadLines(const std::string& fileName) {
    std::vector<std::string> lines;
    std::ifstream in(fileName.c_str());
    if (!in.is_open()) {
        return lines;
    }
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    return lines;
}

bool devWriteLines(const std::string& fileName, const std::vector<std::string>& lines) {
    std::string tmpName = fileName + ".tmp";
    {
        std::ofstream out(tmpName.c_str());
        if (!out.is_open()) {
            return false;
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            out << lines[i] << "\n";
        }
        out.flush();
        if (!out) {
            return false;
        }
    }
    if (std::rename(tmpName.c_str(), fileName.c_str()) != 0) {
        std::remove(fileName.c_str());
        return std::rename(tmpName.c_str(), fileName.c_str()) == 0;
    }
    return true;
}

bool devParseInt(const std::string& text, int& out) {
    if (text.empty()) {
        return false;
    }
    char* end = nullptr;
    long long val = std::strtoll(text.c_str(), &end, 10);
    if (*end != '\0') {
        return false;
    }
    if (val < INT_MIN || val > INT_MAX) {
        return false;
    }
    out = static_cast<int>(val);
    return true;
}

bool devParseDouble(const std::string& text, double& out) {
    if (text.empty()) {
        return false;
    }
    char* end = nullptr;
    double val = std::strtod(text.c_str(), &end);
    if (*end != '\0') {
        return false;
    }
    out = val;
    return true;
}

std::string devFmtDouble(double val, int places) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(places) << val;
    return oss.str();
}

std::string devNextPrefixedId(const std::vector<std::string>& existingIds, const std::string& prefix, int width) {
    int maxNum = 0;
    for (size_t i = 0; i < existingIds.size(); ++i) {
        const std::string& id = existingIds[i];
        if (id.size() > prefix.size() && id.substr(0, prefix.size()) == prefix) {
            int num = 0;
            if (devParseInt(id.substr(prefix.size()), num) && num > maxNum) {
                maxNum = num;
            }
        }
    }
    std::ostringstream oss;
    oss << prefix << std::setw(width) << std::setfill('0') << (maxNum + 1);
    return oss.str();
}

std::string devReadBoundedLine(const std::string& prompt, size_t maxLen) {
    while (true) {
        std::string s = readLineNonEmpty(prompt);
        if (s.empty()) {
            return "";
        }
        if (s.size() > maxLen) {
            std::cout << "Input too long (maximum " << maxLen << " characters). Please try again.\n";
            continue;
        }
        return s;
    }
}

std::string devReadDate(const std::string& prompt, bool allowFuture, bool allowPast) {
    std::string today = devToday();
    while (true) {
        std::string d = readLineNonEmpty(prompt);
        if (d.empty()) {
            return today;
        }
        if (!devIsValidDate(d)) {
            std::cout << "Invalid date. Use YYYY-MM-DD (example: 2026-12-31).\n";
            continue;
        }
        if (!allowFuture && d > today) {
            std::cout << "Date cannot be in the future (today is " << today << ").\n";
            continue;
        }
        if (!allowPast && d < today) {
            std::cout << "Date cannot be in the past (today is " << today << ").\n";
            continue;
        }
        return d;
    }
}

std::string devReadTime(const std::string& prompt) {
    while (true) {
        std::string t = readLineNonEmpty(prompt);
        if (t.empty()) {
            return "00:00";
        }
        if (!devIsValidTime(t)) {
            std::cout << "Invalid time. Use 24-hour HH:MM format (example: 09:30 or 14:15).\n";
            continue;
        }
        return t;
    }
}

int devChooseFromList(const std::string& title, const std::vector<std::string>& items) {
    std::cout << title << "\n";
    for (size_t i = 0; i < items.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    std::cout << "Enter choice (1-" << items.size() << "): ";
    int choice = readInt(1, static_cast<int>(items.size()));
    return choice - 1;
}
