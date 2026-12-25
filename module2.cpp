// ============================================================
//  Module 2 (Member 2): Attendance, Alerts, Notice Board
//  Self-contained: helper functions are private (m2 prefix).
//  Uses logActivity / studentExists / getStudentName from functions.h
// ============================================================
#include "functions.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <ctime>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <limits>

using std::cout;
using std::vector;

// config.h shobar shesh e include kora hoy, jate tar macro std header gulo na bhange.
// Full project e STUDENT_FILE Module 1 er sathe ek-i file. config.h na thakle "students.txt".
#if __has_include("config.h")
#include "config.h"
#define M2_STUDENT_FILE STUDENT_FILE
#define M2_MIN_ATTENDANCE MIN_ATTENDANCE
#define M2_ABSENCE_PATTERN_COUNT ABSENCE_PATTERN_COUNT
#define M2_RISK_MARKS RISK_MARKS
#else
#define M2_STUDENT_FILE "students.txt"
static const double M2_MIN_ATTENDANCE = 75.0;
static const int M2_ABSENCE_PATTERN_COUNT = 3;
static const double M2_RISK_MARKS = 40.0;
#endif

static const char M2_SEP = '|';
static const char* M2_ATTENDANCE_FILE = "attendance.txt";
static const char* M2_NOTICE_FILE = "notices.txt";

struct M2Student {
    string id;
    string name;
    string cls;
    int roll;
};

struct M2Att {
    string date;
    string studentId;
    char status;
};

struct M2Notice {
    int id;
    string dateTime;
    string title;
    string message;
};

static const char* DAY_NAMES[7] = {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"
};

// ---------------- helpers ----------------
static string m2Trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) start++;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) end--;
    return s.substr(start, end - start);
}

static string m2Lower(const string& s) {
    string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

static vector<string> m2Split(const string& line, char sep) {
    vector<string> parts;
    std::stringstream ss(line);
    string item;
    while (std::getline(ss, item, sep)) parts.push_back(item);
    return parts;
}

static int m2ReadInt(int minVal, int maxVal) {
    int x;
    while (true) {
        if (std::cin >> x && x >= minVal && x <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return x;
        }
        if (std::cin.eof()) return minVal;
        cout << "Thik number dao (" << minVal << "-" << maxVal << "): ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static bool m2YesNo(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        if (!std::getline(std::cin, line)) return false;
        string v = m2Lower(m2Trim(line));
        if (v == "y" || v == "yes") return true;
        if (v == "n" || v == "no") return false;
        cout << "Shudhu y ba n likho.\n";
    }
}

static string m2ReadLine(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        if (!std::getline(std::cin, line)) return "";
        line = m2Trim(line);
        if (!line.empty()) return line;
        cout << "Khali rakha jabe na.\n";
    }
}

static string m2Timestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
    std::tm* tp = std::localtime(&now);
    if (tp) tmBuf = *tp;
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf);
    return string(buf);
}

static string m2Today() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
    std::tm* tp = std::localtime(&now);
    if (tp) tmBuf = *tp;
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmBuf);
    return string(buf);
}

static bool m2ValidDate(const string& d) {
    if (d.length() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (d[i] < '0' || d[i] > '9') return false;
    }
    int y = std::atoi(d.substr(0, 4).c_str());
    int m = std::atoi(d.substr(5, 2).c_str());
    int day = std::atoi(d.substr(8, 2).c_str());
    if (y < 2000 || m < 1 || m > 12 || day < 1) return false;
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (leap) days[1] = 29;
    return day <= days[m - 1];
}

static int m2Weekday(const string& d) {
    if (!m2ValidDate(d)) return 0;
    int y = std::atoi(d.substr(0, 4).c_str());
    int m = std::atoi(d.substr(5, 2).c_str());
    int day = std::atoi(d.substr(8, 2).c_str());
    static int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y = y - 1;
    int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + day) % 7;
    return (w < 0) ? (w + 7) : w;
}

static string m2Fmt(double value, int digits) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(digits) << value;
    return oss.str();
}

static string m2ClassText(int c) {
    if (c < 0) c = 0;
    string s = std::to_string(c);
    if (s.length() < 2) s = "0" + s;
    return s;
}

static string m2NoPipe(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == M2_SEP) s[i] = '/';
    return s;
}

static char m2ReadPA(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        if (!std::getline(std::cin, line)) return 'A';
        line = m2Lower(m2Trim(line));
        if (line == "p") return 'P';
        if (line == "a") return 'A';
        cout << "Shudhu p (present) ba a (absent) likho.\n";
    }
}

// ---------------- data load / save ----------------
static vector<M2Student> loadStudents() {
    vector<M2Student> list;
    std::ifstream file(M2_STUDENT_FILE);
    if (!file.is_open()) return list;
    string line;
    while (std::getline(file, line)) {
        line = m2Trim(line);
        if (line.empty()) continue;
        vector<string> p = m2Split(line, M2_SEP);
        if (p.size() < 4) continue;
        M2Student s;
        s.id = m2Trim(p[0]);
        s.name = m2Trim(p[1]);
        s.cls = m2Trim(p[2]);
        s.roll = std::atoi(m2Trim(p[3]).c_str());
        list.push_back(s);
    }
    return list;
}

static vector<M2Att> loadAttendance() {
    vector<M2Att> list;
    std::ifstream file(M2_ATTENDANCE_FILE);
    if (!file.is_open()) return list;
    string line;
    while (std::getline(file, line)) {
        line = m2Trim(line);
        if (line.empty()) continue;
        vector<string> p = m2Split(line, M2_SEP);
        if (p.size() != 3) continue;
        string st = m2Lower(m2Trim(p[2]));
        if (st != "p" && st != "a") continue;
        M2Att a;
        a.date = m2Trim(p[0]);
        a.studentId = m2Trim(p[1]);
        a.status = (st == "p") ? 'P' : 'A';
        list.push_back(a);
    }
    return list;
}

static void saveAttendance(const vector<M2Att>& list) {
    std::ofstream file(M2_ATTENDANCE_FILE);
    if (!file.is_open()) {
        cout << "Attendance file save kora jayni.\n";
        return;
    }
    for (size_t i = 0; i < list.size(); i++)
        file << list[i].date << M2_SEP << list[i].studentId << M2_SEP << list[i].status << "\n";
}

static vector<M2Notice> loadNotices() {
    vector<M2Notice> list;
    std::ifstream file(M2_NOTICE_FILE);
    if (!file.is_open()) return list;
    string line;
    while (std::getline(file, line)) {
        line = m2Trim(line);
        if (line.empty()) continue;
        vector<string> p = m2Split(line, M2_SEP);
        if (p.size() != 4) continue;
        M2Notice n;
        n.id = std::atoi(m2Trim(p[0]).c_str());
        n.dateTime = m2Trim(p[1]);
        n.title = m2Trim(p[2]);
        n.message = m2Trim(p[3]);
        list.push_back(n);
    }
    return list;
}

static void countAttendance(const vector<M2Att>& records, const string& id,
                            int& total, int& present) {
    total = 0;
    present = 0;
    for (size_t i = 0; i < records.size(); i++) {
        if (records[i].studentId == id) {
            total++;
            if (records[i].status == 'P') present++;
        }
    }
}

// ---------------- public functions ----------------
void takeAttendance(string teacherId) {
    cout << "\n===== Take Attendance =====\n";
    cout << "Enter Class (1-12): ";
    int c = m2ReadInt(1, 12);
    string classStr = m2ClassText(c);

    vector<M2Student> all = loadStudents();
    vector<M2Student> list;
    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].cls == classStr || all[i].cls == std::to_string(c))
            list.push_back(all[i]);
    }
    if (list.empty()) {
        cout << "Class " << classStr << " e kono student nai.\n";
        return;
    }

    std::sort(list.begin(), list.end(), [](const M2Student& a, const M2Student& b) {
        return a.roll < b.roll;
    });

    string date = m2Today();
    if (!m2YesNo("Aajker date (" + date + ") use korbe? (y/n): ")) {
        while (true) {
            date = m2Trim(m2ReadLine("Date likho (YYYY-MM-DD): "));
            if (date.empty()) { cout << "Cancel kora holo.\n"; return; }
            if (!m2ValidDate(date)) cout << "Date thik nai.\n";
            else if (date > m2Today()) cout << "Future date deya jabe na.\n";
            else break;
        }
    }

    vector<M2Att> old = loadAttendance();
    vector<M2Att> keep;
    bool alreadyTaken = false;
    for (size_t i = 0; i < old.size(); i++) {
        bool sameClass = false;
        if (old[i].date == date) {
            for (size_t j = 0; j < list.size(); j++) {
                if (list[j].id == old[i].studentId) { sameClass = true; break; }
            }
        }
        if (sameClass) alreadyTaken = true;
        else keep.push_back(old[i]);
    }

    if (alreadyTaken) {
        cout << "Ai date e ai class-er attendance ager e neya hoyeche.\n";
        if (!m2YesNo("Abar niye purano ta bad dibe? (y/n): ")) {
            cout << "Cancel kora holo.\n";
            return;
        }
    }

    cout << "\nClass " << classStr << " | Date: " << date
         << " (" << DAY_NAMES[m2Weekday(date)] << ")\n";
    cout << "--------------------------------------------\n";

    int presentCount = 0, absentCount = 0;
    for (size_t i = 0; i < list.size(); i++) {
        cout << "Roll " << list[i].roll << " - " << list[i].name
             << " (" << list[i].id << ")\n";
        char st = m2ReadPA("   Present/Absent (p/a): ");
        M2Att a;
        a.date = date;
        a.studentId = list[i].id;
        a.status = st;
        keep.push_back(a);
        if (st == 'P') presentCount++; else absentCount++;
    }

    saveAttendance(keep);
    logActivity(teacherId, "Took attendance for class " + classStr + " on " + date);
    cout << "\nAttendance save hoyeche. Present: " << presentCount
         << ", Absent: " << absentCount << "\n";
}

void viewAttendance(string studentId) {
    if (!studentExists(studentId)) {
        cout << "Student pawa jayni.\n";
        return;
    }
    cout << "\n===== Attendance =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n\n";

    vector<M2Att> records = loadAttendance();
    int total = 0, present = 0;

    cout << std::left << std::setw(14) << "Date"
         << std::setw(14) << "Day" << "Status\n";
    cout << "------------------------------------\n";
    for (size_t i = 0; i < records.size(); i++) {
        if (records[i].studentId != studentId) continue;
        cout << std::left << std::setw(14) << records[i].date
             << std::setw(14) << DAY_NAMES[m2Weekday(records[i].date)]
             << (records[i].status == 'P' ? "Present" : "Absent") << "\n";
        total++;
        if (records[i].status == 'P') present++;
    }
    cout << "------------------------------------\n";

    if (total == 0) {
        cout << "Ekhono kono attendance record nai.\n";
        return;
    }
    cout << "Total class : " << total << "\n";
    cout << "Present     : " << present << "\n";
    cout << "Absent      : " << (total - present) << "\n";
    cout << "Percentage  : " << m2Fmt(present * 100.0 / total, 2) << "%\n";
}

double getAttendancePercent(string studentId) {
    int total, present;
    countAttendance(loadAttendance(), studentId, total, present);
    if (total == 0) return 100.0;
    return present * 100.0 / total;
}

void showAttendanceAlert(string studentId) {
    if (!studentExists(studentId)) {
        cout << "Student pawa jayni.\n";
        return;
    }
    cout << "\n===== Attendance Alert =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n\n";

    int total, present;
    countAttendance(loadAttendance(), studentId, total, present);
    if (total == 0) {
        cout << "Ekhono kono attendance record nai.\n";
        return;
    }

    double percent = present * 100.0 / total;
    cout << "Total class      : " << total << "\n";
    cout << "Present          : " << present << "\n";
    cout << "Attendance       : " << m2Fmt(percent, 2) << "% (minimum "
         << m2Fmt(M2_MIN_ATTENDANCE, 0) << "%)\n\n";

    if (percent < M2_MIN_ATTENDANCE) {
        double denom = 100.0 - M2_MIN_ATTENDANCE;
        int need = 1;
        if (denom > 0.0) {
            double x = (M2_MIN_ATTENDANCE * total - 100.0 * present) / denom;
            need = static_cast<int>(std::ceil(x - 1e-6));
            if (need < 1) need = 1;
        }
        cout << "*** WARNING: Attendance " << m2Fmt(M2_MIN_ATTENDANCE, 0) << "% er niche! ***\n";
        cout << "Ar kono class miss kora jabe na (0 ti).\n";
        cout << "Porpor " << need << " ti class present thakle abar "
             << m2Fmt(M2_MIN_ATTENDANCE, 0) << "% hobe.\n";
    } else {
        int canMiss = 0;
        double y = present * 100.0 / M2_MIN_ATTENDANCE - total;
        canMiss = static_cast<int>(std::floor(y + 1e-6));
        if (canMiss < 0) canMiss = 0;
        cout << "Status: Thik ache.\n";
        cout << "Aro " << canMiss << " ti class miss korte paro, tao "
             << m2Fmt(M2_MIN_ATTENDANCE, 0) << "% er upore thakbe.\n";
    }
}

void detectAbsencePattern() {
    cout << "\n===== Absence Pattern =====\n";
    cout << "(Ek-i weekday te " << M2_ABSENCE_PATTERN_COUNT
         << " bar ba beshi absent hole dekhano hobe)\n\n";

    vector<M2Student> students = loadStudents();
    vector<M2Att> records = loadAttendance();

    cout << std::left << std::setw(16) << "Student ID"
         << std::setw(25) << "Name"
         << std::setw(14) << "Weekday" << "Absent\n";
    cout << "--------------------------------------------------------------\n";

    int found = 0;
    for (size_t i = 0; i < students.size(); i++) {
        int count[7] = {0, 0, 0, 0, 0, 0, 0};
        for (size_t j = 0; j < records.size(); j++) {
            if (records[j].studentId == students[i].id && records[j].status == 'A')
                count[m2Weekday(records[j].date)]++;
        }
        for (int d = 0; d < 7; d++) {
            if (count[d] >= M2_ABSENCE_PATTERN_COUNT) {
                cout << std::left << std::setw(16) << students[i].id
                     << std::setw(25) << students[i].name
                     << std::setw(14) << DAY_NAMES[d]
                     << count[d] << "\n";
                found++;
            }
        }
    }
    cout << "--------------------------------------------------------------\n";
    if (found == 0) cout << "Kono absence pattern pawa jayni.\n";
    else cout << found << " ti pattern pawa gese.\n";
}

void showEarlyWarning() {
    cout << "\n===== Early Academic Warning =====\n";
    cout << "(AT RISK = attendance < " << m2Fmt(M2_MIN_ATTENDANCE, 0) << "% and average marks < "
         << m2Fmt(M2_RISK_MARKS, 0) << ")\n\n";

    vector<M2Student> students = loadStudents();
    struct M2WarningRow {
        string id;
        string name;
        string cls;
        string term;
        double attPct;
        double avg;
        string status;
        string mentor;
    };
    vector<M2WarningRow> atRiskList;
    vector<M2WarningRow> watchList;

    for (size_t i = 0; i < students.size(); i++) {
        double attPct = 0.0;
        int classes = 0;
        double avg = -1.0;
        string examName;
        string termName;
        string status = getStudentRiskDetails(students[i].id, attPct, classes, avg, examName, termName);
        if (status != "AT RISK" && status != "Watch") continue;

        M2WarningRow row;
        row.id = students[i].id;
        row.name = students[i].name;
        row.cls = students[i].cls;
        row.term = termName;
        row.attPct = attPct;
        row.avg = avg;
        row.status = status;
        string mName = getMentorNameForStudent(students[i].id);
        row.mentor = mName.empty() ? "-" : mName;

        if (status == "AT RISK") atRiskList.push_back(row);
        else watchList.push_back(row);
    }

    cout << std::left << std::setw(14) << "ID"
         << std::setw(20) << "Name"
         << std::setw(7) << "Class"
         << std::setw(13) << "Term"
         << std::setw(12) << "Attendance"
         << std::setw(11) << "Avg Marks"
         << std::setw(10) << "Status"
         << "Mentor\n";
    cout << "----------------------------------------------------------------------------------------------------\n";

    vector<M2WarningRow> combined = atRiskList;
    combined.insert(combined.end(), watchList.begin(), watchList.end());
    for (size_t i = 0; i < combined.size(); i++) {
        cout << std::left << std::setw(14) << combined[i].id
             << std::setw(20) << combined[i].name
             << std::setw(7) << combined[i].cls
             << std::setw(13) << combined[i].term
             << std::setw(12) << (m2Fmt(combined[i].attPct, 1) + "%")
             << std::setw(11) << (combined[i].avg >= 0.0 ? m2Fmt(combined[i].avg, 1) : string("N/A"))
             << std::setw(10) << combined[i].status
             << combined[i].mentor << "\n";
    }
    cout << "----------------------------------------------------------------------------------------------------\n";
    cout << "AT RISK: " << atRiskList.size() << " | Watch: " << watchList.size() << "\n";
    if (combined.empty()) cout << "No student currently has an academic warning.\n";
}

void postNotice() {
    cout << "\n===== Post Notice =====\n";
    string title = m2NoPipe(m2ReadLine("Notice title: "));
    string message = m2NoPipe(m2ReadLine("Notice message: "));

    vector<M2Notice> list = loadNotices();
    int maxId = 0;
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].id > maxId) maxId = list[i].id;
    int newId = maxId + 1;

    std::ofstream file(M2_NOTICE_FILE, std::ios::app);
    if (!file.is_open()) {
        cout << "notices.txt file khola jayni.\n";
        return;
    }
    file << newId << M2_SEP << m2Timestamp() << M2_SEP << title << M2_SEP << message << "\n";
    file.close();

    logActivity("admin", "Posted notice #" + std::to_string(newId));
    cout << "\nNotice #" << newId << " post hoyeche!\n";
}

void viewNotice() {
    cout << "\n===== Notice Board =====\n";
    vector<M2Notice> list = loadNotices();
    if (list.empty()) {
        cout << "Kono notice nai.\n";
        return;
    }
    for (int i = static_cast<int>(list.size()) - 1; i >= 0; i--) {
        cout << "\n[#" << list[i].id << "] " << list[i].title << "\n";
        cout << "Posted: " << list[i].dateTime << "\n";
        cout << list[i].message << "\n";
        cout << "----------------------------------------------\n";
    }
    cout << "Total notice: " << list.size() << "\n";
}
