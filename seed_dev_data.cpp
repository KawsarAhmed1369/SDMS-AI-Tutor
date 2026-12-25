#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

using std::string;
using std::vector;

struct SeedStudent {
    string id;
    string name;
};

struct SeedResult {
    string id;
    string exam;
    int marks[5];
};

static vector<SeedStudent> loadSeedStudents() {
    vector<SeedStudent> list;
    vector<string> lines = devReadLines(STUDENT_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() >= 2) {
            list.push_back({ trim(f[0]), trim(f[1]) });
        }
    }
    return list;
}

static vector<string> loadSeedTeacherIds() {
    vector<string> list;
    vector<string> lines = devReadLines(TEACHER_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (!f.empty() && !trim(f[0]).empty()) {
            list.push_back(trim(f[0]));
        }
    }
    return list;
}

static double calcAvg(const int m[5]) {
    int sum = 0;
    for (int i = 0; i < 5; ++i) sum += m[i];
    return sum / 5.0;
}

static double calcGpa(const int m[5]) {
    for (int i = 0; i < 5; ++i) {
        if (m[i] < 33) return 0.0;
    }
    double sum = 0.0;
    for (int i = 0; i < 5; ++i) {
        if (m[i] >= 80) sum += 5.0;
        else if (m[i] >= 70) sum += 4.0;
        else if (m[i] >= 60) sum += 3.5;
        else if (m[i] >= 50) sum += 3.0;
        else if (m[i] >= 40) sum += 2.0;
        else sum += 1.0;
    }
    return sum / 5.0;
}

static string calcRiskStatus(double attPct, int classes, double avg) {
    bool lowMarks = avg < RISK_MARKS;
    bool lowAtt = (classes >= MIN_CLASSES_FOR_RISK) && (attPct < MIN_ATTENDANCE);
    if (lowAtt && lowMarks) return "AT RISK";
    if (lowAtt || lowMarks) return "Watch";
    if (classes >= MIN_CLASSES_FOR_RISK) return "OK";
    return "NOT ENOUGH DATA";
}

int main() {
    vector<SeedStudent> students = loadSeedStudents();
    vector<string> teachers = loadSeedTeacherIds();
    if (students.empty() || teachers.empty()) {
        std::cout << "students.txt or teachers.txt is empty. Nothing to seed.\n";
        return 1;
    }

    string yr = currentYear();
    string today = devToday();
    string midStart = yr + "-01-01";
    string midEnd = yr + "-06-30";
    string finStart = yr + "-07-01";
    string finEnd = yr + "-12-31";

    if (devReadLines(TERMS_FILE).empty()) {
        vector<string> termLines = {
            yr + "|Mid|" + midStart + "|" + midEnd,
            yr + "|Final|" + finStart + "|" + finEnd
        };
        devWriteLines(TERMS_FILE, termLines);
    }

    vector<string> attLines = devReadLines(ATTENDANCE_FILE);
    std::set<std::pair<string, string>> attKeys;
    for (size_t i = 0; i < attLines.size(); ++i) {
        vector<string> f = splitLine(attLines[i], SEP);
        if (f.size() == 3) {
            attKeys.insert({ trim(f[0]), trim(f[1]) });
        }
    }

    vector<string> finalDates;
    int offset = 1;
    while (finalDates.size() < 12 && offset < 60) {
        string d = devAddDays(today, -offset);
        offset++;
        if (d < finStart) break;
        if (devWeekdayIndex(d) == 5) continue;
        finalDates.push_back(d);
    }

    for (size_t sIdx = 0; sIdx < students.size(); ++sIdx) {
        const string& sid = students[sIdx].id;
        int existingInFinal = 0;
        for (size_t i = 0; i < attLines.size(); ++i) {
            vector<string> f = splitLine(attLines[i], SEP);
            if (f.size() == 3 && trim(f[1]) == sid && trim(f[0]) >= finStart && trim(f[0]) <= today) {
                existingInFinal++;
            }
        }
        int presentTarget = (sIdx == 1 || sIdx == 0) ? 7 : 11;
        for (size_t dIdx = 0; dIdx < finalDates.size() && existingInFinal < 12; ++dIdx) {
            const string& d = finalDates[dIdx];
            if (attKeys.find({ d, sid }) != attKeys.end()) continue;
            char st = (static_cast<int>(dIdx) < presentTarget) ? 'P' : 'A';
            attLines.push_back(d + SEP + sid + SEP + string(1, st));
            attKeys.insert({ d, sid });
            existingInFinal++;
        }
    }
    devWriteLines(ATTENDANCE_FILE, attLines);

    vector<string> resLines = devReadLines(RESULT_FILE);
    vector<SeedResult> results;
    std::set<std::pair<string, string>> resKeys;
    for (size_t i = 0; i < resLines.size(); ++i) {
        vector<string> f = splitLine(resLines[i], SEP);
        SeedResult r;
        int off = 0;
        if (f.size() == 6) {
            r.id = trim(f[0]);
            r.exam = "Mid";
            off = 1;
        } else if (f.size() == 7) {
            r.id = trim(f[0]);
            r.exam = trim(f[1]);
            off = 2;
        } else {
            continue;
        }
        bool ok = true;
        for (int j = 0; j < 5; ++j) {
            if (!devParseInt(trim(f[j + off]), r.marks[j])) {
                ok = false;
                break;
            }
        }
        if (ok && resKeys.find({ r.id, r.exam }) == resKeys.end()) {
            results.push_back(r);
            resKeys.insert({ r.id, r.exam });
        }
    }

    auto addResIfMissing = [&](const string& sid, const string& exam, int m0, int m1, int m2, int m3, int m4) {
        if (resKeys.find({ sid, exam }) != resKeys.end()) return;
        SeedResult r;
        r.id = sid;
        r.exam = exam;
        r.marks[0] = m0; r.marks[1] = m1; r.marks[2] = m2; r.marks[3] = m3; r.marks[4] = m4;
        results.push_back(r);
        resKeys.insert({ sid, exam });
    };

    for (size_t i = 0; i < students.size(); ++i) {
        if (i == 0) {
            addResIfMissing(students[i].id, "Mid", 80, 85, 30, 82, 88);
            addResIfMissing(students[i].id, "Final", 86, 88, 78, 84, 86);
        } else if (i == 1) {
            addResIfMissing(students[i].id, "Mid", 55, 58, 52, 54, 56);
            addResIfMissing(students[i].id, "Final", 34, 38, 30, 36, 37);
        } else if (i == 2) {
            addResIfMissing(students[i].id, "Mid", 80, 80, 70, 82, 80);
            addResIfMissing(students[i].id, "Final", 81, 80, 72, 82, 80);
        } else {
            addResIfMissing(students[i].id, "Mid", 70, 72, 68, 74, 71);
        }
    }

    vector<string> outResLines;
    for (size_t i = 0; i < results.size(); ++i) {
        std::ostringstream oss;
        oss << results[i].id << SEP << results[i].exam;
        for (int j = 0; j < 5; ++j) oss << SEP << results[i].marks[j];
        outResLines.push_back(oss.str());
    }
    devWriteLines(RESULT_FILE, outResLines);

    vector<string> perfLines;
    for (size_t i = 0; i < results.size(); ++i) {
        const SeedResult& r = results[i];
        string sDate = (r.exam == "Mid") ? midStart : finStart;
        string eDate = (r.exam == "Mid") ? midEnd : finEnd;
        if (eDate > today) eDate = today;
        int cls = 0, pres = 0;
        for (size_t a = 0; a < attLines.size(); ++a) {
            vector<string> f = splitLine(attLines[a], SEP);
            if (f.size() != 3) continue;
            string d = trim(f[0]);
            if (trim(f[1]) == r.id && d >= sDate && d <= eDate) {
                cls++;
                if (toLower(trim(f[2])) == "p") pres++;
            }
        }
        double attPct = (cls > 0) ? (pres * 100.0 / cls) : 0.0;
        double avg = calcAvg(r.marks);
        double gpa = calcGpa(r.marks);
        string status = calcRiskStatus(attPct, cls, avg);
        std::ostringstream oss;
        oss << r.id << SEP << yr << SEP << r.exam << SEP
            << devFmtDouble(avg, 2) << SEP << devFmtDouble(gpa, 2) << SEP
            << devFmtDouble(attPct, 2) << SEP << cls << SEP << status;
        perfLines.push_back(oss.str());
    }
    devWriteLines(PERFORMANCE_FILE, perfLines);

    if (devReadLines(MENTOR_FILE).empty()) {
        vector<string> mLines;
        for (size_t i = 0; i < students.size() && i < 2; ++i) {
            string tid = teachers[i % teachers.size()];
            mLines.push_back(students[i].id + SEP + tid + SEP + today);
        }
        devWriteLines(MENTOR_FILE, mLines);
    }

    if (devReadLines(MENTOR_NOTES_FILE).empty()) {
        vector<string> nLines;
        if (students.size() >= 1) {
            nLines.push_back(students[0].id + SEP + teachers[0] + SEP + today + SEP + "Great improvement in Physics, keep practicing.");
        }
        if (students.size() >= 2) {
            nLines.push_back(students[1].id + SEP + teachers[0] + SEP + today + SEP + "Needs regular attendance and extra math tutoring.");
        }
        devWriteLines(MENTOR_NOTES_FILE, nLines);
    }

    if (devReadLines(BOOKS_FILE).empty()) {
        vector<string> bLines = {
            "B001|Higher Mathematics|H. K. Das|Mathematics|5|4",
            "B002|Physics Principles|Halliday Resnick|Physics|4|3",
            "B003|Organic Chemistry|Morrison Boyd|Chemistry|4|4",
            "B004|English Grammar|Raymond Murphy|English|6|6",
            "B005|Programming in C++|Bjarne Stroustrup|ICT|5|5",
            "B006|World History|E. H. Gombrich|History|3|3",
            "B007|Debate Handbook|S. Rahman|Debate|3|3",
            "B008|Science Encyclopedia|DK Publishing|Science|4|4"
        };
        devWriteLines(BOOKS_FILE, bLines);
    }

    if (devReadLines(ISSUES_FILE).empty()) {
        vector<string> iLines;
        string onTimeIssue = devAddDays(today, -3);
        string onTimeDue = devAddDays(onTimeIssue, LIBRARY_LOAN_DAYS);
        iLines.push_back("B001|" + students[0].id + "|" + onTimeIssue + "|" + onTimeDue + "|-|0");
        string overdueSid = (students.size() > 1) ? students[1].id : students[0].id;
        string overdueIssue = devAddDays(today, -(LIBRARY_LOAN_DAYS + 4));
        string overdueDue = devAddDays(overdueIssue, LIBRARY_LOAN_DAYS);
        iLines.push_back("B002|" + overdueSid + "|" + overdueIssue + "|" + overdueDue + "|-|0");
        devWriteLines(ISSUES_FILE, iLines);
    }

    if (devReadLines(ACTIVITIES_FILE).empty()) {
        string t0 = teachers[0];
        vector<string> aLines = {
            "A001|Cricket Club|Sports|" + t0 + "|Sunday|20",
            "A002|Football Club|Sports|" + t0 + "|Tuesday|20",
            "A003|Art Club|Arts|" + t0 + "|Monday|15",
            "A004|Music Club|Music|" + t0 + "|Wednesday|15",
            "A005|Debate Club|Debate|" + t0 + "|Thursday|15",
            "A006|Science Club|Science|" + t0 + "|Saturday|15"
        };
        devWriteLines(ACTIVITIES_FILE, aLines);
    }

    if (devReadLines(ACTIVITY_MEMBERS_FILE).empty()) {
        vector<string> amLines;
        amLines.push_back("A001|" + students[0].id + "|" + today);
        amLines.push_back("A006|" + students[0].id + "|" + today);
        if (students.size() > 1) amLines.push_back("A003|" + students[1].id + "|" + today);
        if (students.size() > 2) amLines.push_back("A005|" + students[2].id + "|" + today);
        devWriteLines(ACTIVITY_MEMBERS_FILE, amLines);
    }

    if (devReadLines(TALENTS_FILE).empty()) {
        string t0 = teachers[0];
        string s0 = students[0].id;
        string s1 = (students.size() > 1) ? students[1].id : s0;
        string s2 = (students.size() > 2) ? students[2].id : s0;
        vector<string> tLines = {
            "TL001|" + s0 + "|Sports|Inter-Class Cricket Best Bowler|School|" + devAddDays(today, -20) + "|" + t0,
            "TL002|" + s0 + "|Science|District Science Fair 2nd Prize|District|" + devAddDays(today, -15) + "|" + t0,
            "TL003|" + s1 + "|Arts|Watercolor Painting Winner|School|" + devAddDays(today, -12) + "|" + t0,
            "TL004|" + s1 + "|Music|Annual Classical Song|School|" + devAddDays(today, -10) + "|" + t0,
            "TL005|" + s2 + "|Debate|National Parliamentary Debate|National|" + devAddDays(today, -8) + "|" + t0,
            "TL006|" + s2 + "|Science|Physics Olympiad Finalist|District|" + devAddDays(today, -6) + "|" + t0,
            "TL007|" + s0 + "|Debate|Class Debate Best Speaker|School|" + devAddDays(today, -4) + "|" + t0,
            "TL008|" + s2 + "|Other|Chess Championship Runner-Up|School|" + devAddDays(today, -2) + "|" + t0
        };
        devWriteLines(TALENTS_FILE, tLines);
    }

    if (devReadLines(EVENTS_FILE).empty()) {
        vector<string> eLines = {
            "E001|Annual Sports Day|" + devAddDays(today, 5) + "|09:00|13:00|Main Field|Sports",
            "E002|Winter Cultural Night|" + devAddDays(today, 10) + "|16:00|19:00|School Auditorium|Cultural",
            "E003|Science & Debate Expo|" + devAddDays(today, 15) + "|10:00|14:00|Science Hall|Academic"
        };
        devWriteLines(EVENTS_FILE, eLines);
    }

    if (devReadLines(EVENT_ROLES_FILE).empty()) {
        string t0 = teachers[0];
        string s0 = students[0].id;
        string s2 = (students.size() > 2) ? students[2].id : s0;
        vector<string> erLines = {
            "E001|" + t0 + "|T|Organizer",
            "E001|" + s0 + "|S|Performer",
            "E002|" + t0 + "|T|Judge",
            "E002|" + s2 + "|S|Host",
            "E003|" + s0 + "|S|Performer"
        };
        devWriteLines(EVENT_ROLES_FILE, erLines);
    }

    std::cout << "Development sample data seeded successfully.\n";
    return 0;
}
