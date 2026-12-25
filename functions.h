#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <string>
#include <vector>

using std::string;

void logActivity(string userId, string action);
bool studentExists(string id);
string getStudentName(string id);
string getChildId(string parentId);
bool teacherExists(string id);
string getTeacherName(string id);
string getTeacherPhone(string id);
string getTeacherSubject(string id);
int getStudentClass(string id);
void searchStudent();
void takeAttendance(string teacherId);
void viewAttendance(string studentId);
void showAttendanceAlert(string studentId);
void detectAbsencePattern();
void showEarlyWarning();
void postNotice();
void viewNotice();
double getAttendancePercent(string studentId);
void enterResult(string teacherId);
void viewResult(string studentId);
void viewRankList();
void generateReportCard(string studentId);
void findWeakSubject(string studentId);
void manageFee();
void viewFeeStatus(string studentId);
double getAverageMarks(string studentId);

bool getStudentExamResult(string studentId, string exam, double& avgOut, double& gpaOut, bool& passOut, int marksOut[5]);
string getLatestExamName(string studentId);
int getStudentRankInExam(string studentId, string exam);

void setTermCalendar();
void viewTermCalendar();
bool getTermRange(string exam, string& startDate, string& endDate, int& yearOut);
string getCurrentTermName();

string getStudentRiskDetails(string studentId, double& attPct, int& classes, double& avgMarks, string& examName, string& termName);
string getStudentRiskLine(string studentId);
void countRiskSummary(int& atRiskCount, int& watchCount);

void savePerformanceSnapshot(string studentId, string exam);
void viewPerformance(string studentId);
void viewClassPerformance();

string getMentorNameForStudent(string studentId);
string getMentorPhoneForStudent(string studentId);

void manageMentoring();
void teacherMentoringMenu(string teacherId);
void viewMyMentor(string studentId);

void manageActivitiesAdmin();
void studentActivitiesMenu(string studentId);
void teacherActivitiesView(string teacherId);
void parentActivitiesView(string studentId);

void adminTalentMenu();
void teacherTalentMenu(string teacherId);
void viewStudentTalentProfile(string studentId, bool canConfirmAcademic, string actorId);

void manageFunctionsAdmin();
void viewPersonFunctions(string personId, string personType);
void parentFunctionsView(string childStudentId);

void adminLibraryMenu();
void searchBooksLibrary();
void studentLibraryMenu(string studentId);
void viewStudentBooks(string studentId);

void runAdminDevMenu();
void runTeacherDevMenu(string teacherId);
void runStudentDevMenu(string studentId);
void runParentDevMenu(string childStudentId);

std::vector<string> getStudentActivityDays(string studentId);
std::vector<string> getStudentUpcomingEventDays(string studentId, int withinDays);

void studentRoutineMenu(string studentId);
void viewSavedRoutine(string studentId);
void runAiTutorMenu(string studentId);

#endif

