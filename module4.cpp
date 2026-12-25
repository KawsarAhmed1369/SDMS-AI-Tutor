#include "functions.h"
#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using std::cout;
using std::vector;

struct M4Term {
    int year;
    string term;
    string startDate;
    string endDate;
};

struct M4Att {
    string date;
    string studentId;
    char status;
};

struct M4Perf {
    string studentId;
    int year;
    string exam;
    double avg;
    double gpa;
    double attPct;
    int classes;
    string status;
};

struct M4StudentBasic {
    string id;
    string name;
    int cls;
};

static const char* const M4_SUBJECTS[5] = {
    "Mathematics", "English", "Physics", "Chemistry", "ICT"
};

static vector<M4Term> m4LoadTerms() {
    vector<M4Term> list;
    vector<string> lines = devReadLines(TERMS_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 4) {
            continue;
        }
        M4Term t;
        if (!devParseInt(trim(f[0]), t.year)) {
            continue;
        }
        t.term = trim(f[1]);
        t.startDate = trim(f[2]);
        t.endDate = trim(f[3]);
        if (t.term != "Mid" && t.term != "Final") {
            continue;
        }
        if (!devIsValidDate(t.startDate) || !devIsValidDate(t.endDate)) {
            continue;
        }
        if (t.startDate > t.endDate) {
            continue;
        }
        list.push_back(t);
    }
    return list;
}

static bool m4SaveTerms(const vector<M4Term>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].year << SEP << list[i].term << SEP << list[i].startDate << SEP << list[i].endDate;
        lines.push_back(oss.str());
    }
    return devWriteLines(TERMS_FILE, lines);
}

static vector<M4Att> m4LoadAttendance() {
    vector<M4Att> list;
    vector<string> lines = devReadLines(ATTENDANCE_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 3) {
            continue;
        }
        string st = toLower(trim(f[2]));
        if (st != "p" && st != "a") {
            continue;
        }
        M4Att a;
        a.date = trim(f[0]);
        a.studentId = trim(f[1]);
        a.status = (st == "p") ? 'P' : 'A';
        list.push_back(a);
    }
    return list;
}

static void m4CountAttendanceInRange(const vector<M4Att>& records, const string& studentId,
                                     const string& startDate, const string& endDate,
                                     int& classesOut, int& presentOut) {
    classesOut = 0;
    presentOut = 0;
    bool filter = !startDate.empty() && !endDate.empty();
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].studentId != studentId) {
            continue;
        }
        if (filter && (records[i].date < startDate || records[i].date > endDate)) {
            continue;
        }
        classesOut++;
        if (records[i].status == 'P') {
            presentOut++;
        }
    }
}

static string m4ComputeStatus(double attPct, int classes, double avg, bool hasMarks) {
    bool lowMarks = hasMarks && (avg < RISK_MARKS);
    bool lowAtt = (classes >= MIN_CLASSES_FOR_RISK) && (attPct < MIN_ATTENDANCE);
    if (lowAtt && lowMarks) {
        return "AT RISK";
    }
    if (lowAtt || lowMarks) {
        return "Watch";
    }
    if (classes >= MIN_CLASSES_FOR_RISK) {
        return "OK";
    }
    return "NOT ENOUGH DATA";
}

static vector<M4Perf> m4LoadPerformance() {
    vector<M4Perf> list;
    vector<string> lines = devReadLines(PERFORMANCE_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 8) {
            continue;
        }
        M4Perf p;
        p.studentId = trim(f[0]);
        if (!devParseInt(trim(f[1]), p.year)) {
            continue;
        }
        p.exam = trim(f[2]);
        if (p.exam != "Mid" && p.exam != "Final") {
            continue;
        }
        if (!devParseDouble(trim(f[3]), p.avg)) {
            continue;
        }
        if (!devParseDouble(trim(f[4]), p.gpa)) {
            continue;
        }
        if (!devParseDouble(trim(f[5]), p.attPct)) {
            continue;
        }
        if (!devParseInt(trim(f[6]), p.classes)) {
            continue;
        }
        p.status = trim(f[7]);
        list.push_back(p);
    }
    return list;
}

static bool m4SavePerformance(const vector<M4Perf>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].studentId << SEP << list[i].year << SEP << list[i].exam << SEP
            << devFmtDouble(list[i].avg, 2) << SEP << devFmtDouble(list[i].gpa, 2) << SEP
            << devFmtDouble(list[i].attPct, 2) << SEP << list[i].classes << SEP << list[i].status;
        lines.push_back(oss.str());
    }
    return devWriteLines(PERFORMANCE_FILE, lines);
}

static int m4FindPerf(const vector<M4Perf>& list, const string& studentId, const string& exam) {
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].studentId == studentId && list[i].exam == exam) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static vector<M4StudentBasic> m4LoadStudents() {
    vector<M4StudentBasic> list;
    vector<string> lines = devReadLines(STUDENT_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() < 3) {
            continue;
        }
        M4StudentBasic s;
        s.id = trim(f[0]);
        s.name = trim(f[1]);
        s.cls = std::atoi(trim(f[2]).c_str());
        list.push_back(s);
    }
    return list;
}

void setTermCalendar() {
    cout << "\n===== Set Term Calendar =====\n";
    cout << "Academic Year (2000-2100): ";
    int year = readInt(2000, 2100);

    string midStart = devReadDate("Mid Term Start Date (YYYY-MM-DD): ", true, true);
    if (std::cin.eof()) return;
    string midEnd;
    while (true) {
        midEnd = devReadDate("Mid Term End Date (YYYY-MM-DD): ", true, true);
        if (std::cin.eof()) return;
        if (midEnd >= midStart) {
            break;
        }
        cout << "Mid Term End Date must be on or after Mid Term Start Date (" << midStart << ").\n";
    }

    string finalStart;
    while (true) {
        finalStart = devReadDate("Final Term Start Date (YYYY-MM-DD): ", true, true);
        if (std::cin.eof()) return;
        if (finalStart > midEnd) {
            break;
        }
        cout << "Final Term Start Date must be after Mid Term End Date (" << midEnd << ").\n";
    }

    string finalEnd;
    while (true) {
        finalEnd = devReadDate("Final Term End Date (YYYY-MM-DD): ", true, true);
        if (std::cin.eof()) return;
        if (finalEnd >= finalStart) {
            break;
        }
        cout << "Final Term End Date must be on or after Final Term Start Date (" << finalStart << ").\n";
    }

    vector<M4Term> terms = {
        { year, "Mid", midStart, midEnd },
        { year, "Final", finalStart, finalEnd }
    };
    if (!m4SaveTerms(terms)) {
        cout << "Error: could not save term calendar.\n";
        return;
    }
    logActivity("admin", "Set term calendar for year " + std::to_string(year));
    cout << "\nTerm calendar saved successfully for " << year << ".\n";
}

void viewTermCalendar() {
    cout << "\n===== Term Calendar =====\n";
    vector<M4Term> terms = m4LoadTerms();
    if (terms.empty()) {
        cout << "No term calendar configured. System uses all attendance records.\n";
        return;
    }
    cout << std::left << std::setw(8) << "Year"
         << std::setw(10) << "Term"
         << std::setw(14) << "Start Date"
         << "End Date\n";
    cout << "--------------------------------------------\n";
    for (size_t i = 0; i < terms.size(); ++i) {
        cout << std::left << std::setw(8) << terms[i].year
             << std::setw(10) << terms[i].term
             << std::setw(14) << terms[i].startDate
             << terms[i].endDate << "\n";
    }
    cout << "--------------------------------------------\n";
    string current = getCurrentTermName();
    if (current.empty()) {
        cout << "Current Term: None (no term started yet; using all records)\n";
    } else {
        cout << "Current Term: " << current << " (Today: " << devToday() << ")\n";
    }
}

bool getTermRange(string exam, string& startDate, string& endDate, int& yearOut) {
    vector<M4Term> terms = m4LoadTerms();
    for (size_t i = 0; i < terms.size(); ++i) {
        if (terms[i].term == exam) {
            startDate = terms[i].startDate;
            endDate = terms[i].endDate;
            yearOut = terms[i].year;
            return true;
        }
    }
    return false;
}

string getCurrentTermName() {
    vector<M4Term> terms = m4LoadTerms();
    if (terms.empty()) {
        return "";
    }
    string today = devToday();
    for (size_t i = 0; i < terms.size(); ++i) {
        if (today >= terms[i].startDate && today <= terms[i].endDate) {
            return terms[i].term;
        }
    }
    int bestIdx = -1;
    for (size_t i = 0; i < terms.size(); ++i) {
        if (terms[i].startDate <= today) {
            if (bestIdx < 0 || terms[i].startDate > terms[bestIdx].startDate) {
                bestIdx = static_cast<int>(i);
            }
        }
    }
    if (bestIdx >= 0) {
        return terms[bestIdx].term;
    }
    return "";
}

string getStudentRiskDetails(string studentId, double& attPct, int& classes, double& avgMarks, string& examName, string& termName) {
    string currentTerm = getCurrentTermName();
    string startDate;
    string endDate;
    int termYear = 0;
    if (!currentTerm.empty() && getTermRange(currentTerm, startDate, endDate, termYear)) {
        string today = devToday();
        if (endDate > today) {
            endDate = today;
        }
        termName = currentTerm;
    } else {
        startDate = "";
        endDate = "";
        termName = "All records";
    }

    vector<M4Att> records = m4LoadAttendance();
    int present = 0;
    m4CountAttendanceInRange(records, studentId, startDate, endDate, classes, present);
    attPct = (classes > 0) ? (present * 100.0 / classes) : 0.0;

    avgMarks = getAverageMarks(studentId);
    examName = getLatestExamName(studentId);
    bool hasMarks = (avgMarks >= 0.0);
    return m4ComputeStatus(attPct, classes, avgMarks, hasMarks);
}

string getStudentRiskLine(string studentId) {
    double attPct = 0.0;
    int classes = 0;
    double avg = -1.0;
    string examName;
    string termName;
    string status = getStudentRiskDetails(studentId, attPct, classes, avg, examName, termName);
    std::ostringstream oss;
    oss << status << ": attendance " << devFmtDouble(attPct, 1) << "% ("
        << (termName == "All records" ? string("all records") : (termName + " term"))
        << ", " << classes << " classes), average ";
    if (avg >= 0.0) {
        oss << devFmtDouble(avg, 1) << " (" << examName << ")";
    } else {
        oss << "N/A";
    }
    return oss.str();
}

void countRiskSummary(int& atRiskCount, int& watchCount) {
    atRiskCount = 0;
    watchCount = 0;
    vector<M4StudentBasic> students = m4LoadStudents();
    for (size_t i = 0; i < students.size(); ++i) {
        double attPct = 0.0;
        int classes = 0;
        double avg = -1.0;
        string examName;
        string termName;
        string status = getStudentRiskDetails(students[i].id, attPct, classes, avg, examName, termName);
        if (status == "AT RISK") {
            atRiskCount++;
        } else if (status == "Watch") {
            watchCount++;
        }
    }
}

void savePerformanceSnapshot(string studentId, string exam) {
    double avg = 0.0;
    double gpa = 0.0;
    bool pass = false;
    int marks[5] = {0, 0, 0, 0, 0};
    if (!getStudentExamResult(studentId, exam, avg, gpa, pass, marks)) {
        return;
    }

    string startDate;
    string endDate;
    int year = std::atoi(currentYear().c_str());
    if (getTermRange(exam, startDate, endDate, year)) {
        string today = devToday();
        if (endDate > today) {
            endDate = today;
        }
    } else {
        startDate = "";
        endDate = "";
    }

    vector<M4Att> records = m4LoadAttendance();
    int classes = 0;
    int present = 0;
    m4CountAttendanceInRange(records, studentId, startDate, endDate, classes, present);
    double attPct = (classes > 0) ? (present * 100.0 / classes) : 0.0;
    string status = m4ComputeStatus(attPct, classes, avg, true);

    M4Perf snap;
    snap.studentId = studentId;
    snap.year = year;
    snap.exam = exam;
    snap.avg = avg;
    snap.gpa = gpa;
    snap.attPct = attPct;
    snap.classes = classes;
    snap.status = status;

    vector<M4Perf> list = m4LoadPerformance();
    int idx = m4FindPerf(list, studentId, exam);
    if (idx >= 0) {
        list[idx] = snap;
    } else {
        list.push_back(snap);
    }
    m4SavePerformance(list);
}

void viewPerformance(string studentId) {
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "\n===== Student Performance =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n\n";

    vector<M4Perf> snapshots = m4LoadPerformance();
    double midAvg = -1.0, midGpa = 0.0, midAtt = 0.0;
    int midMarks[5] = {0, 0, 0, 0, 0};
    bool midPass = false;
    bool hasMidRes = getStudentExamResult(studentId, "Mid", midAvg, midGpa, midPass, midMarks);
    int midSnapIdx = m4FindPerf(snapshots, studentId, "Mid");

    double finalAvg = -1.0, finalGpa = 0.0, finalAtt = 0.0;
    int finalMarks[5] = {0, 0, 0, 0, 0};
    bool finalPass = false;
    bool hasFinalRes = getStudentExamResult(studentId, "Final", finalAvg, finalGpa, finalPass, finalMarks);
    int finalSnapIdx = m4FindPerf(snapshots, studentId, "Final");

    if (!hasMidRes && !hasFinalRes && midSnapIdx < 0 && finalSnapIdx < 0) {
        cout << "No performance data available for this student yet.\n";
        return;
    }

    cout << std::left << std::setw(8) << "Exam"
         << std::setw(13) << "Attendance"
         << std::setw(10) << "Average"
         << std::setw(8) << "GPA"
         << std::setw(8) << "Rank"
         << "Status\n";
    cout << "-----------------------------------------------------------------\n";

    auto printRow = [&](const string& exam, bool hasRes, double resAvg, double resGpa, int snapIdx, double& attOut) {
        if (!hasRes && snapIdx < 0) {
            return;
        }
        double avgVal = hasRes ? resAvg : snapshots[snapIdx].avg;
        double gpaVal = hasRes ? resGpa : snapshots[snapIdx].gpa;
        string statusVal;
        if (snapIdx >= 0) {
            attOut = snapshots[snapIdx].attPct;
            statusVal = snapshots[snapIdx].status;
        } else {
            string sDate, eDate;
            int y = 0;
            if (getTermRange(exam, sDate, eDate, y)) {
                string today = devToday();
                if (eDate > today) eDate = today;
            }
            int cls = 0, pres = 0;
            m4CountAttendanceInRange(m4LoadAttendance(), studentId, sDate, eDate, cls, pres);
            attOut = (cls > 0) ? (pres * 100.0 / cls) : 0.0;
            statusVal = m4ComputeStatus(attOut, cls, avgVal, true);
        }
        int rank = getStudentRankInExam(studentId, exam);
        string rankStr = (rank > 0) ? std::to_string(rank) : "-";
        cout << std::left << std::setw(8) << exam
             << std::setw(13) << (devFmtDouble(attOut, 1) + "%")
             << std::setw(10) << devFmtDouble(avgVal, 2)
             << std::setw(8) << devFmtDouble(gpaVal, 2)
             << std::setw(8) << rankStr
             << statusVal << "\n";
    };

    printRow("Mid", hasMidRes, midAvg, midGpa, midSnapIdx, midAtt);
    printRow("Final", hasFinalRes, finalAvg, finalGpa, finalSnapIdx, finalAtt);
    cout << "-----------------------------------------------------------------\n";

    if (hasMidRes && hasFinalRes) {
        double change = finalAvg - midAvg;
        string trend = "SAME";
        if (change >= TREND_THRESHOLD) {
            trend = "UNNOTI";
        } else if (change <= -TREND_THRESHOLD) {
            trend = "OBONOTI";
        }
        cout << "Performance Trend : " << trend << " (Average change: "
             << (change >= 0 ? "+" : "") << devFmtDouble(change, 2) << ")\n";
        double attDiff = finalAtt - midAtt;
        cout << "Attendance Change : " << (attDiff >= 0 ? "+" : "") << devFmtDouble(attDiff, 1) << "%\n";

        int bestSub = 0, worstSub = 0;
        int bestDiff = finalMarks[0] - midMarks[0];
        int worstDiff = finalMarks[0] - midMarks[0];
        for (int j = 1; j < 5; ++j) {
            int d = finalMarks[j] - midMarks[j];
            if (d > bestDiff) {
                bestDiff = d;
                bestSub = j;
            }
            if (d < worstDiff) {
                worstDiff = d;
                worstSub = j;
            }
        }
        cout << "Most Improved     : " << M4_SUBJECTS[bestSub] << " ("
             << (bestDiff >= 0 ? "+" : "") << bestDiff << " marks)\n";
        cout << "Most Declined     : " << M4_SUBJECTS[worstSub] << " ("
             << (worstDiff >= 0 ? "+" : "") << worstDiff << " marks)\n";
    } else if (hasMidRes) {
        cout << "Trend appears after the Final result is entered.\n";
    }
}

void viewClassPerformance() {
    cout << "\n===== Class Performance Overview =====\n";
    cout << "Class (1-12): ";
    int cls = readInt(1, 12);

    vector<M4StudentBasic> students = m4LoadStudents();
    struct ClassPerfRow {
        string id;
        string name;
        bool hasMid;
        double midAvg;
        bool hasFinal;
        double finalAvg;
        double change;
        string trend;
        int sortOrder;
    };
    vector<ClassPerfRow> rows;
    int unnoti = 0, obonoti = 0, same = 0;

    for (size_t i = 0; i < students.size(); ++i) {
        if (students[i].cls != cls) {
            continue;
        }
        ClassPerfRow r;
        r.id = students[i].id;
        r.name = students[i].name;
        double gpa = 0.0;
        bool pass = false;
        r.hasMid = getStudentExamResult(r.id, "Mid", r.midAvg, gpa, pass, nullptr);
        r.hasFinal = getStudentExamResult(r.id, "Final", r.finalAvg, gpa, pass, nullptr);
        if (r.hasMid && r.hasFinal) {
            r.change = r.finalAvg - r.midAvg;
            if (r.change >= TREND_THRESHOLD) {
                r.trend = "UNNOTI";
                r.sortOrder = 2;
                unnoti++;
            } else if (r.change <= -TREND_THRESHOLD) {
                r.trend = "OBONOTI";
                r.sortOrder = 0;
                obonoti++;
            } else {
                r.trend = "SAME";
                r.sortOrder = 1;
                same++;
            }
        } else {
            r.change = 0.0;
            r.trend = "-";
            r.sortOrder = 3;
        }
        rows.push_back(r);
    }

    if (rows.empty()) {
        cout << "No students found in Class " << cls << ".\n";
        return;
    }

    std::sort(rows.begin(), rows.end(), [](const ClassPerfRow& a, const ClassPerfRow& b) {
        if (a.sortOrder != b.sortOrder) {
            return a.sortOrder < b.sortOrder;
        }
        return a.id < b.id;
    });

    cout << "\n" << std::left << std::setw(14) << "ID"
         << std::setw(22) << "Name"
         << std::setw(10) << "Mid Avg"
         << std::setw(11) << "Final Avg"
         << std::setw(10) << "Change"
         << "Trend\n";
    cout << "--------------------------------------------------------------------------\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        string midStr = rows[i].hasMid ? devFmtDouble(rows[i].midAvg, 2) : "-";
        string finStr = rows[i].hasFinal ? devFmtDouble(rows[i].finalAvg, 2) : "-";
        string chgStr = "-";
        if (rows[i].hasMid && rows[i].hasFinal) {
            chgStr = (rows[i].change >= 0 ? "+" : "") + devFmtDouble(rows[i].change, 2);
        }
        cout << std::left << std::setw(14) << rows[i].id
             << std::setw(22) << rows[i].name
             << std::setw(10) << midStr
             << std::setw(11) << finStr
             << std::setw(10) << chgStr
             << rows[i].trend << "\n";
    }
    cout << "--------------------------------------------------------------------------\n";
    cout << "UNNOTI: " << unnoti << " | OBONOTI: " << obonoti << " | SAME: " << same << "\n";
}

struct M4Mentor {
    string studentId;
    string teacherId;
    string assignedDate;
};

struct M4MentorNote {
    string studentId;
    string teacherId;
    string date;
    string note;
};

struct M4TeacherBasic {
    string id;
    string name;
    string subject;
    string phone;
};

static vector<M4Mentor> m4LoadMentors() {
    vector<M4Mentor> list;
    vector<string> lines = devReadLines(MENTOR_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 3) {
            continue;
        }
        M4Mentor m;
        m.studentId = trim(f[0]);
        m.teacherId = trim(f[1]);
        m.assignedDate = trim(f[2]);
        if (m.studentId.empty() || m.teacherId.empty()) {
            continue;
        }
        list.push_back(m);
    }
    return list;
}

static bool m4SaveMentors(const vector<M4Mentor>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].studentId + SEP + list[i].teacherId + SEP + list[i].assignedDate);
    }
    return devWriteLines(MENTOR_FILE, lines);
}

static int m4FindMentorByStudent(const vector<M4Mentor>& list, const string& studentId) {
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].studentId == studentId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static vector<M4MentorNote> m4LoadMentorNotes() {
    vector<M4MentorNote> list;
    vector<string> lines = devReadLines(MENTOR_NOTES_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 4) {
            continue;
        }
        M4MentorNote n;
        n.studentId = trim(f[0]);
        n.teacherId = trim(f[1]);
        n.date = trim(f[2]);
        n.note = trim(f[3]);
        if (n.studentId.empty() || n.teacherId.empty() || n.note.empty()) {
            continue;
        }
        list.push_back(n);
    }
    return list;
}

static bool m4SaveMentorNotes(const vector<M4MentorNote>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].studentId + SEP + list[i].teacherId + SEP + list[i].date + SEP + list[i].note);
    }
    return devWriteLines(MENTOR_NOTES_FILE, lines);
}

static vector<M4TeacherBasic> m4LoadTeachers() {
    vector<M4TeacherBasic> list;
    vector<string> lines = devReadLines(TEACHER_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() < 4) {
            continue;
        }
        M4TeacherBasic t;
        t.id = trim(f[0]);
        t.name = trim(f[1]);
        t.subject = trim(f[2]);
        t.phone = trim(f[3]);
        list.push_back(t);
    }
    return list;
}

static string m4GetStudentTrend(const string& studentId) {
    double midAvg = 0.0, finalAvg = 0.0, gpa = 0.0;
    bool pass = false;
    bool hasMid = getStudentExamResult(studentId, "Mid", midAvg, gpa, pass, nullptr);
    bool hasFinal = getStudentExamResult(studentId, "Final", finalAvg, gpa, pass, nullptr);
    if (!hasMid || !hasFinal) {
        return "-";
    }
    double diff = finalAvg - midAvg;
    if (diff >= TREND_THRESHOLD) {
        return "UNNOTI";
    }
    if (diff <= -TREND_THRESHOLD) {
        return "OBONOTI";
    }
    return "SAME";
}

string getMentorNameForStudent(string studentId) {
    vector<M4Mentor> mentors = m4LoadMentors();
    int idx = m4FindMentorByStudent(mentors, studentId);
    if (idx < 0) {
        return "";
    }
    return getTeacherName(mentors[idx].teacherId);
}

string getMentorPhoneForStudent(string studentId) {
    vector<M4Mentor> mentors = m4LoadMentors();
    int idx = m4FindMentorByStudent(mentors, studentId);
    if (idx < 0) {
        return "";
    }
    return getTeacherPhone(mentors[idx].teacherId);
}

static void m4ShowMentorSuggestions() {
    cout << "\n===== Mentoring Suggestions =====\n";
    vector<M4StudentBasic> students = m4LoadStudents();
    vector<M4Mentor> mentors = m4LoadMentors();

    cout << std::left << std::setw(14) << "Student ID"
         << std::setw(22) << "Name"
         << std::setw(7) << "Class"
         << "Reason\n";
    cout << "--------------------------------------------------------------------------\n";
    int count = 0;
    for (size_t i = 0; i < students.size(); ++i) {
        if (m4FindMentorByStudent(mentors, students[i].id) >= 0) {
            continue;
        }
        double attPct = 0.0, avg = -1.0;
        int classes = 0;
        string examName, termName;
        string status = getStudentRiskDetails(students[i].id, attPct, classes, avg, examName, termName);
        string trend = m4GetStudentTrend(students[i].id);

        bool needRisk = (status == "AT RISK" || status == "Watch");
        bool needTrend = (trend == "OBONOTI");
        if (!needRisk && !needTrend) {
            continue;
        }
        string reason;
        if (needRisk) {
            reason = getStudentRiskLine(students[i].id);
        }
        if (needTrend) {
            if (!reason.empty()) {
                reason += "; ";
            }
            reason += "Trend OBONOTI";
        }
        cout << std::left << std::setw(14) << students[i].id
             << std::setw(22) << students[i].name
             << std::setw(7) << students[i].cls
             << reason << "\n";
        count++;
    }
    cout << "--------------------------------------------------------------------------\n";
    if (count == 0) {
        cout << "No unmentored students currently need mentoring.\n";
    } else {
        cout << "Total suggested: " << count << "\n";
    }
}

static void m4AssignOrChangeMentor() {
    cout << "\n===== Assign / Change Mentor =====\n";
    vector<M4TeacherBasic> teachers = m4LoadTeachers();
    if (teachers.empty()) {
        cout << "No teachers available in the system.\n";
        return;
    }
    cout << "Available Teachers:\n";
    cout << std::left << std::setw(10) << "ID"
         << std::setw(24) << "Name"
         << "Subject\n";
    cout << "----------------------------------------------------\n";
    for (size_t i = 0; i < teachers.size(); ++i) {
        cout << std::left << std::setw(10) << teachers[i].id
             << std::setw(24) << teachers[i].name
             << teachers[i].subject << "\n";
    }
    cout << "----------------------------------------------------\n";

    string sid = readLineNonEmpty("Enter Student ID: ");
    if (!studentExists(sid)) {
        cout << "Student not found.\n";
        return;
    }
    string tid = readLineNonEmpty("Enter Teacher ID: ");
    if (!teacherExists(tid)) {
        cout << "Teacher not found.\n";
        return;
    }

    vector<M4Mentor> mentors = m4LoadMentors();
    int idx = m4FindMentorByStudent(mentors, sid);
    string today = devToday();
    bool isChange = (idx >= 0);
    if (isChange) {
        mentors[idx].teacherId = tid;
        mentors[idx].assignedDate = today;
    } else {
        mentors.push_back({ sid, tid, today });
    }
    if (!m4SaveMentors(mentors)) {
        cout << "Error: could not save mentor assignment.\n";
        return;
    }
    logActivity("admin", string(isChange ? "Changed" : "Assigned") + " mentor " + tid + " for student " + sid);
    cout << "Mentor " << getTeacherName(tid) << " (" << tid << ") assigned to "
         << getStudentName(sid) << " (" << sid << ").\n";
}

static void m4RemoveMentor() {
    cout << "\n===== Remove Mentor =====\n";
    string sid = readLineNonEmpty("Enter Student ID: ");
    if (!studentExists(sid)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M4Mentor> mentors = m4LoadMentors();
    int idx = m4FindMentorByStudent(mentors, sid);
    if (idx < 0) {
        cout << "This student does not have a mentor assigned.\n";
        return;
    }
    cout << "Current Mentor: " << getTeacherName(mentors[idx].teacherId)
         << " (" << mentors[idx].teacherId << ")\n";
    if (!readYesNo("Remove this mentor assignment? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    string removedTid = mentors[idx].teacherId;
    mentors.erase(mentors.begin() + idx);
    if (!m4SaveMentors(mentors)) {
        cout << "Error: could not save mentor file.\n";
        return;
    }
    logActivity("admin", "Removed mentor " + removedTid + " from student " + sid);
    cout << "Mentor assignment removed.\n";
}

static void m4ViewAllMentors() {
    cout << "\n===== All Mentor Assignments =====\n";
    vector<M4Mentor> mentors = m4LoadMentors();
    if (mentors.empty()) {
        cout << "No mentor assignments found.\n";
        return;
    }
    cout << std::left << std::setw(14) << "Student ID"
         << std::setw(22) << "Student Name"
         << std::setw(10) << "Teacher"
         << std::setw(22) << "Mentor Name"
         << "Assigned\n";
    cout << "--------------------------------------------------------------------------------\n";
    for (size_t i = 0; i < mentors.size(); ++i) {
        string sName = studentExists(mentors[i].studentId) ? getStudentName(mentors[i].studentId) : "Unknown";
        string tName = teacherExists(mentors[i].teacherId) ? getTeacherName(mentors[i].teacherId) : "Unknown";
        cout << std::left << std::setw(14) << mentors[i].studentId
             << std::setw(22) << sName
             << std::setw(10) << mentors[i].teacherId
             << std::setw(22) << tName
             << mentors[i].assignedDate << "\n";
    }
    cout << "--------------------------------------------------------------------------------\n";
    cout << "Total assignments: " << mentors.size() << "\n";
}

void manageMentoring() {
    while (true) {
        clearScreen();
        cout << "===== Mentoring Management =====\n";
        cout << "1. View Mentoring Suggestions\n";
        cout << "2. Assign / Change Mentor\n";
        cout << "3. Remove Mentor\n";
        cout << "4. View All Mentor Assignments\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m4ShowMentorSuggestions();
        } else if (choice == 2) {
            m4AssignOrChangeMentor();
        } else if (choice == 3) {
            m4RemoveMentor();
        } else if (choice == 4) {
            m4ViewAllMentors();
        }
        pauseScreen();
    }
}

static bool m4IsMenteeOf(const vector<M4Mentor>& mentors, const string& studentId, const string& teacherId) {
    int idx = m4FindMentorByStudent(mentors, studentId);
    return idx >= 0 && mentors[idx].teacherId == teacherId;
}

static void m4PrintMenteeNotes(const string& studentId, int maxCount) {
    vector<M4MentorNote> notes = m4LoadMentorNotes();
    vector<M4MentorNote> filtered;
    for (size_t i = 0; i < notes.size(); ++i) {
        if (notes[i].studentId == studentId) {
            filtered.push_back(notes[i]);
        }
    }
    if (filtered.empty()) {
        cout << "No mentoring notes yet.\n";
        return;
    }
    int shown = 0;
    for (int i = static_cast<int>(filtered.size()) - 1; i >= 0; --i) {
        cout << "[" << filtered[i].date << "] (" << getTeacherName(filtered[i].teacherId)
             << "): " << filtered[i].note << "\n";
        shown++;
        if (maxCount > 0 && shown >= maxCount) {
            break;
        }
    }
}

void teacherMentoringMenu(string teacherId) {
    while (true) {
        clearScreen();
        cout << "===== My Mentees =====\n";
        vector<M4Mentor> mentors = m4LoadMentors();
        vector<string> myMentees;
        for (size_t i = 0; i < mentors.size(); ++i) {
            if (mentors[i].teacherId == teacherId && studentExists(mentors[i].studentId)) {
                myMentees.push_back(mentors[i].studentId);
            }
        }
        if (myMentees.empty()) {
            cout << "You do not have any assigned mentees.\n";
            pauseScreen();
            return;
        }

        cout << std::left << std::setw(14) << "Student ID"
             << std::setw(20) << "Name"
             << std::setw(12) << "Attendance"
             << std::setw(10) << "Average"
             << std::setw(16) << "Status"
             << "Trend\n";
        cout << "--------------------------------------------------------------------------------\n";
        for (size_t i = 0; i < myMentees.size(); ++i) {
            double attPct = 0.0, avg = -1.0;
            int classes = 0;
            string examName, termName;
            string status = getStudentRiskDetails(myMentees[i], attPct, classes, avg, examName, termName);
            string trend = m4GetStudentTrend(myMentees[i]);
            cout << std::left << std::setw(14) << myMentees[i]
                 << std::setw(20) << getStudentName(myMentees[i])
                 << std::setw(12) << (devFmtDouble(attPct, 1) + "%")
                 << std::setw(10) << (avg >= 0.0 ? devFmtDouble(avg, 1) : string("N/A"))
                 << std::setw(16) << status
                 << trend << "\n";
        }
        cout << "--------------------------------------------------------------------------------\n\n";
        cout << "1. Add Note for a Mentee\n";
        cout << "2. View Notes of a Mentee\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            return;
        }
        string sid = readLineNonEmpty("Enter Mentee Student ID: ");
        if (!m4IsMenteeOf(mentors, sid, teacherId)) {
            cout << "Access denied: this student is not assigned to you.\n";
            pauseScreen();
            continue;
        }
        if (choice == 1) {
            string note = devReadBoundedLine("Enter Note (max 200 chars, no '|'): ", 200);
            if (note.empty()) {
                cout << "Cancelled.\n";
                pauseScreen();
                continue;
            }
            vector<M4MentorNote> notes = m4LoadMentorNotes();
            notes.push_back({ sid, teacherId, devToday(), note });
            if (!m4SaveMentorNotes(notes)) {
                cout << "Error: could not save note.\n";
            } else {
                logActivity(teacherId, "Added mentor note for student " + sid);
                cout << "Note saved.\n";
            }
        } else if (choice == 2) {
            cout << "\n--- Notes for " << getStudentName(sid) << " (" << sid << ") ---\n";
            m4PrintMenteeNotes(sid, 0);
        }
        pauseScreen();
    }
}

void viewMyMentor(string studentId) {
    cout << "\n===== Mentor Details =====\n";
    vector<M4Mentor> mentors = m4LoadMentors();
    int idx = m4FindMentorByStudent(mentors, studentId);
    if (idx < 0) {
        cout << "No mentor is currently assigned.\n";
        return;
    }
    string tid = mentors[idx].teacherId;
    cout << "Mentor Name   : " << getTeacherName(tid) << " (" << tid << ")\n";
    cout << "Subject       : " << getTeacherSubject(tid) << "\n";
    cout << "Phone         : " << getTeacherPhone(tid) << "\n";
    cout << "Assigned Date : " << mentors[idx].assignedDate << "\n\n";
    cout << "--- Latest Mentoring Notes ---\n";
    m4PrintMenteeNotes(studentId, 5);
}
