#ifndef CONFIG_H
#define CONFIG_H

#include <string>

const char SEP = '|';

const std::string ADMIN_FILE = "admin.txt";
const std::string STUDENT_FILE = "students.txt";
const std::string TEACHER_FILE = "teachers.txt";
const std::string PARENT_FILE = "parents.txt";
const std::string LOG_FILE = "log.txt";

const std::string ATTENDANCE_FILE = "attendance.txt";
const std::string RESULT_FILE = "results.txt";
const std::string FEE_FILE = "fees.txt";
const std::string NOTICE_FILE = "notices.txt";

const std::string TERMS_FILE = "terms.txt";
const std::string PERFORMANCE_FILE = "performance.txt";
const std::string MENTOR_FILE = "mentors.txt";
const std::string MENTOR_NOTES_FILE = "mentor_notes.txt";
const std::string BOOKS_FILE = "books.txt";
const std::string ISSUES_FILE = "issues.txt";
const std::string ACTIVITIES_FILE = "activities.txt";
const std::string ACTIVITY_MEMBERS_FILE = "activity_members.txt";
const std::string TALENTS_FILE = "talents.txt";
const std::string EVENTS_FILE = "events.txt";
const std::string EVENT_ROLES_FILE = "event_roles.txt";

const double MIN_ATTENDANCE = 75.0;
const double RISK_MARKS = 40.0;
const int ABSENCE_PATTERN_COUNT = 3;
const int LATE_FEE_PER_DAY = 5;

const int MIN_CLASSES_FOR_RISK = 5;
const double TREND_THRESHOLD = 5.0;
const int LIBRARY_LOAN_DAYS = 14;
const int LIBRARY_MAX_BOOKS = 3;
const int LIBRARY_FINE_PER_DAY = 2;
const int MAX_ACTIVITIES_PER_STUDENT = 2;
const int TALENT_POINT_SCHOOL = 1;
const int TALENT_POINT_DISTRICT = 2;
const int TALENT_POINT_NATIONAL = 3;

const std::string AI_TUTOR_DIR = "ai_tutor";
const std::string AI_TUTOR_MODEL = "ai_tutor\\models\\qwen2.5-0.5b-instruct-q4_k_m.gguf";
const std::string AI_TUTOR_CLI = "ai_tutor\\llama.cpp\\build\\bin\\Release\\llama-cli.exe";
const int AI_TUTOR_TIMEOUT_SECONDS = 90;
const int AI_TUTOR_MAX_QUESTION = 300;
const int AI_TUTOR_MAX_TOKENS = 512;
const int AI_TUTOR_CONTEXT_SIZE = 2048;

const std::string ROUTINE_FILE = "routine.txt";
const int ROUTINE_BLOCK_MINUTES = 30;
const int ROUTINE_BREAK_MINUTES = 10;
const int ROUTINE_MAX_HOURS_PER_DAY = 6;

#endif

