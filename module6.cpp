#include "functions.h"
#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <vector>

using std::cout;
using std::vector;

struct M6Activity {
    string id;
    string name;
    string category;
    string teacherId;
    string day;
    int capacity;
};

struct M6ActivityMember {
    string activityId;
    string studentId;
    string joinDate;
};

struct M6Talent {
    string id;
    string studentId;
    string category;
    string title;
    string level;
    string date;
    string teacherId;
};

static vector<M6Activity> m6LoadActivities() {
    vector<M6Activity> list;
    vector<string> lines = devReadLines(ACTIVITIES_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 6) {
            continue;
        }
        M6Activity a;
        a.id = trim(f[0]);
        a.name = trim(f[1]);
        a.category = trim(f[2]);
        a.teacherId = trim(f[3]);
        a.day = trim(f[4]);
        if (!devParseInt(trim(f[5]), a.capacity) || a.capacity < 1) {
            continue;
        }
        if (a.id.empty() || a.name.empty()) {
            continue;
        }
        list.push_back(a);
    }
    return list;
}

static bool m6SaveActivities(const vector<M6Activity>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].id << SEP << list[i].name << SEP << list[i].category << SEP
            << list[i].teacherId << SEP << list[i].day << SEP << list[i].capacity;
        lines.push_back(oss.str());
    }
    return devWriteLines(ACTIVITIES_FILE, lines);
}

static vector<M6ActivityMember> m6LoadMembers() {
    vector<M6ActivityMember> list;
    vector<string> lines = devReadLines(ACTIVITY_MEMBERS_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 3) {
            continue;
        }
        M6ActivityMember m;
        m.activityId = trim(f[0]);
        m.studentId = trim(f[1]);
        m.joinDate = trim(f[2]);
        if (m.activityId.empty() || m.studentId.empty()) {
            continue;
        }
        list.push_back(m);
    }
    return list;
}

static bool m6SaveMembers(const vector<M6ActivityMember>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].activityId + SEP + list[i].studentId + SEP + list[i].joinDate);
    }
    return devWriteLines(ACTIVITY_MEMBERS_FILE, lines);
}

static int m6FindActivity(const vector<M6Activity>& list, const string& id) {
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static int m6CountActivityMembers(const vector<M6ActivityMember>& members, const string& activityId) {
    int count = 0;
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].activityId == activityId) {
            count++;
        }
    }
    return count;
}

static int m6CountStudentActivities(const vector<M6ActivityMember>& members, const string& studentId) {
    int count = 0;
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].studentId == studentId) {
            count++;
        }
    }
    return count;
}

static bool m6IsStudentInActivity(const vector<M6ActivityMember>& members, const string& activityId, const string& studentId) {
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].activityId == activityId && members[i].studentId == studentId) {
            return true;
        }
    }
    return false;
}

static void m6PrintActivitiesTable(const vector<M6Activity>& list, const vector<M6ActivityMember>& members) {
    if (list.empty()) {
        cout << "No activities found.\n";
        return;
    }
    cout << std::left << std::setw(8) << "ID"
         << std::setw(22) << "Name"
         << std::setw(10) << "Category"
         << std::setw(12) << "Day"
         << std::setw(20) << "In-Charge"
         << "Seats (Left/Cap)\n";
    cout << "------------------------------------------------------------------------------------\n";
    for (size_t i = 0; i < list.size(); ++i) {
        int used = m6CountActivityMembers(members, list[i].id);
        int left = list[i].capacity - used;
        if (left < 0) {
            left = 0;
        }
        string tName = teacherExists(list[i].teacherId) ? getTeacherName(list[i].teacherId) : list[i].teacherId;
        cout << std::left << std::setw(8) << list[i].id
             << std::setw(22) << list[i].name
             << std::setw(10) << list[i].category
             << std::setw(12) << list[i].day
             << std::setw(20) << tName
             << left << "/" << list[i].capacity << "\n";
    }
    cout << "------------------------------------------------------------------------------------\n";
}

static void m6CreateActivity() {
    cout << "\n===== Create Activity =====\n";
    string name = devReadBoundedLine("Activity Name: ", 60);
    if (name.empty()) {
        return;
    }
    vector<M6Activity> list = m6LoadActivities();
    string lowerName = toLower(name);
    for (size_t i = 0; i < list.size(); ++i) {
        if (toLower(list[i].name) == lowerName) {
            cout << "An activity with this name already exists.\n";
            return;
        }
    }

    const vector<string>& cats = devTalentCategories();
    int catIdx = devChooseFromList("Select Category:", cats);
    string tid = readLineNonEmpty("In-Charge Teacher ID: ");
    if (!teacherExists(tid)) {
        cout << "Teacher not found.\n";
        return;
    }
    const vector<string>& days = devWeekdays();
    int dayIdx = devChooseFromList("Select Day of Week:", days);
    cout << "Capacity (1-100): ";
    int cap = readInt(1, 100);

    vector<string> ids;
    for (size_t i = 0; i < list.size(); ++i) {
        ids.push_back(list[i].id);
    }
    string newId = devNextPrefixedId(ids, "A", 3);
    list.push_back({ newId, name, cats[catIdx], tid, days[dayIdx], cap });
    if (!m6SaveActivities(list)) {
        cout << "Error: could not save activities.\n";
        return;
    }
    logActivity("admin", "Created activity " + newId + " (" + name + ")");
    cout << "Activity created with ID: " << newId << "\n";
}

static void m6EditActivity() {
    cout << "\n===== Edit Activity =====\n";
    vector<M6Activity> list = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    m6PrintActivitiesTable(list, members);
    if (list.empty()) {
        return;
    }
    string id = readLineNonEmpty("Enter Activity ID to edit: ");
    int idx = m6FindActivity(list, id);
    if (idx < 0) {
        cout << "Activity not found.\n";
        return;
    }
    int used = m6CountActivityMembers(members, id);
    cout << "Current Capacity: " << list[idx].capacity << " (Current members: " << used << ")\n";
    int minCap = (used > 1) ? used : 1;
    cout << "New Capacity (" << minCap << "-100): ";
    list[idx].capacity = readInt(minCap, 100);

    cout << "Current In-Charge Teacher: " << getTeacherName(list[idx].teacherId) << " (" << list[idx].teacherId << ")\n";
    if (readYesNo("Change in-charge teacher? (y/n): ")) {
        string tid = readLineNonEmpty("New Teacher ID: ");
        if (!teacherExists(tid)) {
            cout << "Teacher not found. In-charge teacher unchanged.\n";
        } else {
            list[idx].teacherId = tid;
        }
    }

    if (!m6SaveActivities(list)) {
        cout << "Error: could not save activities.\n";
        return;
    }
    logActivity("admin", "Updated activity " + id);
    cout << "Activity updated.\n";
}

static void m6DeleteActivity() {
    cout << "\n===== Delete Activity =====\n";
    vector<M6Activity> list = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    m6PrintActivitiesTable(list, members);
    if (list.empty()) {
        return;
    }
    string id = readLineNonEmpty("Enter Activity ID to delete: ");
    int idx = m6FindActivity(list, id);
    if (idx < 0) {
        cout << "Activity not found.\n";
        return;
    }
    cout << "Activity: " << list[idx].name << " (" << id << ")\n";
    if (!readYesNo("Delete this activity and remove all its members? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    list.erase(list.begin() + idx);
    vector<M6ActivityMember> keptMembers;
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].activityId != id) {
            keptMembers.push_back(members[i]);
        }
    }
    if (!m6SaveActivities(list) || !m6SaveMembers(keptMembers)) {
        cout << "Error: could not save changes.\n";
        return;
    }
    logActivity("admin", "Deleted activity " + id);
    cout << "Activity deleted.\n";
}

void manageActivitiesAdmin() {
    while (true) {
        clearScreen();
        cout << "===== Extra Activities (Admin) =====\n";
        cout << "1. Create Activity\n";
        cout << "2. List All Activities\n";
        cout << "3. Edit Activity\n";
        cout << "4. Delete Activity\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m6CreateActivity();
        } else if (choice == 2) {
            m6PrintActivitiesTable(m6LoadActivities(), m6LoadMembers());
        } else if (choice == 3) {
            m6EditActivity();
        } else if (choice == 4) {
            m6DeleteActivity();
        }
        pauseScreen();
    }
}

static void m6PrintStudentActivities(const string& studentId) {
    vector<M6Activity> list = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    int count = 0;
    cout << std::left << std::setw(8) << "ID"
         << std::setw(22) << "Name"
         << std::setw(10) << "Category"
         << std::setw(12) << "Day"
         << "Joined\n";
    cout << "------------------------------------------------------------------\n";
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].studentId != studentId) {
            continue;
        }
        int idx = m6FindActivity(list, members[i].activityId);
        if (idx < 0) {
            continue;
        }
        cout << std::left << std::setw(8) << list[idx].id
             << std::setw(22) << list[idx].name
             << std::setw(10) << list[idx].category
             << std::setw(12) << list[idx].day
             << members[i].joinDate << "\n";
        count++;
    }
    cout << "------------------------------------------------------------------\n";
    if (count == 0) {
        cout << "Not joined in any activity yet.\n";
    }
}

void studentActivitiesMenu(string studentId) {
    while (true) {
        clearScreen();
        cout << "===== Extra Activities =====\n";
        cout << "1. List All Activities\n";
        cout << "2. Join Activity\n";
        cout << "3. Leave Activity\n";
        cout << "4. My Activities\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m6PrintActivitiesTable(m6LoadActivities(), m6LoadMembers());
        } else if (choice == 2) {
            vector<M6Activity> list = m6LoadActivities();
            vector<M6ActivityMember> members = m6LoadMembers();
            m6PrintActivitiesTable(list, members);
            if (!list.empty()) {
                string actId = readLineNonEmpty("Enter Activity ID to join: ");
                int idx = m6FindActivity(list, actId);
                if (idx < 0) {
                    cout << "Activity not found.\n";
                } else if (m6IsStudentInActivity(members, actId, studentId)) {
                    cout << "You have already joined this activity.\n";
                } else if (m6CountActivityMembers(members, actId) >= list[idx].capacity) {
                    cout << "Sorry, this activity is full.\n";
                } else if (m6CountStudentActivities(members, studentId) >= MAX_ACTIVITIES_PER_STUDENT) {
                    cout << "You can join at most " << MAX_ACTIVITIES_PER_STUDENT << " activities.\n";
                } else {
                    double att = 0.0, avg = -1.0;
                    int cls = 0;
                    string ex, tm;
                    string risk = getStudentRiskDetails(studentId, att, cls, avg, ex, tm);
                    bool proceed = true;
                    if (risk == "AT RISK" || risk == "Watch") {
                        cout << "Warning (" << risk << "): " << getStudentRiskLine(studentId) << "\n";
                        cout << "Please focus on studies first.\n";
                        proceed = readYesNo("Do you still want to join this activity? (y/n): ");
                    }
                    if (proceed) {
                        members.push_back({ actId, studentId, devToday() });
                        if (m6SaveMembers(members)) {
                            logActivity(studentId, "Joined activity " + actId);
                            cout << "Joined " << list[idx].name << " successfully!\n";
                        } else {
                            cout << "Error: could not save membership.\n";
                        }
                    } else {
                        cout << "Join cancelled.\n";
                    }
                }
            }
        } else if (choice == 3) {
            m6PrintStudentActivities(studentId);
            string actId = readLineNonEmpty("Enter Activity ID to leave: ");
            vector<M6ActivityMember> members = m6LoadMembers();
            int found = -1;
            for (size_t i = 0; i < members.size(); ++i) {
                if (members[i].activityId == actId && members[i].studentId == studentId) {
                    found = static_cast<int>(i);
                    break;
                }
            }
            if (found < 0) {
                cout << "You are not a member of that activity.\n";
            } else if (readYesNo("Confirm leaving this activity? (y/n): ")) {
                members.erase(members.begin() + found);
                if (m6SaveMembers(members)) {
                    logActivity(studentId, "Left activity " + actId);
                    cout << "Left activity " << actId << ".\n";
                } else {
                    cout << "Error: could not save membership.\n";
                }
            }
        } else if (choice == 4) {
            cout << "\n--- My Activities ---\n";
            m6PrintStudentActivities(studentId);
        }
        pauseScreen();
    }
}

void teacherActivitiesView(string teacherId) {
    cout << "\n===== My Activities (In-Charge) =====\n";
    vector<M6Activity> list = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    int found = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].teacherId != teacherId) {
            continue;
        }
        found++;
        cout << "\n[" << list[i].id << "] " << list[i].name
             << " (" << list[i].category << ", " << list[i].day
             << ", Capacity: " << list[i].capacity << ")\n";
        cout << std::left << std::setw(14) << "Student ID"
             << std::setw(22) << "Name"
             << "Class\n";
        cout << "--------------------------------------------\n";
        int mCount = 0;
        for (size_t j = 0; j < members.size(); ++j) {
            if (members[j].activityId != list[i].id) {
                continue;
            }
            string sid = members[j].studentId;
            string sName = studentExists(sid) ? getStudentName(sid) : "Unknown";
            int cls = getStudentClass(sid);
            cout << std::left << std::setw(14) << sid
                 << std::setw(22) << sName
                 << (cls > 0 ? std::to_string(cls) : string("-")) << "\n";
            mCount++;
        }
        if (mCount == 0) {
            cout << "No members yet.\n";
        }
    }
    if (found == 0) {
        cout << "You are not in charge of any activity.\n";
    }
}

void parentActivitiesView(string studentId) {
    cout << "\n===== Child's Activities =====\n";
    m6PrintStudentActivities(studentId);
}

static vector<M6Talent> m6LoadTalents() {
    vector<M6Talent> list;
    vector<string> lines = devReadLines(TALENTS_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 7) {
            continue;
        }
        M6Talent t;
        t.id = trim(f[0]);
        t.studentId = trim(f[1]);
        t.category = trim(f[2]);
        t.title = trim(f[3]);
        t.level = trim(f[4]);
        t.date = trim(f[5]);
        t.teacherId = trim(f[6]);
        if (t.id.empty() || t.studentId.empty() || devTalentPoints(t.level) == 0) {
            continue;
        }
        list.push_back(t);
    }
    return list;
}

static bool m6SaveTalents(const vector<M6Talent>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].id + SEP + list[i].studentId + SEP + list[i].category + SEP +
                        list[i].title + SEP + list[i].level + SEP + list[i].date + SEP + list[i].teacherId);
    }
    return devWriteLines(TALENTS_FILE, lines);
}

static vector<string> m6StudentActivitiesInCategory(const string& studentId, const string& category) {
    vector<M6Activity> acts = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    vector<string> names;
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].studentId != studentId) {
            continue;
        }
        int idx = m6FindActivity(acts, members[i].activityId);
        if (idx >= 0 && acts[idx].category == category) {
            names.push_back(acts[idx].name);
        }
    }
    return names;
}

static vector<string> m6ActivitiesInCategory(const string& category) {
    vector<M6Activity> acts = m6LoadActivities();
    vector<string> names;
    for (size_t i = 0; i < acts.size(); ++i) {
        if (acts[i].category == category) {
            names.push_back(acts[i].name);
        }
    }
    return names;
}

static void m6EnterTalent(const string& actorId) {
    cout << "\n===== Enter Talent Achievement =====\n";
    string sid = readLineNonEmpty("Student ID: ");
    if (!studentExists(sid)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "Student: " << getStudentName(sid) << " (" << sid << ")\n";
    const vector<string>& cats = devTalentCategories();
    int catIdx = devChooseFromList("Select Category:", cats);
    string title = devReadBoundedLine("Achievement Title (max 80 chars, no '|'): ", 80);
    if (title.empty()) {
        return;
    }
    const vector<string>& levels = devTalentLevels();
    int lvlIdx = devChooseFromList("Select Level (1=School 1pt, 2=District 2pt, 3=National 3pt):", levels);
    string dateStr = devReadDate("Achievement Date (YYYY-MM-DD, not future): ", false, true);

    vector<M6Talent> talents = m6LoadTalents();
    vector<string> ids;
    for (size_t i = 0; i < talents.size(); ++i) {
        ids.push_back(talents[i].id);
    }
    string newId = devNextPrefixedId(ids, "TL", 3);
    talents.push_back({ newId, sid, cats[catIdx], title, levels[lvlIdx], dateStr, actorId });
    if (!m6SaveTalents(talents)) {
        cout << "Error: could not save talent entry.\n";
        return;
    }
    logActivity(actorId, "Recorded talent " + newId + " for student " + sid);
    int pts = devTalentPoints(levels[lvlIdx]);
    cout << "Talent saved (" << newId << "). Points awarded: " << pts << "\n";

    vector<string> joinedInCat = m6StudentActivitiesInCategory(sid, cats[catIdx]);
    if (joinedInCat.empty()) {
        vector<string> available = m6ActivitiesInCategory(cats[catIdx]);
        if (!available.empty()) {
            cout << "Suggestion: join ";
            for (size_t i = 0; i < available.size(); ++i) {
                if (i > 0) cout << ", ";
                cout << available[i];
            }
            cout << "\n";
        }
    }
}

void viewStudentTalentProfile(string studentId, bool canConfirmAcademic, string actorId) {
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "\n===== Talent Profile =====\n";
    cout << "Student: " << getStudentName(studentId) << " (" << studentId << ")\n\n";

    vector<M6Talent> talents = m6LoadTalents();
    const vector<string>& cats = devTalentCategories();
    int grandTotal = 0;
    bool hasAny = false;

    for (size_t c = 0; c < cats.size(); ++c) {
        int catPts = 0;
        vector<M6Talent> catItems;
        for (size_t i = 0; i < talents.size(); ++i) {
            if (talents[i].studentId == studentId && talents[i].category == cats[c]) {
                catItems.push_back(talents[i]);
                catPts += devTalentPoints(talents[i].level);
            }
        }
        if (catItems.empty()) {
            continue;
        }
        hasAny = true;
        grandTotal += catPts;
        cout << "[" << cats[c] << "] (Points: " << catPts << ")\n";
        for (size_t i = 0; i < catItems.size(); ++i) {
            cout << "  - " << catItems[i].id << " | " << catItems[i].title
                 << " | " << catItems[i].level << " (" << devTalentPoints(catItems[i].level) << " pt)"
                 << " | " << catItems[i].date << "\n";
        }
    }
    if (!hasAny) {
        cout << "No talent achievements recorded yet.\n";
    }
    cout << "Total Talent Points: " << grandTotal << "\n\n";

    cout << "--- Joined Activities (Interest, 0 points) ---\n";
    m6PrintStudentActivities(studentId);

    string latestExam = getLatestExamName(studentId);
    if (!latestExam.empty()) {
        double avg = 0.0, gpa = 0.0;
        bool pass = false;
        int marks[5] = {0, 0, 0, 0, 0};
        if (getStudentExamResult(studentId, latestExam, avg, gpa, pass, marks)) {
            double sciAvg = (marks[0] + marks[2] + marks[3] + marks[4]) / 4.0;
            bool suggestSci = (sciAvg >= 80.0);
            bool suggestDeb = (marks[1] >= 80);
            if (suggestSci || suggestDeb) {
                cout << "\n--- Academic Strength Suggestion (" << latestExam << ") ---\n";
                if (suggestSci) {
                    cout << "Suggested Category: Science (Math/Physics/Chem/ICT average = "
                         << devFmtDouble(sciAvg, 1) << ")\n";
                }
                if (suggestDeb) {
                    cout << "Suggested Category: Debate (English = " << marks[1] << ")\n";
                }
                if (canConfirmAcademic) {
                    auto confirmCat = [&](const string& catName) {
                        if (readYesNo("Confirm " + catName + " academic strength as School-level talent? (y/n): ")) {
                            vector<M6Talent> updated = m6LoadTalents();
                            vector<string> ids;
                            for (size_t i = 0; i < updated.size(); ++i) ids.push_back(updated[i].id);
                            string newId = devNextPrefixedId(ids, "TL", 3);
                            updated.push_back({ newId, studentId, catName, "Academic strength", "School", devToday(), actorId });
                            if (m6SaveTalents(updated)) {
                                logActivity(actorId, "Confirmed academic strength talent " + newId + " (" + catName + ") for " + studentId);
                                cout << "Added " << newId << " (" << catName << " - School).\n";
                            }
                        }
                    };
                    if (suggestSci) confirmCat("Science");
                    if (suggestDeb) confirmCat("Debate");
                }
            }
        }
    }
}

static void m6ViewTalentReport() {
    cout << "\n===== Talent Report by Category =====\n";
    const vector<string>& cats = devTalentCategories();
    int catIdx = devChooseFromList("Select Category:", cats);
    string category = cats[catIdx];

    vector<M6Talent> talents = m6LoadTalents();
    std::map<string, int> pointsByStudent;
    for (size_t i = 0; i < talents.size(); ++i) {
        if (talents[i].category == category && studentExists(talents[i].studentId)) {
            pointsByStudent[talents[i].studentId] += devTalentPoints(talents[i].level);
        }
    }

    struct RankRow {
        string id;
        string name;
        int points;
    };
    vector<RankRow> ranked;
    for (std::map<string, int>::const_iterator it = pointsByStudent.begin(); it != pointsByStudent.end(); ++it) {
        ranked.push_back({ it->first, getStudentName(it->first), it->second });
    }
    std::sort(ranked.begin(), ranked.end(), [](const RankRow& a, const RankRow& b) {
        if (a.points != b.points) return a.points > b.points;
        return a.id < b.id;
    });

    cout << "\n--- Ranked Students in " << category << " ---\n";
    if (ranked.empty()) {
        cout << "No achievements recorded in " << category << " yet.\n";
    } else {
        cout << std::left << std::setw(6) << "Rank"
             << std::setw(14) << "Student ID"
             << std::setw(22) << "Name"
             << "Points\n";
        cout << "--------------------------------------------------\n";
        for (size_t i = 0; i < ranked.size(); ++i) {
            cout << std::left << std::setw(6) << (i + 1)
                 << std::setw(14) << ranked[i].id
                 << std::setw(22) << ranked[i].name
                 << ranked[i].points << "\n";
        }
    }

    vector<M6Activity> acts = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();
    std::set<string> catActIds;
    for (size_t i = 0; i < acts.size(); ++i) {
        if (acts[i].category == category) {
            catActIds.insert(acts[i].id);
        }
    }
    std::set<string> noAchievementStudents;
    for (size_t i = 0; i < members.size(); ++i) {
        if (catActIds.find(members[i].activityId) != catActIds.end()) {
            if (pointsByStudent.find(members[i].studentId) == pointsByStudent.end() &&
                studentExists(members[i].studentId)) {
                noAchievementStudents.insert(members[i].studentId);
            }
        }
    }

    cout << "\n--- Members with no achievement yet ---\n";
    if (noAchievementStudents.empty()) {
        cout << "None.\n";
    } else {
        for (std::set<string>::const_iterator it = noAchievementStudents.begin(); it != noAchievementStudents.end(); ++it) {
            cout << "  " << *it << " - " << getStudentName(*it) << "\n";
        }
    }
}

static void m6DeleteTalent() {
    cout << "\n===== Delete Talent Entry =====\n";
    vector<M6Talent> talents = m6LoadTalents();
    if (talents.empty()) {
        cout << "No talent entries found.\n";
        return;
    }
    for (size_t i = 0; i < talents.size(); ++i) {
        cout << talents[i].id << " | " << talents[i].studentId << " | "
             << talents[i].category << " | " << talents[i].title << " | "
             << talents[i].level << " | " << talents[i].date << "\n";
    }
    string id = readLineNonEmpty("Enter Talent ID to delete: ");
    int idx = -1;
    for (size_t i = 0; i < talents.size(); ++i) {
        if (talents[i].id == id) {
            idx = static_cast<int>(i);
            break;
        }
    }
    if (idx < 0) {
        cout << "Talent entry not found.\n";
        return;
    }
    if (!readYesNo("Confirm deleting talent entry " + id + "? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    talents.erase(talents.begin() + idx);
    if (!m6SaveTalents(talents)) {
        cout << "Error: could not save talent file.\n";
        return;
    }
    logActivity("admin", "Deleted talent " + id);
    cout << "Talent entry deleted.\n";
}

void adminTalentMenu() {
    while (true) {
        clearScreen();
        cout << "===== Talent Hunt (Admin) =====\n";
        cout << "1. Enter Achievement\n";
        cout << "2. View Student Talent Profile\n";
        cout << "3. Talent Report by Category\n";
        cout << "4. Delete Talent Entry\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m6EnterTalent("admin");
        } else if (choice == 2) {
            viewStudentTalentProfile(readLineNonEmpty("Enter Student ID: "), true, "admin");
        } else if (choice == 3) {
            m6ViewTalentReport();
        } else if (choice == 4) {
            m6DeleteTalent();
        }
        pauseScreen();
    }
}

void teacherTalentMenu(string teacherId) {
    while (true) {
        clearScreen();
        cout << "===== Talent Hunt (Teacher) =====\n";
        cout << "1. Enter Achievement\n";
        cout << "2. View Student Talent Profile\n";
        cout << "3. Talent Report by Category\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 3);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m6EnterTalent(teacherId);
        } else if (choice == 2) {
            viewStudentTalentProfile(readLineNonEmpty("Enter Student ID: "), true, teacherId);
        } else if (choice == 3) {
            m6ViewTalentReport();
        }
        pauseScreen();
    }
}

struct M6Event {
    string id;
    string name;
    string date;
    string startTime;
    string endTime;
    string venue;
    string type;
};

struct M6EventRole {
    string eventId;
    string personId;
    string personType;
    string role;
};

static vector<M6Event> m6LoadEvents() {
    vector<M6Event> list;
    vector<string> lines = devReadLines(EVENTS_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 7) {
            continue;
        }
        M6Event e;
        e.id = trim(f[0]);
        e.name = trim(f[1]);
        e.date = trim(f[2]);
        e.startTime = trim(f[3]);
        e.endTime = trim(f[4]);
        e.venue = trim(f[5]);
        e.type = trim(f[6]);
        if (e.id.empty() || !devIsValidDate(e.date) || !devIsValidTime(e.startTime) || !devIsValidTime(e.endTime)) {
            continue;
        }
        list.push_back(e);
    }
    return list;
}

static bool m6SaveEvents(const vector<M6Event>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].id + SEP + list[i].name + SEP + list[i].date + SEP +
                        list[i].startTime + SEP + list[i].endTime + SEP + list[i].venue + SEP + list[i].type);
    }
    return devWriteLines(EVENTS_FILE, lines);
}

static vector<M6EventRole> m6LoadEventRoles() {
    vector<M6EventRole> list;
    vector<string> lines = devReadLines(EVENT_ROLES_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 4) {
            continue;
        }
        M6EventRole r;
        r.eventId = trim(f[0]);
        r.personId = trim(f[1]);
        r.personType = trim(f[2]);
        r.role = trim(f[3]);
        if (r.eventId.empty() || r.personId.empty() || (r.personType != "S" && r.personType != "T")) {
            continue;
        }
        list.push_back(r);
    }
    return list;
}

static bool m6SaveEventRoles(const vector<M6EventRole>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        lines.push_back(list[i].eventId + SEP + list[i].personId + SEP + list[i].personType + SEP + list[i].role);
    }
    return devWriteLines(EVENT_ROLES_FILE, lines);
}

static int m6FindEvent(const vector<M6Event>& list, const string& id) {
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static vector<string> m6MappedCategoriesForEventType(const string& eventType) {
    if (eventType == "Sports") {
        return { "Sports" };
    }
    if (eventType == "Cultural") {
        return { "Arts", "Music", "Debate" };
    }
    if (eventType == "Academic") {
        return { "Science", "Debate" };
    }
    return {};
}

static void m6ShowPerformerSuggestions(const string& eventType) {
    vector<string> cats = m6MappedCategoriesForEventType(eventType);
    if (cats.empty()) {
        return;
    }
    std::set<string> catSet(cats.begin(), cats.end());

    vector<M6Talent> talents = m6LoadTalents();
    vector<M6Activity> acts = m6LoadActivities();
    vector<M6ActivityMember> members = m6LoadMembers();

    std::set<string> matchingActIds;
    for (size_t i = 0; i < acts.size(); ++i) {
        if (catSet.find(acts[i].category) != catSet.end()) {
            matchingActIds.insert(acts[i].id);
        }
    }

    std::map<string, int> pts;
    std::set<string> inAct;
    std::set<string> candidates;

    for (size_t i = 0; i < talents.size(); ++i) {
        if (catSet.find(talents[i].category) != catSet.end() && studentExists(talents[i].studentId)) {
            pts[talents[i].studentId] += devTalentPoints(talents[i].level);
            candidates.insert(talents[i].studentId);
        }
    }
    for (size_t i = 0; i < members.size(); ++i) {
        if (matchingActIds.find(members[i].activityId) != matchingActIds.end() && studentExists(members[i].studentId)) {
            inAct.insert(members[i].studentId);
            candidates.insert(members[i].studentId);
        }
    }

    struct SugRow {
        string id;
        string name;
        int points;
        bool isMember;
    };
    vector<SugRow> list;
    for (std::set<string>::const_iterator it = candidates.begin(); it != candidates.end(); ++it) {
        int p = (pts.find(*it) != pts.end()) ? pts[*it] : 0;
        bool m = (inAct.find(*it) != inAct.end());
        list.push_back({ *it, getStudentName(*it), p, m });
    }
    std::sort(list.begin(), list.end(), [](const SugRow& a, const SugRow& b) {
        if (a.points != b.points) return a.points > b.points;
        if (a.isMember != b.isMember) return a.isMember > b.isMember;
        return a.id < b.id;
    });

    if (list.empty()) {
        cout << "No performer suggestions found for " << eventType << ".\n";
        return;
    }
    cout << "\n--- Suggested Performers (" << eventType << ") ---\n";
    cout << std::left << std::setw(14) << "Student ID"
         << std::setw(22) << "Name"
         << std::setw(8) << "Points"
         << "Activity Member\n";
    cout << "--------------------------------------------------------\n";
    size_t limit = list.size() < 10 ? list.size() : 10;
    for (size_t i = 0; i < limit; ++i) {
        cout << std::left << std::setw(14) << list[i].id
             << std::setw(22) << list[i].name
             << std::setw(8) << list[i].points
             << (list[i].isMember ? "Yes" : "No") << "\n";
    }
    cout << "--------------------------------------------------------\n";
}

static void m6CreateEvent() {
    cout << "\n===== Create Event =====\n";
    string name = devReadBoundedLine("Event Name (max 60 chars, no '|'): ", 60);
    if (name.empty()) {
        return;
    }
    string dateStr = devReadDate("Event Date (YYYY-MM-DD, today or later): ", true, false);
    string startT = devReadTime("Start Time (HH:MM, 24-hour): ");
    if (std::cin.eof()) {
        return;
    }
    string endT;
    while (true) {
        endT = devReadTime("End Time (HH:MM, 24-hour): ");
        if (std::cin.eof()) {
            return;
        }
        if (devTimeToMinutes(endT) > devTimeToMinutes(startT)) {
            break;
        }
        cout << "End Time must be later than Start Time (" << startT << ").\n";
    }
    string venue = devReadBoundedLine("Venue (max 60 chars, no '|'): ", 60);
    if (venue.empty()) {
        return;
    }
    const vector<string>& types = devEventTypes();
    int typeIdx = devChooseFromList("Select Event Type:", types);

    vector<M6Event> events = m6LoadEvents();
    vector<string> ids;
    for (size_t i = 0; i < events.size(); ++i) {
        ids.push_back(events[i].id);
    }
    string newId = devNextPrefixedId(ids, "E", 3);
    events.push_back({ newId, name, dateStr, startT, endT, venue, types[typeIdx] });
    if (!m6SaveEvents(events)) {
        cout << "Error: could not save event.\n";
        return;
    }
    logActivity("admin", "Created event " + newId + " (" + name + ")");
    cout << "Event created with ID: " << newId << "\n";
}

static vector<M6Event> m6GetUpcomingSorted(const vector<M6Event>& all) {
    string today = devToday();
    vector<M6Event> up;
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].date >= today) {
            up.push_back(all[i]);
        }
    }
    std::sort(up.begin(), up.end(), [](const M6Event& a, const M6Event& b) {
        if (a.date != b.date) return a.date < b.date;
        return a.startTime < b.startTime;
    });
    return up;
}

static void m6ListUpcomingEvents(bool withParticipants) {
    cout << "\n===== Upcoming Functions =====\n";
    vector<M6Event> up = m6GetUpcomingSorted(m6LoadEvents());
    if (up.empty()) {
        cout << "No upcoming events found.\n";
        return;
    }
    vector<M6EventRole> roles = m6LoadEventRoles();
    for (size_t i = 0; i < up.size(); ++i) {
        cout << "\n[" << up[i].id << "] " << up[i].name << " (" << up[i].type << ")\n";
        cout << "  Date: " << up[i].date << " | Time: " << up[i].startTime << "-" << up[i].endTime
             << " | Venue: " << up[i].venue << "\n";
        if (withParticipants) {
            int pCount = 0;
            for (size_t j = 0; j < roles.size(); ++j) {
                if (roles[j].eventId != up[i].id) {
                    continue;
                }
                string pName = (roles[j].personType == "S")
                    ? getStudentName(roles[j].personId)
                    : getTeacherName(roles[j].personId);
                if (pName.empty()) {
                    pName = "Unknown";
                }
                cout << "    - [" << roles[j].personType << "] " << roles[j].personId
                     << " " << pName << " : " << roles[j].role << "\n";
                pCount++;
            }
            if (pCount == 0) {
                cout << "    (No participants assigned yet)\n";
            }
        }
    }
}

static void m6DeleteEvent() {
    cout << "\n===== Delete Event =====\n";
    vector<M6Event> events = m6LoadEvents();
    if (events.empty()) {
        cout << "No events found.\n";
        return;
    }
    for (size_t i = 0; i < events.size(); ++i) {
        cout << events[i].id << " | " << events[i].name << " | " << events[i].date << "\n";
    }
    string id = readLineNonEmpty("Enter Event ID to delete: ");
    int idx = m6FindEvent(events, id);
    if (idx < 0) {
        cout << "Event not found.\n";
        return;
    }
    if (!readYesNo("Delete event " + events[idx].name + " (" + id + ") and all its roles? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    events.erase(events.begin() + idx);
    vector<M6EventRole> roles = m6LoadEventRoles();
    vector<M6EventRole> kept;
    for (size_t i = 0; i < roles.size(); ++i) {
        if (roles[i].eventId != id) {
            kept.push_back(roles[i]);
        }
    }
    if (!m6SaveEvents(events) || !m6SaveEventRoles(kept)) {
        cout << "Error: could not save changes.\n";
        return;
    }
    logActivity("admin", "Deleted event " + id);
    cout << "Event deleted.\n";
}

static void m6AssignEventRole() {
    cout << "\n===== Assign Function Role =====\n";
    vector<M6Event> events = m6LoadEvents();
    m6ListUpcomingEvents(false);
    if (events.empty()) {
        return;
    }
    string eid = readLineNonEmpty("\nEnter Event ID: ");
    int eIdx = m6FindEvent(events, eid);
    if (eIdx < 0) {
        cout << "Event not found.\n";
        return;
    }
    const M6Event& targetEvent = events[eIdx];

    cout << "Person Type:\n  1. Student\n  2. Teacher\nEnter choice (1-2): ";
    int pTypeChoice = readInt(1, 2);
    string pType = (pTypeChoice == 1) ? "S" : "T";

    const vector<string>& roleList = (pType == "S") ? devStudentEventRoles() : devTeacherEventRoles();
    int rIdx = devChooseFromList("Select Role:", roleList);
    string role = roleList[rIdx];

    if (pType == "S" && role == "Performer") {
        m6ShowPerformerSuggestions(targetEvent.type);
    }

    string pid = readLineNonEmpty(pType == "S" ? "Enter Student ID: " : "Enter Teacher ID: ");
    if (pType == "S" && !studentExists(pid)) {
        cout << "Student not found.\n";
        return;
    }
    if (pType == "T" && !teacherExists(pid)) {
        cout << "Teacher not found.\n";
        return;
    }

    vector<M6EventRole> roles = m6LoadEventRoles();
    for (size_t i = 0; i < roles.size(); ++i) {
        if (roles[i].eventId == eid && roles[i].personId == pid && roles[i].personType == pType) {
            cout << "This person already has a role (" << roles[i].role << ") in this event.\n";
            return;
        }
    }

    int startA = devTimeToMinutes(targetEvent.startTime);
    int endA = devTimeToMinutes(targetEvent.endTime);
    for (size_t i = 0; i < roles.size(); ++i) {
        if (roles[i].personId == pid && roles[i].personType == pType) {
            int otherIdx = m6FindEvent(events, roles[i].eventId);
            if (otherIdx >= 0 && events[otherIdx].date == targetEvent.date) {
                int startB = devTimeToMinutes(events[otherIdx].startTime);
                int endB = devTimeToMinutes(events[otherIdx].endTime);
                if (startA < endB && startB < endA) {
                    cout << "Schedule clash! Person is already assigned to " << events[otherIdx].id
                         << " (" << events[otherIdx].name << ") on " << events[otherIdx].date
                         << " from " << events[otherIdx].startTime << " to " << events[otherIdx].endTime << ".\n";
                    return;
                }
            }
        }
    }

    if (pType == "S") {
        double att = 0.0, avg = -1.0;
        int cls = 0;
        string ex, tm;
        string risk = getStudentRiskDetails(pid, att, cls, avg, ex, tm);
        if (risk == "AT RISK" || risk == "Watch") {
            cout << "Study Warning (" << risk << "): " << getStudentRiskLine(pid) << "\n";
            if (!readYesNo("Assign role anyway? (y/n): ")) {
                cout << "Cancelled.\n";
                return;
            }
        }
    }

    roles.push_back({ eid, pid, pType, role });
    if (!m6SaveEventRoles(roles)) {
        cout << "Error: could not save role assignment.\n";
        return;
    }
    logActivity("admin", "Assigned role " + role + " to " + pid + " for event " + eid);
    cout << "Role assigned successfully.\n";
}

static void m6RemoveEventRole() {
    cout << "\n===== Remove Function Role =====\n";
    string eid = readLineNonEmpty("Enter Event ID: ");
    string pid = readLineNonEmpty("Enter Person ID: ");
    vector<M6EventRole> roles = m6LoadEventRoles();
    int found = -1;
    for (size_t i = 0; i < roles.size(); ++i) {
        if (roles[i].eventId == eid && roles[i].personId == pid) {
            found = static_cast<int>(i);
            break;
        }
    }
    if (found < 0) {
        cout << "Role assignment not found.\n";
        return;
    }
    if (!readYesNo("Remove role " + roles[found].role + " of " + pid + " from " + eid + "? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    roles.erase(roles.begin() + found);
    if (!m6SaveEventRoles(roles)) {
        cout << "Error: could not save changes.\n";
        return;
    }
    logActivity("admin", "Removed role of " + pid + " from event " + eid);
    cout << "Role removed.\n";
}

void manageFunctionsAdmin() {
    while (true) {
        clearScreen();
        cout << "===== Manage Functions (Events) =====\n";
        cout << "1. Create Event\n";
        cout << "2. List Upcoming Events & Participants\n";
        cout << "3. Delete Event\n";
        cout << "4. Assign Role\n";
        cout << "5. Remove Role\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 5);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m6CreateEvent();
        } else if (choice == 2) {
            m6ListUpcomingEvents(true);
        } else if (choice == 3) {
            m6DeleteEvent();
        } else if (choice == 4) {
            m6AssignEventRole();
        } else if (choice == 5) {
            m6RemoveEventRole();
        }
        pauseScreen();
    }
}

void viewPersonFunctions(string personId, string personType) {
    cout << "\n===== My Upcoming Functions =====\n";
    vector<M6Event> up = m6GetUpcomingSorted(m6LoadEvents());
    vector<M6EventRole> roles = m6LoadEventRoles();

    cout << std::left << std::setw(8) << "Event"
         << std::setw(22) << "Name"
         << std::setw(12) << "Date"
         << std::setw(13) << "Time"
         << std::setw(18) << "Venue"
         << "Role\n";
    cout << "------------------------------------------------------------------------------------\n";
    int count = 0;
    for (size_t i = 0; i < up.size(); ++i) {
        for (size_t j = 0; j < roles.size(); ++j) {
            if (roles[j].eventId == up[i].id && roles[j].personId == personId && roles[j].personType == personType) {
                cout << std::left << std::setw(8) << up[i].id
                     << std::setw(22) << up[i].name
                     << std::setw(12) << up[i].date
                     << std::setw(13) << (up[i].startTime + "-" + up[i].endTime)
                     << std::setw(18) << up[i].venue
                     << roles[j].role << "\n";
                count++;
            }
        }
    }
    cout << "------------------------------------------------------------------------------------\n";
    if (count == 0) {
        cout << "No upcoming function duties assigned.\n";
    }
}

void parentFunctionsView(string childStudentId) {
    cout << "\n===== Child's Upcoming Functions =====\n";
    viewPersonFunctions(childStudentId, "S");
    m6ListUpcomingEvents(false);
}

vector<string> getStudentActivityDays(string studentId) {
    vector<string> days;
    vector<M6Activity> acts = m6LoadActivities();
    vector<M6ActivityMember> mems = m6LoadMembers();
    for (size_t i = 0; i < mems.size(); ++i) {
        if (mems[i].studentId != studentId) {
            continue;
        }
        for (size_t j = 0; j < acts.size(); ++j) {
            if (acts[j].id == mems[i].activityId) {
                if (std::find(days.begin(), days.end(), acts[j].day) == days.end()) {
                    days.push_back(acts[j].day);
                }
            }
        }
    }
    return days;
}

vector<string> getStudentUpcomingEventDays(string studentId, int withinDays) {
    vector<string> days;
    vector<M6Event> events = m6LoadEvents();
    vector<M6EventRole> roles = m6LoadEventRoles();
    string today = devToday();
    for (size_t i = 0; i < events.size(); ++i) {
        int diff = devDaysBetween(today, events[i].date);
        if (diff < 0 || diff > withinDays) {
            continue;
        }
        for (size_t j = 0; j < roles.size(); ++j) {
            if (roles[j].eventId == events[i].id && roles[j].personId == studentId && roles[j].personType == "S") {
                string wday = devWeekdayName(events[i].date);
                if (std::find(days.begin(), days.end(), wday) == days.end()) {
                    days.push_back(wday);
                }
                break;
            }
        }
    }
    return days;
}
