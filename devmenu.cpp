#include "functions.h"
#include "utils.h"

#include <iostream>

using std::cout;

static void termCalendarSubmenu() {
    while (true) {
        clearScreen();
        cout << "===== Term Calendar =====\n";
        cout << "1. Set Term Calendar\n";
        cout << "2. View Term Calendar\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            setTermCalendar();
        } else if (choice == 2) {
            viewTermCalendar();
        }
        pauseScreen();
    }
}

void runAdminDevMenu() {
    while (true) {
        clearScreen();
        cout << "===== Student Development (Admin) =====\n";
        cout << "1. Term Calendar (Set / View)\n";
        cout << "2. Student Performance (by ID)\n";
        cout << "3. Class Performance Overview\n";
        cout << "4. Mentoring\n";
        cout << "5. Library\n";
        cout << "6. Extra Activities (Create / Manage)\n";
        cout << "7. Talent Hunt (Entry and Report)\n";
        cout << "8. Function Distribution\n";
        cout << "9. Student Study Routine (by ID)\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 9);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            termCalendarSubmenu();
            continue;
        } else if (choice == 2) {
            viewPerformance(readLineNonEmpty("Enter Student ID: "));
        } else if (choice == 3) {
            viewClassPerformance();
        } else if (choice == 4) {
            manageMentoring();
            continue;
        } else if (choice == 5) {
            adminLibraryMenu();
            continue;
        } else if (choice == 6) {
            manageActivitiesAdmin();
            continue;
        } else if (choice == 7) {
            adminTalentMenu();
            continue;
        } else if (choice == 8) {
            manageFunctionsAdmin();
            continue;
        } else if (choice == 9) {
            viewSavedRoutine(readLineNonEmpty("Enter Student ID: "));
        } else {
            cout << "This feature is not yet enabled.\n";
        }
        pauseScreen();
    }
}

void runTeacherDevMenu(string teacherId) {
    while (true) {
        clearScreen();
        cout << "===== Student Development (Teacher) =====\n";
        cout << "1. Student Performance (by ID)\n";
        cout << "2. Class Performance Overview\n";
        cout << "3. My Mentees\n";
        cout << "4. Library Search\n";
        cout << "5. My Activities\n";
        cout << "6. Talent Entry and Report\n";
        cout << "7. My Function Duties\n";
        cout << "8. Student Study Routine (by ID)\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 8);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            viewPerformance(readLineNonEmpty("Enter Student ID: "));
        } else if (choice == 2) {
            viewClassPerformance();
        } else if (choice == 3) {
            teacherMentoringMenu(teacherId);
            continue;
        } else if (choice == 4) {
            searchBooksLibrary();
        } else if (choice == 5) {
            teacherActivitiesView(teacherId);
        } else if (choice == 6) {
            teacherTalentMenu(teacherId);
            continue;
        } else if (choice == 7) {
            viewPersonFunctions(teacherId, "T");
        } else if (choice == 8) {
            viewSavedRoutine(readLineNonEmpty("Enter Student ID: "));
        } else {
            cout << "This feature is not yet enabled.\n";
        }
        pauseScreen();
    }
}

void runStudentDevMenu(string studentId) {
    while (true) {
        clearScreen();
        cout << "===== Student Development (Student) =====\n";
        cout << "1. My Performance\n";
        cout << "2. My Mentor\n";
        cout << "3. Library (Search and My Books)\n";
        cout << "4. Activities (List, Join, Leave, Mine)\n";
        cout << "5. My Talent Profile\n";
        cout << "6. My Functions\n";
        cout << "7. AI Tutor\n";
        cout << "8. My Study Routine\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 8);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            viewPerformance(studentId);
        } else if (choice == 2) {
            viewMyMentor(studentId);
        } else if (choice == 3) {
            studentLibraryMenu(studentId);
            continue;
        } else if (choice == 4) {
            studentActivitiesMenu(studentId);
            continue;
        } else if (choice == 5) {
            viewStudentTalentProfile(studentId, false, studentId);
        } else if (choice == 6) {
            viewPersonFunctions(studentId, "S");
        } else if (choice == 7) {
            runAiTutorMenu(studentId);
            continue;
        } else if (choice == 8) {
            studentRoutineMenu(studentId);
            continue;
        } else {
            cout << "This feature is not yet enabled.\n";
        }
        pauseScreen();
    }
}

void runParentDevMenu(string childStudentId) {
    while (true) {
        clearScreen();
        cout << "===== Student Development (Parent) =====\n";
        cout << "1. Child Performance\n";
        cout << "2. Child's Mentor\n";
        cout << "3. Child's Books\n";
        cout << "4. Child's Activities\n";
        cout << "5. Child's Talent Profile\n";
        cout << "6. Functions\n";
        cout << "7. Child's Study Routine\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 7);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            viewPerformance(childStudentId);
        } else if (choice == 2) {
            viewMyMentor(childStudentId);
        } else if (choice == 3) {
            viewStudentBooks(childStudentId);
        } else if (choice == 4) {
            parentActivitiesView(childStudentId);
        } else if (choice == 5) {
            viewStudentTalentProfile(childStudentId, false, "");
        } else if (choice == 6) {
            parentFunctionsView(childStudentId);
        } else if (choice == 7) {
            viewSavedRoutine(childStudentId);
        } else {
            cout << "This feature is not yet enabled.\n";
        }
        pauseScreen();
    }
}
