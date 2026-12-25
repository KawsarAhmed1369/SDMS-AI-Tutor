#include "functions.h"
#include "config.h"
#include "utils.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using std::cout;
using std::vector;

static const int M3_SUBJECTS = 5;
static const char* const M3_SUBJECT_NAMES[M3_SUBJECTS] = {
    "Mathematics", "English", "Physics", "Chemistry", "ICT"
};
static const int M3_PASS_MARK = 33;
static const int M3_MAX_AMOUNT = 1000000;

struct M3Student {
    string id;
    string name;
    int cls;
};

struct M3Result {
    string id;
    string exam;
    int marks[M3_SUBJECTS];
};

struct M3Fee {
    string id;
    int total;
    int paid;
    string dueDate;
};

struct M3Row {
    string id;
    string name;
    int marks[M3_SUBJECTS];
    int total;
    double avg;
    double gpa;
    bool fail;
};

struct M3FeeCalc {
    int due;
    int lateDays;
    int lateFee;
    int payable;
};

struct M3FlagGuard {
    std::ostream& stream;
    std::ios::fmtflags saved;
    explicit M3FlagGuard(std::ostream& s) : stream(s), saved(s.flags()) {}
    ~M3FlagGuard() { stream.flags(saved); }
};

static string m3Fmt(double value, int places) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(places) << value;
    return out.str();
}

static bool m3ParseInt(const string& text, int& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    long long value = std::strtoll(text.c_str(), &end, 10);
    if (*end != '\0') return false;
    if (value < INT_MIN || value > INT_MAX) return false;
    out = static_cast<int>(value);
    return true;
}

static vector<string> m3ReadLines(const string& fileName) {
    vector<string> lines;
    std::ifstream in(fileName.c_str());
    string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

static bool m3WriteLines(const string& fileName, const vector<string>& lines) {
    string tmpName = fileName + ".tmp";
    {
        std::ofstream out(tmpName.c_str());
        if (!out) return false;
        for (size_t i = 0; i < lines.size(); i++) out << lines[i] << "\n";
        out.flush();
        if (!out) return false;
    }
    if (std::rename(tmpName.c_str(), fileName.c_str()) != 0) {
        std::remove(fileName.c_str());
        return std::rename(tmpName.c_str(), fileName.c_str()) == 0;
    }
    return true;
}

static vector<M3Student> m3LoadStudents() {
    vector<M3Student> list;
    vector<string> lines = m3ReadLines(STUDENT_FILE);
    for (size_t i = 0; i < lines.size(); i++) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() < 3) continue;
        M3Student s;
        s.id = trim(f[0]);
        s.name = trim(f[1]);
        s.cls = std::atoi(trim(f[2]).c_str());
        list.push_back(s);
    }
    return list;
}

static vector<M3Result> m3LoadResults() {
    vector<M3Result> list;
    vector<string> lines = m3ReadLines(RESULT_FILE);
    for (size_t i = 0; i < lines.size(); i++) {
        vector<string> f = splitLine(lines[i], SEP);
        M3Result r;
        int offset = 0;
        if (f.size() == static_cast<size_t>(1 + M3_SUBJECTS)) {
            r.id = trim(f[0]);
            r.exam = "Mid";
            offset = 1;
        } else if (f.size() == static_cast<size_t>(2 + M3_SUBJECTS)) {
            r.id = trim(f[0]);
            r.exam = trim(f[1]);
            if (r.exam != "Mid" && r.exam != "Final") continue;
            offset = 2;
        } else {
            continue;
        }
        bool ok = true;
        for (int j = 0; j < M3_SUBJECTS; j++) {
            int mark = 0;
            if (!m3ParseInt(trim(f[j + offset]), mark) || mark < 0 || mark > 100) {
                ok = false;
                break;
            }
            r.marks[j] = mark;
        }
        if (ok) list.push_back(r);
    }
    return list;
}

static bool m3SaveResults(const vector<M3Result>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); i++) {
        std::ostringstream out;
        out << list[i].id << SEP << list[i].exam;
        for (int j = 0; j < M3_SUBJECTS; j++) out << SEP << list[i].marks[j];
        lines.push_back(out.str());
    }
    return m3WriteLines(RESULT_FILE, lines);
}

static vector<M3Fee> m3LoadFees() {
    vector<M3Fee> list;
    vector<string> lines = m3ReadLines(FEE_FILE);
    for (size_t i = 0; i < lines.size(); i++) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 4) continue;
        M3Fee fee;
        fee.id = trim(f[0]);
        fee.dueDate = trim(f[3]);
        if (!m3ParseInt(trim(f[1]), fee.total) || !m3ParseInt(trim(f[2]), fee.paid)) continue;
        if (fee.total < 0 || fee.paid < 0) continue;
        list.push_back(fee);
    }
    return list;
}

static bool m3SaveFees(const vector<M3Fee>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); i++) {
        std::ostringstream out;
        out << list[i].id << SEP << list[i].total << SEP << list[i].paid << SEP << list[i].dueDate;
        lines.push_back(out.str());
    }
    return m3WriteLines(FEE_FILE, lines);
}

static int m3FindResult(const vector<M3Result>& list, const string& id, const string& exam) {
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].id == id && list[i].exam == exam) return static_cast<int>(i);
    return -1;
}

static int m3FindLatestResult(const vector<M3Result>& list, const string& id) {
    int finalIdx = m3FindResult(list, id, "Final");
    if (finalIdx >= 0) return finalIdx;
    return m3FindResult(list, id, "Mid");
}

static string m3ReadExamChoice() {
    cout << "Exam:\n  1. Mid\n  2. Final\nEnter choice (1-2): ";
    int ch = readInt(1, 2);
    return (ch == 1) ? "Mid" : "Final";
}

static int m3FindFee(const vector<M3Fee>& list, const string& id) {
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].id == id) return static_cast<int>(i);
    return -1;
}

static int m3FindStudent(const vector<M3Student>& list, const string& id) {
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].id == id) return static_cast<int>(i);
    return -1;
}

static double m3Point(int marks) {
    if (marks >= 80) return 5.0;
    if (marks >= 70) return 4.0;
    if (marks >= 60) return 3.5;
    if (marks >= 50) return 3.0;
    if (marks >= 40) return 2.0;
    if (marks >= M3_PASS_MARK) return 1.0;
    return 0.0;
}

static string m3Letter(int marks) {
    if (marks >= 80) return "A+";
    if (marks >= 70) return "A";
    if (marks >= 60) return "A-";
    if (marks >= 50) return "B";
    if (marks >= 40) return "C";
    if (marks >= M3_PASS_MARK) return "D";
    return "F";
}

static string m3LetterFromGpa(double gpa) {
    if (gpa >= 5.0) return "A+";
    if (gpa >= 4.0) return "A";
    if (gpa >= 3.5) return "A-";
    if (gpa >= 3.0) return "B";
    if (gpa >= 2.0) return "C";
    if (gpa >= 1.0) return "D";
    return "F";
}

static int m3Total(const M3Result& r) {
    int total = 0;
    for (int i = 0; i < M3_SUBJECTS; i++) total += r.marks[i];
    return total;
}

static bool m3HasFailed(const M3Result& r) {
    for (int i = 0; i < M3_SUBJECTS; i++)
        if (r.marks[i] < M3_PASS_MARK) return true;
    return false;
}

static double m3Gpa(const M3Result& r) {
    if (m3HasFailed(r)) return 0.0;
    double sum = 0.0;
    for (int i = 0; i < M3_SUBJECTS; i++) sum += m3Point(r.marks[i]);
    return sum / M3_SUBJECTS;
}

static M3Row m3MakeRow(const M3Student& s, const M3Result& r) {
    M3Row row;
    row.id = s.id;
    row.name = s.name;
    for (int i = 0; i < M3_SUBJECTS; i++) row.marks[i] = r.marks[i];
    row.total = m3Total(r);
    row.avg = row.total / static_cast<double>(M3_SUBJECTS);
    row.gpa = m3Gpa(r);
    row.fail = m3HasFailed(r);
    return row;
}

static void m3PrintMarksTable(std::ostream& out, const M3Result& r) {
    M3FlagGuard guard(out);
    out << std::left << std::setw(16) << "Subject" << std::setw(8) << "Marks"
        << std::setw(8) << "Grade" << "Point\n";
    out << "----------------------------------------\n";
    for (int i = 0; i < M3_SUBJECTS; i++) {
        out << std::left << std::setw(16) << M3_SUBJECT_NAMES[i]
            << std::setw(8) << r.marks[i]
            << std::setw(8) << m3Letter(r.marks[i])
            << m3Fmt(m3Point(r.marks[i]), 2) << "\n";
    }
    out << "----------------------------------------\n";
    int total = m3Total(r);
    double gpa = m3Gpa(r);
    out << "Total Marks : " << total << " / " << M3_SUBJECTS * 100 << "\n";
    out << "Average     : " << m3Fmt(total / static_cast<double>(M3_SUBJECTS), 2) << "\n";
    out << "GPA         : " << m3Fmt(gpa, 2) << " (" << m3LetterFromGpa(gpa) << ")\n";
    out << "Result      : " << (m3HasFailed(r) ? "FAIL" : "PASS") << "\n";
}

static bool m3ParseDate(const string& text, int& y, int& m, int& d) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    for (size_t i = 0; i < text.size(); i++) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    y = std::atoi(text.substr(0, 4).c_str());
    m = std::atoi(text.substr(5, 2).c_str());
    d = std::atoi(text.substr(8, 2).c_str());
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
    static const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) maxDay = 29;
    return d <= maxDay;
}

static int m3DaysFromCivil(int y, int m, int d) {
    if (m <= 2) y -= 1;
    int era = y / 400;
    int yoe = y - era * 400;
    int mp = (m + 9) % 12;
    int doy = (153 * mp + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static bool m3DateToDays(const string& text, int& days) {
    int y = 0, m = 0, d = 0;
    if (!m3ParseDate(text, y, m, d)) return false;
    days = m3DaysFromCivil(y, m, d);
    return true;
}

static string m3Today() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    char buffer[16] = "2000-01-01";
    if (local != nullptr) std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    return string(buffer);
}

static int m3TodayDays() {
    int days = 0;
    m3DateToDays(m3Today(), days);
    return days;
}

static string m3ReadDate(const string& prompt) {
    while (true) {
        string text = readLineNonEmpty(prompt);
        if (text.empty()) return m3Today();
        int days = 0;
        if (m3DateToDays(text, days)) return text;
        cout << "Invalid date. Use the format YYYY-MM-DD (example: 2026-12-31).\n";
    }
}

static M3FeeCalc m3CalcFee(const M3Fee& fee) {
    M3FeeCalc calc;
    calc.due = fee.total - fee.paid;
    if (calc.due < 0) calc.due = 0;
    calc.lateDays = 0;
    if (calc.due > 0) {
        int dueDays = 0;
        if (m3DateToDays(fee.dueDate, dueDays)) {
            int today = m3TodayDays();
            if (today > dueDays) calc.lateDays = today - dueDays;
        }
    }
    calc.lateFee = calc.lateDays * LATE_FEE_PER_DAY;
    calc.payable = calc.due + calc.lateFee;
    return calc;
}

static string m3FeeStatus(const M3FeeCalc& calc) {
    if (calc.due == 0) return "PAID";
    if (calc.lateDays > 0) return "OVERDUE";
    return "DUE";
}

static void m3PrintFeeStatus(const M3Fee& fee, const string& name) {
    M3FeeCalc calc = m3CalcFee(fee);
    cout << "Student        : " << name << " (" << fee.id << ")\n";
    cout << "Total Fee      : " << fee.total << " taka\n";
    cout << "Paid           : " << fee.paid << " taka\n";
    cout << "Due            : " << calc.due << " taka\n";
    cout << "Due Date       : " << fee.dueDate << "\n";
    cout << "Late Days      : " << calc.lateDays << "\n";
    cout << "Late Fee       : " << calc.lateFee << " taka (" << LATE_FEE_PER_DAY << " taka per day)\n";
    cout << "Total Payable  : " << calc.payable << " taka\n";
    cout << "Status         : " << m3FeeStatus(calc) << "\n";
}

void enterResult(string teacherId) {
    M3FlagGuard guard(cout);
    cout << "\n===== Enter Result =====\n";
    string exam = m3ReadExamChoice();
    string id = readLineNonEmpty("Student ID: ");
    if (!studentExists(id)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "Student: " << getStudentName(id) << " (" << id << ") | Exam: " << exam << "\n";

    vector<M3Result> results = m3LoadResults();
    int index = m3FindResult(results, id, exam);
    if (index >= 0) {
        cout << "\nA " << exam << " result already exists for this student:\n";
        m3PrintMarksTable(cout, results[index]);
        if (!readYesNo("Overwrite with new marks? (y/n): ")) {
            cout << "Cancelled.\n";
            return;
        }
    }

    M3Result r;
    r.id = id;
    r.exam = exam;
    cout << "\nEnter marks for each subject (0-100):\n";
    for (int i = 0; i < M3_SUBJECTS; i++) {
        cout << "  " << M3_SUBJECT_NAMES[i] << ": ";
        r.marks[i] = readInt(0, 100);
    }

    if (index >= 0) results[index] = r;
    else results.push_back(r);

    if (!m3SaveResults(results)) {
        cout << "Error: could not save the result file.\n";
        return;
    }
    logActivity(teacherId, "Entered " + exam + " result for student " + id);
    cout << "\nResult saved successfully!\n\n";
    m3PrintMarksTable(cout, r);
    savePerformanceSnapshot(id, exam);
    cout << "\nCurrent Risk Status: " << getStudentRiskLine(id) << "\n";
}

void viewResult(string studentId) {
    M3FlagGuard guard(cout);
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M3Result> results = m3LoadResults();
    int midIdx = m3FindResult(results, studentId, "Mid");
    int finalIdx = m3FindResult(results, studentId, "Final");
    cout << "\n===== Result =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n\n";
    if (midIdx < 0 && finalIdx < 0) {
        cout << "No result has been entered for this student yet.\n";
        return;
    }
    if (midIdx >= 0) {
        cout << "--- Mid Exam ---\n";
        m3PrintMarksTable(cout, results[midIdx]);
        cout << "\n";
    }
    if (finalIdx >= 0) {
        cout << "--- Final Exam ---\n";
        m3PrintMarksTable(cout, results[finalIdx]);
        cout << "\n";
    }
}

void viewRankList() {
    M3FlagGuard guard(cout);
    cout << "\n===== Result Analysis & Rank List =====\n";
    cout << "Class (1-12): ";
    int cls = readInt(1, 12);
    string exam = m3ReadExamChoice();

    vector<M3Student> studentList = m3LoadStudents();
    vector<M3Result> results = m3LoadResults();
    vector<M3Row> passed;
    vector<M3Row> failed;
    int classCount = 0;

    for (size_t i = 0; i < studentList.size(); i++) {
        if (studentList[i].cls != cls) continue;
        classCount++;
        int index = m3FindResult(results, studentList[i].id, exam);
        if (index < 0) continue;
        M3Row row = m3MakeRow(studentList[i], results[index]);
        if (row.fail) failed.push_back(row);
        else passed.push_back(row);
    }

    if (passed.empty() && failed.empty()) {
        cout << "No " << exam << " results entered for Class " << cls << " yet.\n";
        return;
    }

    std::sort(passed.begin(), passed.end(), [](const M3Row& a, const M3Row& b) {
        if (a.total != b.total) return a.total > b.total;
        return a.id < b.id;
    });

    cout << "\n--- Rank List: Class " << cls << " (" << exam << ", passed students) ---\n";
    cout << std::left << std::setw(6) << "Rank" << std::setw(14) << "ID"
         << std::setw(22) << "Name" << std::setw(8) << "Total"
         << std::setw(10) << "Average" << "GPA\n";
    cout << "-----------------------------------------------------------------\n";
    int rank = 0;
    for (size_t i = 0; i < passed.size(); i++) {
        if (i == 0 || passed[i].total != passed[i - 1].total) rank = static_cast<int>(i) + 1;
        cout << std::left << std::setw(6) << rank << std::setw(14) << passed[i].id
             << std::setw(22) << passed[i].name << std::setw(8) << passed[i].total
             << std::setw(10) << m3Fmt(passed[i].avg, 2) << m3Fmt(passed[i].gpa, 2) << "\n";
    }
    if (passed.empty()) cout << "No student has passed in all subjects.\n";

    vector<M3Row> all = passed;
    all.insert(all.end(), failed.begin(), failed.end());

    cout << "\n--- Subject Toppers ---\n";
    for (int j = 0; j < M3_SUBJECTS; j++) {
        int best = -1;
        for (size_t i = 0; i < all.size(); i++)
            if (all[i].marks[j] > best) best = all[i].marks[j];
        string names;
        for (size_t i = 0; i < all.size(); i++) {
            if (all[i].marks[j] != best) continue;
            if (!names.empty()) names += ", ";
            names += all[i].name;
        }
        cout << std::left << std::setw(14) << M3_SUBJECT_NAMES[j] << ": "
             << best << " - " << names << "\n";
    }

    cout << "\n--- Fail List ---\n";
    if (failed.empty()) {
        cout << "No failed students.\n";
    } else {
        for (size_t i = 0; i < failed.size(); i++) {
            cout << failed[i].name << " (" << failed[i].id << ") failed in: ";
            bool first = true;
            for (int j = 0; j < M3_SUBJECTS; j++) {
                if (failed[i].marks[j] >= M3_PASS_MARK) continue;
                if (!first) cout << ", ";
                cout << M3_SUBJECT_NAMES[j] << " (" << failed[i].marks[j] << ")";
                first = false;
            }
            cout << "\n";
        }
    }

    int withoutResult = classCount - static_cast<int>(all.size());
    cout << "\nStudents in class: " << classCount << " | Passed: " << passed.size()
         << " | Failed: " << failed.size() << " | Result not entered: " << withoutResult << "\n";
}

void generateReportCard(string studentId) {
    M3FlagGuard guard(cout);
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M3Result> results = m3LoadResults();
    int midIdx = m3FindResult(results, studentId, "Mid");
    int finalIdx = m3FindResult(results, studentId, "Final");
    if (midIdx < 0 && finalIdx < 0) {
        cout << "No result has been entered for this student yet.\n";
        return;
    }
    int index = -1;
    string exam;
    if (midIdx >= 0 && finalIdx >= 0) {
        exam = m3ReadExamChoice();
        index = (exam == "Mid") ? midIdx : finalIdx;
    } else if (finalIdx >= 0) {
        exam = "Final";
        index = finalIdx;
    } else {
        exam = "Mid";
        index = midIdx;
    }
    vector<M3Student> studentList = m3LoadStudents();
    int sIndex = m3FindStudent(studentList, studentId);
    string cls = sIndex >= 0 ? std::to_string(studentList[sIndex].cls) : "-";

    std::ostringstream card;
    card << "========== REPORT CARD ==========\n";
    card << "Student Name : " << getStudentName(studentId) << "\n";
    card << "Student ID   : " << studentId << "\n";
    card << "Class        : " << cls << "\n";
    card << "Exam         : " << exam << "\n";
    card << "Date         : " << m3Today() << "\n\n";
    m3PrintMarksTable(card, results[index]);
    card << "=================================\n";

    cout << "\n" << card.str();

    string fileName = "ReportCard_" + studentId + "_" + exam + ".txt";
    std::ofstream out(fileName.c_str());
    if (out) {
        out << card.str();
        out.close();
        cout << "\nReport card saved as " << fileName << "\n";
    } else {
        cout << "\nCould not save the report card file.\n";
    }
}

void findWeakSubject(string studentId) {
    M3FlagGuard guard(cout);
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M3Result> results = m3LoadResults();
    int index = m3FindLatestResult(results, studentId);
    cout << "\n===== Subject Weakness Finder =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n";
    if (index < 0) {
        cout << "\nNo result has been entered for this student yet.\n";
        return;
    }
    cout << "Exam   : " << results[index].exam << "\n\n";
    const M3Result& r = results[index];
    int lowest = r.marks[0];
    for (int i = 1; i < M3_SUBJECTS; i++)
        if (r.marks[i] < lowest) lowest = r.marks[i];

    for (int i = 0; i < M3_SUBJECTS; i++) {
        cout << std::left << std::setw(16) << M3_SUBJECT_NAMES[i] << std::setw(6) << r.marks[i];
        if (r.marks[i] == lowest) cout << "<-- weakest";
        cout << "\n";
    }

    string weakNames;
    for (int i = 0; i < M3_SUBJECTS; i++) {
        if (r.marks[i] != lowest) continue;
        if (!weakNames.empty()) weakNames += ", ";
        weakNames += M3_SUBJECT_NAMES[i];
    }

    cout << "\nWeakest subject: " << weakNames << " (" << lowest << " marks)\n";
    if (lowest < M3_PASS_MARK)
        cout << "Suggestion: Failed in this subject. Needs urgent extra practice and teacher support in " << weakNames << ".\n";
    else if (lowest < 50)
        cout << "Suggestion: Marks are low. Give more time and regular practice to " << weakNames << ".\n";
    else if (lowest < 80)
        cout << "Suggestion: Focus more on " << weakNames << " to improve the overall GPA.\n";
    else
        cout << "Suggestion: Very good in all subjects. Keep revising " << weakNames << " to stay strong.\n";
}

double getAverageMarks(string studentId) {
    vector<M3Result> results = m3LoadResults();
    int index = m3FindLatestResult(results, studentId);
    if (index < 0) return -1.0;
    return m3Total(results[index]) / static_cast<double>(M3_SUBJECTS);
}

bool getStudentExamResult(string studentId, string exam, double& avgOut, double& gpaOut, bool& passOut, int marksOut[5]) {
    vector<M3Result> results = m3LoadResults();
    int index = m3FindResult(results, studentId, exam);
    if (index < 0) return false;
    const M3Result& r = results[index];
    avgOut = m3Total(r) / static_cast<double>(M3_SUBJECTS);
    gpaOut = m3Gpa(r);
    passOut = !m3HasFailed(r);
    if (marksOut != nullptr) {
        for (int i = 0; i < M3_SUBJECTS; i++) {
            marksOut[i] = r.marks[i];
        }
    }
    return true;
}

string getLatestExamName(string studentId) {
    vector<M3Result> results = m3LoadResults();
    int index = m3FindLatestResult(results, studentId);
    if (index < 0) return "";
    return results[index].exam;
}

int getStudentRankInExam(string studentId, string exam) {
    int cls = getStudentClass(studentId);
    if (cls <= 0) return 0;
    vector<M3Student> studentList = m3LoadStudents();
    vector<M3Result> results = m3LoadResults();
    vector<M3Row> passed;
    for (size_t i = 0; i < studentList.size(); i++) {
        if (studentList[i].cls != cls) continue;
        int idx = m3FindResult(results, studentList[i].id, exam);
        if (idx < 0) continue;
        M3Row row = m3MakeRow(studentList[i], results[idx]);
        if (!row.fail) passed.push_back(row);
    }
    std::sort(passed.begin(), passed.end(), [](const M3Row& a, const M3Row& b) {
        if (a.total != b.total) return a.total > b.total;
        return a.id < b.id;
    });
    int rank = 0;
    for (size_t i = 0; i < passed.size(); i++) {
        if (i == 0 || passed[i].total != passed[i - 1].total) {
            rank = static_cast<int>(i) + 1;
        }
        if (passed[i].id == studentId) return rank;
    }
    return 0;
}

void viewFeeStatus(string studentId) {
    M3FlagGuard guard(cout);
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M3Fee> fees = m3LoadFees();
    int index = m3FindFee(fees, studentId);
    cout << "\n===== Fee Status =====\n";
    if (index < 0) {
        cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n";
        cout << "No fee record has been created for this student yet.\n";
        return;
    }
    m3PrintFeeStatus(fees[index], getStudentName(studentId));
}

static void m3AssignFeeToStudent() {
    cout << "\n===== Assign Fee to a Student =====\n";
    string id = readLineNonEmpty("Student ID: ");
    if (!studentExists(id)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "Student: " << getStudentName(id) << "\n";
    cout << "Total fee (taka): ";
    int total = readInt(1, M3_MAX_AMOUNT);
    string dueDate = m3ReadDate("Due date (YYYY-MM-DD): ");

    vector<M3Fee> fees = m3LoadFees();
    int index = m3FindFee(fees, id);
    if (index >= 0) {
        if (total < fees[index].paid) {
            cout << "Total fee cannot be less than the amount already paid (" << fees[index].paid << " taka).\n";
            return;
        }
        fees[index].total = total;
        fees[index].dueDate = dueDate;
    } else {
        M3Fee fee;
        fee.id = id;
        fee.total = total;
        fee.paid = 0;
        fee.dueDate = dueDate;
        fees.push_back(fee);
    }
    if (!m3SaveFees(fees)) {
        cout << "Error: could not save the fee file.\n";
        return;
    }
    logActivity("admin", "Assigned fee " + std::to_string(total) + " taka to student " + id);
    cout << "Fee saved successfully.\n";
}

static void m3AssignFeeToClass() {
    cout << "\n===== Assign Fee to a Whole Class =====\n";
    cout << "Class (1-12): ";
    int cls = readInt(1, 12);
    cout << "Total fee per student (taka): ";
    int total = readInt(1, M3_MAX_AMOUNT);
    string dueDate = m3ReadDate("Due date (YYYY-MM-DD): ");

    vector<M3Student> studentList = m3LoadStudents();
    vector<M3Fee> fees = m3LoadFees();
    int created = 0;
    int skipped = 0;
    int inClass = 0;
    for (size_t i = 0; i < studentList.size(); i++) {
        if (studentList[i].cls != cls) continue;
        inClass++;
        if (m3FindFee(fees, studentList[i].id) >= 0) {
            skipped++;
            continue;
        }
        M3Fee fee;
        fee.id = studentList[i].id;
        fee.total = total;
        fee.paid = 0;
        fee.dueDate = dueDate;
        fees.push_back(fee);
        created++;
    }
    if (inClass == 0) {
        cout << "No students found in Class " << cls << ".\n";
        return;
    }
    if (created > 0 && !m3SaveFees(fees)) {
        cout << "Error: could not save the fee file.\n";
        return;
    }
    if (created > 0)
        logActivity("admin", "Assigned fee " + std::to_string(total) + " taka to class " + std::to_string(cls));
    cout << "Fee created for " << created << " student(s). Skipped " << skipped
         << " student(s) who already have a fee record.\n";
}

static void m3CollectPayment() {
    cout << "\n===== Collect Payment =====\n";
    string id = readLineNonEmpty("Student ID: ");
    if (!studentExists(id)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M3Fee> fees = m3LoadFees();
    int index = m3FindFee(fees, id);
    if (index < 0) {
        cout << "No fee record for this student. Assign a fee first.\n";
        return;
    }
    cout << "\n";
    m3PrintFeeStatus(fees[index], getStudentName(id));
    M3FeeCalc calc = m3CalcFee(fees[index]);
    if (calc.payable == 0) {
        cout << "\nThis fee is already fully paid.\n";
        return;
    }
    cout << "\nPayment amount (1-" << calc.payable << " taka): ";
    int amount = readInt(1, calc.payable);

    if (calc.lateFee > 0) {
        fees[index].total += calc.lateFee;
        fees[index].dueDate = m3Today();
    }
    fees[index].paid += amount;

    if (!m3SaveFees(fees)) {
        cout << "Error: could not save the fee file.\n";
        return;
    }
    logActivity("admin", "Collected " + std::to_string(amount) + " taka from student " + id);
    int remaining = fees[index].total - fees[index].paid;
    cout << "\nPayment of " << amount << " taka received. Remaining due: " << remaining << " taka.\n";
    if (calc.lateFee > 0)
        cout << "Late fee of " << calc.lateFee << " taka was added to the total fee.\n";
}

static void m3ShowDefaulters() {
    M3FlagGuard guard(cout);
    cout << "\n===== Defaulter List (overdue fees) =====\n";
    vector<M3Fee> fees = m3LoadFees();
    vector<M3Fee> overdue;
    for (size_t i = 0; i < fees.size(); i++) {
        if (!studentExists(fees[i].id)) continue;
        M3FeeCalc calc = m3CalcFee(fees[i]);
        if (calc.due > 0 && calc.lateDays > 0) overdue.push_back(fees[i]);
    }
    if (overdue.empty()) {
        cout << "No defaulters. No student has an overdue fee.\n";
        return;
    }
    std::sort(overdue.begin(), overdue.end(), [](const M3Fee& a, const M3Fee& b) {
        return m3CalcFee(a).payable > m3CalcFee(b).payable;
    });

    cout << std::left << std::setw(14) << "ID" << std::setw(22) << "Name"
         << std::setw(8) << "Due" << std::setw(11) << "Late Days"
         << std::setw(10) << "Late Fee" << "Payable\n";
    cout << "--------------------------------------------------------------------\n";
    long long totalOutstanding = 0;
    for (size_t i = 0; i < overdue.size(); i++) {
        M3FeeCalc calc = m3CalcFee(overdue[i]);
        cout << std::left << std::setw(14) << overdue[i].id
             << std::setw(22) << getStudentName(overdue[i].id)
             << std::setw(8) << calc.due << std::setw(11) << calc.lateDays
             << std::setw(10) << calc.lateFee << calc.payable << "\n";
        totalOutstanding += calc.payable;
    }
    cout << "--------------------------------------------------------------------\n";
    cout << "Defaulters: " << overdue.size() << " | Total outstanding: " << totalOutstanding << " taka\n";
}

void manageFee() {
    while (true) {
        clearScreen();
        cout << "===== Fee Management =====\n";
        cout << "1. Assign Fee to a Student\n";
        cout << "2. Assign Fee to a Whole Class\n";
        cout << "3. Collect Payment\n";
        cout << "4. View Student Fee Status\n";
        cout << "5. View Defaulter List\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 5);

        if (choice == 0) return;
        if (choice == 1) m3AssignFeeToStudent();
        else if (choice == 2) m3AssignFeeToClass();
        else if (choice == 3) m3CollectPayment();
        else if (choice == 4) viewFeeStatus(readLineNonEmpty("Student ID: "));
        else if (choice == 5) m3ShowDefaulters();
        pauseScreen();
    }
}
