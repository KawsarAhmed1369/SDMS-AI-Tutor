#include "functions.h"
#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using std::cout;
using std::string;
using std::vector;

struct RtSession {
    string studentId;
    string generatedDate;
    string day;
    string startTime;
    string endTime;
    string subject;
    int minutes;
    string note;
};

static const int RT_SUBJECTS = 5;
static const char* RT_SUBJECT_NAMES[RT_SUBJECTS] = {
    "Mathematics", "English", "Physics", "Chemistry", "ICT"
};

static string rtFormatTime(int totalMinutes) {
    int hh = (totalMinutes / 60) % 24;
    int mm = totalMinutes % 60;
    std::ostringstream oss;
    oss << std::setw(2) << std::setfill('0') << hh << ":"
        << std::setw(2) << std::setfill('0') << mm;
    return oss.str();
}

static vector<RtSession> rtLoadAllSessions() {
    vector<RtSession> list;
    vector<string> lines = devReadLines(ROUTINE_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 8) {
            continue;
        }
        RtSession s;
        s.studentId = trim(f[0]);
        s.generatedDate = trim(f[1]);
        s.day = trim(f[2]);
        s.startTime = trim(f[3]);
        s.endTime = trim(f[4]);
        s.subject = trim(f[5]);
        if (!devParseInt(trim(f[6]), s.minutes) || s.minutes <= 0) {
            continue;
        }
        s.note = trim(f[7]);
        if (s.studentId.empty() || s.day.empty() || s.subject.empty()) {
            continue;
        }
        if (!devIsValidTime(s.startTime) || !devIsValidTime(s.endTime)) {
            continue;
        }
        list.push_back(s);
    }
    return list;
}

static bool rtSaveAllSessions(const vector<RtSession>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].studentId << SEP
            << list[i].generatedDate << SEP
            << list[i].day << SEP
            << list[i].startTime << SEP
            << list[i].endTime << SEP
            << list[i].subject << SEP
            << list[i].minutes << SEP
            << (list[i].note.empty() ? "-" : list[i].note);
        lines.push_back(oss.str());
    }
    return devWriteLines(ROUTINE_FILE, lines);
}

static bool rtHasRoutine(const string& studentId) {
    vector<RtSession> all = rtLoadAllSessions();
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].studentId == studentId) {
            return true;
        }
    }
    return false;
}

static int rtReadHoursPerDay() {
    while (true) {
        cout << "Enter study hours per day (1-" << ROUTINE_MAX_HOURS_PER_DAY << ", press Enter for 3): ";
        string line;
        if (!std::getline(std::cin, line)) {
            return 3;
        }
        line = trim(line);
        if (line.empty()) {
            return 3;
        }
        int val = 0;
        if (devParseInt(line, val) && val >= 1 && val <= ROUTINE_MAX_HOURS_PER_DAY) {
            return val;
        }
        cout << "Invalid input. Enter a number from 1 to " << ROUTINE_MAX_HOURS_PER_DAY << ".\n";
    }
}

static string rtReadStartTime() {
    while (true) {
        cout << "Enter daily start time HH:MM (press Enter for 17:00): ";
        string line;
        if (!std::getline(std::cin, line)) {
            return "17:00";
        }
        line = trim(line);
        if (line.empty()) {
            return "17:00";
        }
        if (devIsValidTime(line)) {
            return line;
        }
        cout << "Invalid time. Use 24-hour HH:MM format (example: 17:00 or 18:30).\n";
    }
}

static bool rtContainsDay(const vector<string>& days, const string& day) {
    for (size_t i = 0; i < days.size(); ++i) {
        if (days[i] == day) {
            return true;
        }
    }
    return false;
}

static void rtPrintSessionsTable(const vector<RtSession>& sessions) {
    cout << std::left << std::setw(12) << "Day"
         << std::setw(15) << "Session Time"
         << std::setw(15) << "Subject"
         << std::setw(10) << "Minutes"
         << "Note\n";
    cout << "--------------------------------------------------------------------------\n";
    for (size_t i = 0; i < sessions.size(); ++i) {
        string range = sessions[i].startTime + "-" + sessions[i].endTime;
        cout << std::left << std::setw(12) << sessions[i].day
             << std::setw(15) << range
             << std::setw(15) << sessions[i].subject
             << std::setw(10) << sessions[i].minutes
             << sessions[i].note << "\n";
    }
    cout << "--------------------------------------------------------------------------\n";
}

static void rtGenerateRoutine(const string& studentId) {
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }

    if (rtHasRoutine(studentId)) {
        if (!readYesNo("A study routine already exists. Replace it? (y/n): ")) {
            cout << "Cancelled.\n";
            return;
        }
    }

    cout << "\nSelect study days:\n";
    cout << "  1. Saturday to Thursday (6 days, Friday off)\n";
    cout << "  2. Sunday to Thursday (5 days)\n";
    cout << "  3. All 7 days\n";
    cout << "Enter choice (1-3): ";
    int dayChoice = readInt(1, 3);

    vector<string> studyDays;
    if (dayChoice == 1) {
        studyDays = {"Saturday", "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday"};
    } else if (dayChoice == 2) {
        studyDays = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday"};
    } else {
        studyDays = {"Saturday", "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};
    }

    int hoursPerDay = rtReadHoursPerDay();
    string startTime = rtReadStartTime();
    int startMin = devTimeToMinutes(startTime);

    string latestExam = getLatestExamName(studentId);
    double avg = -1.0;
    double gpa = 0.0;
    bool pass = false;
    int marks[RT_SUBJECTS] = {0, 0, 0, 0, 0};
    bool hasResult = (!latestExam.empty() && getStudentExamResult(studentId, latestExam, avg, gpa, pass, marks));

    int weights[RT_SUBJECTS];
    int weakestIdx = 0;
    if (hasResult) {
        int lowestMark = 101;
        for (int i = 0; i < RT_SUBJECTS; ++i) {
            int m = marks[i];
            if (m < 0) {
                m = 0;
            }
            if (m > 100) {
                m = 100;
            }
            weights[i] = (100 - m) + 20;
            if (m < lowestMark) {
                lowestMark = m;
                weakestIdx = i;
            }
        }
    } else {
        for (int i = 0; i < RT_SUBJECTS; ++i) {
            weights[i] = 1;
        }
        weakestIdx = 0;
    }

    double attPct = 0.0;
    int classes = 0;
    double riskAvg = -1.0;
    string riskExam;
    string termName;
    string riskStatus = getStudentRiskDetails(studentId, attPct, classes, riskAvg, riskExam, termName);
    bool isRisk = (riskStatus == "AT RISK" || riskStatus == "Watch");

    vector<string> actDays = getStudentActivityDays(studentId);
    vector<string> fnDays = getStudentUpcomingEventDays(studentId, 7);

    int baseBlocksPerDay = (hoursPerDay * 60) / ROUTINE_BLOCK_MINUTES;
    int maxBlocksPerDay = (ROUTINE_MAX_HOURS_PER_DAY * 60) / ROUTINE_BLOCK_MINUTES;
    int numDays = static_cast<int>(studyDays.size());

    vector<int> dayCap(numDays, 0);
    vector<int> dayType(numDays, 0);
    vector<bool> dayHasRiskExtra(numDays, false);
    vector<string> dayNoteTag(numDays, "-");
    vector<string> notes;

    for (int d = 0; d < numDays; ++d) {
        const string& dayName = studyDays[d];
        if (rtContainsDay(fnDays, dayName)) {
            dayType[d] = 2;
            dayCap[d] = 1;
            dayNoteTag[d] = "Function day (light)";
            notes.push_back(dayName + ": light day (1 revision block of " + string(RT_SUBJECT_NAMES[weakestIdx]) + ") due to upcoming function role.");
        } else if (rtContainsDay(actDays, dayName)) {
            dayType[d] = 1;
            dayCap[d] = std::max(1, baseBlocksPerDay - 2);
            dayNoteTag[d] = "Activity day (-2 blocks)";
            notes.push_back(dayName + ": reduced by 2 blocks (minimum 1) due to joined activity.");
        } else {
            dayType[d] = 0;
            dayCap[d] = baseBlocksPerDay;
            if (isRisk && dayCap[d] < maxBlocksPerDay) {
                dayCap[d] += 1;
                dayHasRiskExtra[d] = true;
                dayNoteTag[d] = "Risk (+1 block)";
            }
        }

        int capBeforeMidnight = dayCap[d];
        while (dayCap[d] > 0) {
            int k = dayCap[d];
            int worstDuration = k * ROUTINE_BLOCK_MINUTES + (k - 1) * ROUTINE_BREAK_MINUTES;
            if (startMin + worstDuration < 1440) {
                break;
            }
            dayCap[d]--;
        }
        if (dayCap[d] < capBeforeMidnight) {
            if (dayNoteTag[d] == "-") {
                dayNoteTag[d] = "Midnight cap";
            } else {
                dayNoteTag[d] += ", Midnight cap";
            }
            notes.push_back(dayName + ": reduced blocks to fit before 24:00.");
            if (dayCap[d] == 0) {
                dayHasRiskExtra[d] = false;
            }
        }
    }

    if (isRisk) {
        int extraCount = 0;
        for (int d = 0; d < numDays; ++d) {
            if (dayHasRiskExtra[d]) {
                extraCount++;
            }
        }
        if (extraCount > 0) {
            notes.push_back("Risk status (" + riskStatus + "): added 1 extra " +
                            string(RT_SUBJECT_NAMES[weakestIdx]) + " block on " +
                            std::to_string(extraCount) + " normal study day(s).");
        }
    }

    int totalBlocks = 0;
    int fixedWeakBlocks = 0;
    for (int d = 0; d < numDays; ++d) {
        totalBlocks += dayCap[d];
        if (dayType[d] == 2 && dayCap[d] >= 1) {
            fixedWeakBlocks++;
        } else if (dayHasRiskExtra[d] && dayCap[d] >= 1) {
            fixedWeakBlocks++;
        }
    }

    if (totalBlocks == 0) {
        cout << "\nNo study blocks fit before midnight with start time " << startTime << ". Choose an earlier start time.\n";
        return;
    }

    int remainingToDistribute = totalBlocks - fixedWeakBlocks;
    int sumW = 0;
    for (int i = 0; i < RT_SUBJECTS; ++i) {
        sumW += weights[i];
    }

    int alloc[RT_SUBJECTS] = {0, 0, 0, 0, 0};
    int rem[RT_SUBJECTS] = {0, 0, 0, 0, 0};
    int assigned = 0;

    for (int i = 0; i < RT_SUBJECTS; ++i) {
        alloc[i] = (remainingToDistribute * weights[i]) / sumW;
        rem[i] = (remainingToDistribute * weights[i]) % sumW;
        assigned += alloc[i];
    }

    int leftover = remainingToDistribute - assigned;
    for (int step = 0; step < leftover; ++step) {
        int best = -1;
        for (int i = 0; i < RT_SUBJECTS; ++i) {
            if (best < 0 || rem[i] > rem[best]) {
                best = i;
            } else if (rem[i] == rem[best] && hasResult && marks[i] < marks[best]) {
                best = i;
            }
        }
        if (best >= 0) {
            alloc[best]++;
            rem[best] = -1;
        }
    }

    alloc[weakestIdx] += fixedWeakBlocks;

    if (totalBlocks >= RT_SUBJECTS) {
        for (int i = 0; i < RT_SUBJECTS; ++i) {
            if (alloc[i] == 0) {
                int donor = -1;
                for (int j = 0; j < RT_SUBJECTS; ++j) {
                    if (alloc[j] > 1 && (donor < 0 || alloc[j] > alloc[donor])) {
                        donor = j;
                    }
                }
                if (donor >= 0) {
                    alloc[donor]--;
                    alloc[i]++;
                }
            }
        }
    }

    int summaryBlocks[RT_SUBJECTS];
    for (int i = 0; i < RT_SUBJECTS; ++i) {
        summaryBlocks[i] = alloc[i];
    }

    vector<vector<int>> grid(numDays);
    for (int d = 0; d < numDays; ++d) {
        grid[d].assign(dayCap[d], -1);
    }

    for (int d = 0; d < numDays; ++d) {
        if (dayCap[d] <= 0) {
            continue;
        }
        if (dayType[d] == 2) {
            grid[d][0] = weakestIdx;
            if (alloc[weakestIdx] > 0) {
                alloc[weakestIdx]--;
            }
        }
    }

    for (int d = 0; d < numDays; ++d) {
        if (dayCap[d] <= 0 || dayType[d] == 2) {
            continue;
        }
        if (alloc[weakestIdx] > 0 && grid[d][0] == -1) {
            grid[d][0] = weakestIdx;
            alloc[weakestIdx]--;
        }
    }

    int maxSlots = 0;
    for (int d = 0; d < numDays; ++d) {
        if (dayCap[d] > maxSlots) {
            maxSlots = dayCap[d];
        }
    }

    int cursor = (weakestIdx + 1) % RT_SUBJECTS;
    for (int slot = 0; slot < maxSlots; ++slot) {
        for (int d = 0; d < numDays; ++d) {
            if (slot >= dayCap[d] || grid[d][slot] != -1) {
                continue;
            }
            int chosen = -1;
            for (int tries = 0; tries < RT_SUBJECTS; ++tries) {
                int cand = (cursor + tries) % RT_SUBJECTS;
                if (alloc[cand] <= 0) {
                    continue;
                }
                if (slot >= 2 && grid[d][slot - 1] == cand && grid[d][slot - 2] == cand) {
                    continue;
                }
                chosen = cand;
                break;
            }
            if (chosen < 0) {
                for (int tries = 0; tries < RT_SUBJECTS; ++tries) {
                    int cand = (cursor + tries) % RT_SUBJECTS;
                    if (alloc[cand] > 0) {
                        chosen = cand;
                        break;
                    }
                }
            }
            if (chosen >= 0) {
                grid[d][slot] = chosen;
                alloc[chosen]--;
                cursor = (chosen + 1) % RT_SUBJECTS;
            }
        }
    }

    string today = devToday();
    vector<RtSession> generated;

    for (int d = 0; d < numDays; ++d) {
        if (dayCap[d] == 0) {
            continue;
        }
        int curTime = startMin;
        int idx = 0;
        while (idx < dayCap[d]) {
            int subj = grid[d][idx];
            int count = 1;
            if (idx + 1 < dayCap[d] && grid[d][idx + 1] == subj) {
                count = 2;
            }
            int duration = count * ROUTINE_BLOCK_MINUTES;
            if (curTime + duration >= 1440) {
                break;
            }
            RtSession s;
            s.studentId = studentId;
            s.generatedDate = today;
            s.day = studyDays[d];
            s.startTime = rtFormatTime(curTime);
            s.endTime = rtFormatTime(curTime + duration);
            s.subject = RT_SUBJECT_NAMES[subj];
            s.minutes = duration;
            s.note = dayNoteTag[d];
            generated.push_back(s);
            curTime += duration + ROUTINE_BREAK_MINUTES;
            idx += count;
        }
    }

    vector<RtSession> all = rtLoadAllSessions();
    vector<RtSession> updated;
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].studentId != studentId) {
            updated.push_back(all[i]);
        }
    }
    for (size_t i = 0; i < generated.size(); ++i) {
        updated.push_back(generated[i]);
    }

    if (!rtSaveAllSessions(updated)) {
        cout << "Failed to save study routine.\n";
        return;
    }

    logActivity(studentId, "Generated study routine");

    cout << "\n===== Generated Weekly Study Routine =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n";
    cout << "Generated Date: " << today << " | Risk Status: " << riskStatus << "\n\n";
    rtPrintSessionsTable(generated);

    cout << "\nWeekly Subject Summary:\n";
    int maxBlocksSubj = summaryBlocks[0];
    for (int i = 1; i < RT_SUBJECTS; ++i) {
        if (summaryBlocks[i] > maxBlocksSubj) {
            maxBlocksSubj = summaryBlocks[i];
        }
    }
    for (int i = 0; i < RT_SUBJECTS; ++i) {
        int mins = summaryBlocks[i] * ROUTINE_BLOCK_MINUTES;
        cout << "  " << std::left << std::setw(13) << RT_SUBJECT_NAMES[i] << ": "
             << std::setw(4) << mins << " min";
        if (!hasResult) {
            cout << " (equal weight - no exam result yet)";
        } else if (i == weakestIdx) {
            cout << " (most priority - latest mark is " << marks[i] << ")";
        } else if (summaryBlocks[i] == maxBlocksSubj) {
            cout << " (high priority - latest mark is " << marks[i] << ")";
        } else {
            cout << " (latest mark: " << marks[i] << ")";
        }
        cout << "\n";
    }

    if (!notes.empty()) {
        cout << "\nAdjustment Notes:\n";
        for (size_t i = 0; i < notes.size(); ++i) {
            cout << "  - " << notes[i] << "\n";
        }
    }
}

void viewSavedRoutine(string studentId) {
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    vector<RtSession> all = rtLoadAllSessions();
    vector<RtSession> mine;
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].studentId == studentId) {
            mine.push_back(all[i]);
        }
    }
    cout << "\n===== Saved Study Routine =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n";
    if (mine.empty()) {
        cout << "No study routine has been generated for this student yet.\n";
        return;
    }
    cout << "Generated Date: " << mine[0].generatedDate << "\n\n";
    rtPrintSessionsTable(mine);

    int subjMins[RT_SUBJECTS] = {0, 0, 0, 0, 0};
    for (size_t i = 0; i < mine.size(); ++i) {
        for (int j = 0; j < RT_SUBJECTS; ++j) {
            if (mine[i].subject == RT_SUBJECT_NAMES[j]) {
                subjMins[j] += mine[i].minutes;
            }
        }
    }
    cout << "\nWeekly Subject Totals:\n";
    for (int j = 0; j < RT_SUBJECTS; ++j) {
        cout << "  " << std::left << std::setw(13) << RT_SUBJECT_NAMES[j] << ": " << subjMins[j] << " min\n";
    }
}

void studentRoutineMenu(string studentId) {
    while (true) {
        clearScreen();
        cout << "===== My Study Routine =====\n";
        cout << "1. Generate / Regenerate Study Routine\n";
        cout << "2. View Saved Study Routine\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            rtGenerateRoutine(studentId);
        } else if (choice == 2) {
            viewSavedRoutine(studentId);
        }
        pauseScreen();
    }
}

