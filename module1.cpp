#include "user.h"
#include "functions.h"
#include "config.h"
#include "utils.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>
#include <sstream>

#if __has_include(<filesystem>)
#include <filesystem>
namespace fs = std::filesystem;
#endif

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace {
Admin currentAdmin;
std::vector<Student> students;
std::vector<Teacher> teachers;
std::vector<Parent> parents;

std::unordered_map<std::string, size_t> studentIndexMap;
std::unordered_map<std::string, size_t> teacherIndexMap;
std::unordered_map<std::string, size_t> parentIndexMap;

std::map<std::string, int> failedAttemptsMap;
std::set<std::string> lockedAccountsSet;

void rebuildMaps() {
    studentIndexMap.clear();
    for (size_t i = 0; i < students.size(); ++i) {
        studentIndexMap[students[i].getId()] = i;
    }
    teacherIndexMap.clear();
    for (size_t i = 0; i < teachers.size(); ++i) {
        teacherIndexMap[teachers[i].getId()] = i;
    }
    parentIndexMap.clear();
    for (size_t i = 0; i < parents.size(); ++i) {
        parentIndexMap[parents[i].getId()] = i;
    }
}

bool safeWriteFile(const std::string& filename, const std::vector<std::string>& lines) {
    std::string tempFilename = filename + ".tmp";
    std::ofstream outFile(tempFilename);
    if (!outFile.is_open()) {
        return false;
    }
    for (const std::string& line : lines) {
        outFile << line << "\n";
    }
    outFile.close();
    if (outFile.fail()) {
        return false;
    }
    std::remove(filename.c_str());
    std::rename(tempFilename.c_str(), filename.c_str());
    return true;
}

void saveAdminFile() {
    std::vector<std::string> lines;
    lines.push_back(currentAdmin.getId() + SEP + currentAdmin.getPasswordHash());
    safeWriteFile(ADMIN_FILE, lines);
}

void saveStudentsFile() {
    std::vector<std::string> lines;
    for (const auto& student : students) {
        lines.push_back(student.getId() + SEP +
                        student.getName() + SEP +
                        student.getStudentClass() + SEP +
                        student.getRoll() + SEP +
                        student.getPhone() + SEP +
                        student.getAddress() + SEP +
                        student.getPasswordHash());
    }
    safeWriteFile(STUDENT_FILE, lines);
}

void saveTeachersFile() {
    std::vector<std::string> lines;
    for (const auto& teacher : teachers) {
        lines.push_back(teacher.getId() + SEP +
                        teacher.getName() + SEP +
                        teacher.getSubject() + SEP +
                        teacher.getPhone() + SEP +
                        teacher.getAddress() + SEP +
                        teacher.getPasswordHash());
    }
    safeWriteFile(TEACHER_FILE, lines);
}

void saveParentsFile() {
    std::vector<std::string> lines;
    for (const auto& parent : parents) {
        lines.push_back(parent.getId() + SEP +
                        parent.getName() + SEP +
                        parent.getChildStudentId() + SEP +
                        parent.getPhone() + SEP +
                        parent.getPasswordHash());
    }
    safeWriteFile(PARENT_FILE, lines);
}

std::string generateStudentId(const std::string& classStr, int rollVal) {
    std::ostringstream oss;
    oss << currentYear() << "-" << classStr << "-" << std::setw(3) << std::setfill('0') << rollVal;
    return oss.str();
}

std::string generateTeacherId() {
    int maxId = 0;
    for (const auto& teacher : teachers) {
        std::string id = teacher.getId();
        if (id.length() >= 4 && id[0] == 'T') {
            try {
                int val = std::stoi(id.substr(1));
                if (val > maxId) {
                    maxId = val;
                    
                }
            } catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << "T" << std::setw(3) << std::setfill('0') << (maxId + 1);
    return oss.str();
}

std::string generateParentId() {
    int maxId = 0;
    for (const auto& parent : parents) {
        std::string id = parent.getId();
        if (id.length() >= 4 && id[0] == 'P') {
            try {
                int val = std::stoi(id.substr(1));
                if (val > maxId) {
                    maxId = val;
                }
            } catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << "P" << std::setw(3) << std::setfill('0') << (maxId + 1);
    return oss.str();
}

bool ensureDirectoryExists(const std::string& path) {
#if __has_include(<filesystem>)
    std::error_code ec;
    return fs::create_directories(path, ec) || fs::exists(path);
#else
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0777);
#endif
    return true;
#endif
}

bool copySingleFile(const std::string& source, const std::string& destination) {
#if __has_include(<filesystem>)
    std::error_code ec;
    fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
    if (!ec) {
        return true;
    }
#endif
    std::ifstream src(source, std::ios::binary);
    if (!src.is_open()) {
        return false;
    }
    std::ofstream dst(destination, std::ios::binary);
    if (!dst.is_open()) {
        return false;
    }
    dst << src.rdbuf();
    return true;
}

bool performPasswordChange(User& user, bool isForced) {
    if (!isForced) {
        std::string currentPass = maskedPasswordInput("Enter current password: ");
        if (hashPassword(user.getId(), currentPass) != user.getPasswordHash()) {
            std::cout << "Current password does not match.\n";
            return false;
        }
    }

    std::string newPass = maskedPasswordInput("Enter new password: ");
    if (!isStrongPassword(newPass)) {
        std::cout << "Password does not meet security rules.\n";
        std::cout << "Rules: minimum 6 characters, at least one letter, at least one digit, no spaces, no '|'.\n";
        return false;
    }

    if (hashPassword(user.getId(), newPass) == user.getPasswordHash()) {
        std::cout << "New password cannot be the same as the old password.\n";
        return false;
    }

    std::string confirmPass = maskedPasswordInput("Confirm new password: ");
    if (newPass != confirmPass) {
        std::cout << "Passwords do not match. Password change aborted.\n";
        return false;
    }

    user.setPasswordHash(hashPassword(user.getId(), newPass));
    if (user.getRole() == "Admin") {
        saveAdminFile();
    } else if (user.getRole() == "Teacher") {
        saveTeachersFile();
    } else if (user.getRole() == "Student") {
        saveStudentsFile();
    } else if (user.getRole() == "Parent") {
        saveParentsFile();
    }

    logActivity(user.getId(), isForced ? "Password changed on first login" : "Changed password");
    std::cout << "Password changed successfully!\n";
    return true;
}

void printStudentsTable(const std::vector<Student>& list) {
    std::cout << "\n------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(15) << "Student ID"
              << std::setw(25) << "Name"
              << std::setw(8) << "Class"
              << std::setw(8) << "Roll"
              << std::setw(15) << "Phone"
              << "Address\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    for (const auto& s : list) {
        std::cout << std::left << std::setw(15) << s.getId()
                  << std::setw(25) << s.getName()
                  << std::setw(8) << s.getStudentClass()
                  << std::setw(8) << s.getRoll()
                  << std::setw(15) << s.getPhone()
                  << s.getAddress() << "\n";
    }
    std::cout << "------------------------------------------------------------------------------------\n";
}

void printTeachersTable(const std::vector<Teacher>& list) {
    std::cout << "\n------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(10) << "ID"
              << std::setw(25) << "Name"
              << std::setw(20) << "Subject"
              << std::setw(15) << "Phone"
              << "Address\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    for (const auto& t : list) {
        std::cout << std::left << std::setw(10) << t.getId()
                  << std::setw(25) << t.getName()
                  << std::setw(20) << t.getSubject()
                  << std::setw(15) << t.getPhone()
                  << t.getAddress() << "\n";
    }
    std::cout << "------------------------------------------------------------------------------------\n";
}

void addStudentWorkflow() {
    clearScreen();
    std::cout << "===== Add Student =====\n";
    std::string name = readName("Enter Student Name: ");
    std::cout << "Enter Class (1-12): ";
    int classVal = readInt(1, 12);
    std::ostringstream classOss;
    classOss << std::setw(2) << std::setfill('0') << classVal;
    std::string classStr = classOss.str();

    std::cout << "Enter Roll (1-999): ";
    int rollVal = readInt(1, 999);
    std::string rollStr = std::to_string(rollVal);

    std::string generatedId = generateStudentId(classStr, rollVal);
    if (studentIndexMap.find(generatedId) != studentIndexMap.end()) {
        std::cout << "Duplicate: a student with this class and roll already exists\n";
        pauseScreen();
        return;
    }

    std::string phone = readPhone("Enter Phone (11 digits starting with 01): ");
    std::string address = readLineNonEmpty("Enter Address: ");

    std::string defaultHash = hashPassword(generatedId, "1234");
    students.emplace_back(generatedId, name, classStr, rollStr, phone, address, defaultHash);
    rebuildMaps();
    saveStudentsFile();
    logActivity("admin", "Added student " + generatedId);

    std::cout << "\nStudent added successfully!\n";
    std::cout << "Generated ID: " << generatedId << "\n";
    std::cout << "Default password: 1234 (must be changed at first login)\n";

    if (readYesNo("Create a parent account for this student? (y/n): ")) {
        std::string parentName = readName("Enter Parent Name: ");
        std::string parentPhone = readPhone("Enter Parent Phone: ");
        std::string parentId = generateParentId();
        std::string parentPassHash = hashPassword(parentId, "1234");

        parents.emplace_back(parentId, parentName, generatedId, parentPhone, parentPassHash);
        rebuildMaps();
        saveParentsFile();
        logActivity("admin", "Added parent " + parentId + " for student " + generatedId);

        std::cout << "Parent account created successfully!\n";
        std::cout << "Parent ID: " << parentId << "\n";
        std::cout << "Default password: 1234 (must be changed at first login)\n";
    }

    pauseScreen();
}

void updateStudentWorkflow() {
    clearScreen();
    std::cout << "===== Update Student =====\n";
    std::string studentId = readLineNonEmpty("Enter Student ID to update: ");
    auto it = studentIndexMap.find(studentId);
    if (it == studentIndexMap.end()) {
        std::cout << "Student not found.\n";
        pauseScreen();
        return;
    }

    Student& s = students[it->second];
    std::cout << "\nCurrent details:\n";
    std::cout << "Name: " << s.getName() << "\n";
    std::cout << "Class: " << s.getStudentClass() << "\n";
    std::cout << "Roll: " << s.getRoll() << "\n";
    std::cout << "Phone: " << s.getPhone() << "\n";
    std::cout << "Address: " << s.getAddress() << "\n\n";
    std::cout << "Leave blank to keep existing value.\n";

    std::cout << "Enter New Name: ";
    std::string newName;
    std::getline(std::cin, newName);
    newName = trim(newName);
    if (!newName.empty()) {
        if (isValidName(newName) && !containsSeparator(newName)) {
            s.setName(newName);
        } else {
            std::cout << "Invalid name. Name not changed.\n";
        }
    }

    std::cout << "Enter New Class (1-12): ";
    std::string newClassStr;
    std::getline(std::cin, newClassStr);
    newClassStr = trim(newClassStr);
    if (!newClassStr.empty()) {
        try {
            int c = std::stoi(newClassStr);
            if (c >= 1 && c <= 12) {
                std::ostringstream oss;
                oss << std::setw(2) << std::setfill('0') << c;
                s.setStudentClass(oss.str());
                std::cout << "Notice: Student ID cannot be changed. The ID remains " << s.getId() << ".\n";
            } else {
                std::cout << "Class out of range. Class not changed.\n";
            }
        } catch (...) {
            std::cout << "Invalid class. Class not changed.\n";
        }
    }

    std::cout << "Enter New Roll (1-999): ";
    std::string newRollStr;
    std::getline(std::cin, newRollStr);
    newRollStr = trim(newRollStr);
    if (!newRollStr.empty()) {
        try {
            int r = std::stoi(newRollStr);
            if (r >= 1 && r <= 999) {
                s.setRoll(std::to_string(r));
                std::cout << "Notice: Student ID cannot be changed. The ID remains " << s.getId() << ".\n";
            } else {
                std::cout << "Roll out of range. Roll not changed.\n";
            }
        } catch (...) {
            std::cout << "Invalid roll. Roll not changed.\n";
        }
    }

    std::cout << "Enter New Phone: ";
    std::string newPhone;
    std::getline(std::cin, newPhone);
    newPhone = trim(newPhone);
    if (!newPhone.empty()) {
        if (isValidPhone(newPhone)) {
            s.setPhone(newPhone);
        } else {
            std::cout << "Invalid phone number. Phone not changed.\n";
        }
    }

    std::cout << "Enter New Address: ";
    std::string newAddress;
    std::getline(std::cin, newAddress);
    newAddress = trim(newAddress);
    if (!newAddress.empty()) {
        if (!containsSeparator(newAddress)) {
            s.setAddress(newAddress);
        } else {
            std::cout << "Address cannot contain '|'. Address not changed.\n";
        }
    }

    saveStudentsFile();
    logActivity("admin", "Updated student " + s.getId());
    std::cout << "Student updated successfully!\n";
    pauseScreen();
}

void deleteStudentWorkflow() {
    clearScreen();
    std::cout << "===== Delete Student =====\n";
    std::string studentId = readLineNonEmpty("Enter Student ID to delete: ");
    auto it = studentIndexMap.find(studentId);
    if (it == studentIndexMap.end()) {
        std::cout << "Student not found.\n";
        pauseScreen();
        return;
    }

    Student& s = students[it->second];
    std::vector<Student> singleList = { s };
    printStudentsTable(singleList);

    if (!readYesNo("Are you sure you want to delete this student? (y/n): ")) {
        std::cout << "Deletion cancelled.\n";
        pauseScreen();
        return;
    }

    bool parentDeleted = false;
    for (auto pit = parents.begin(); pit != parents.end(); ) {
        if (pit->getChildStudentId() == studentId) {
            std::cout << "Linked parent account (" << pit->getId() << ") will also be deleted.\n";
            logActivity("admin", "Deleted linked parent " + pit->getId());
            pit = parents.erase(pit);
            parentDeleted = true;
        } else {
            ++pit;
        }
    }

    if (parentDeleted) {
        rebuildMaps();
        saveParentsFile();
    }

    std::cout << "Note: Attendance, result, and fee records in other modules are not deleted by this module.\n";
    students.erase(students.begin() + it->second);
    rebuildMaps();
    saveStudentsFile();
    logActivity("admin", "Deleted student " + studentId);
    std::cout << "Student deleted successfully!\n";
    pauseScreen();
}

void listAllStudentsWorkflow() {
    clearScreen();
    std::cout << "===== All Students =====\n";
    std::vector<Student> sortedList = students;
    std::sort(sortedList.begin(), sortedList.end(), [](const Student& a, const Student& b) {
        return a.getId() < b.getId();
    });
    printStudentsTable(sortedList);
    std::cout << "Total students: " << sortedList.size() << "\n";
    pauseScreen();
}

void manageStudentsSubmenu() {
    while (true) {
        clearScreen();
        std::cout << "===== Manage Students =====\n";
        std::cout << "1. Add Student\n";
        std::cout << "2. Update Student\n";
        std::cout << "3. Delete Student\n";
        std::cout << "4. List All Students\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 1) {
            addStudentWorkflow();
        } else if (choice == 2) {
            updateStudentWorkflow();
        } else if (choice == 3) {
            deleteStudentWorkflow();
        } else if (choice == 4) {
            listAllStudentsWorkflow();
        } else if (choice == 0) {
            break;
        }
    }
}

void addTeacherWorkflow() {
    clearScreen();
    std::cout << "===== Add Teacher =====\n";
    std::string name = readName("Enter Teacher Name: ");
    std::string subject = readLineNonEmpty("Enter Subject: ");
    std::string phone = readPhone("Enter Phone (11 digits starting with 01): ");
    std::string address = readLineNonEmpty("Enter Address: ");

    std::string teacherId = generateTeacherId();
    std::string defaultHash = hashPassword(teacherId, "1234");
    teachers.emplace_back(teacherId, name, subject, phone, address, defaultHash);
    rebuildMaps();
    saveTeachersFile();
    logActivity("admin", "Added teacher " + teacherId);

    std::cout << "\nTeacher added successfully!\n";
    std::cout << "Generated ID: " << teacherId << "\n";
    std::cout << "Default password: 1234 (must be changed at first login)\n";
    pauseScreen();
}

void updateTeacherWorkflow() {
    clearScreen();
    std::cout << "===== Update Teacher =====\n";
    std::string teacherId = readLineNonEmpty("Enter Teacher ID to update: ");
    auto it = teacherIndexMap.find(teacherId);
    if (it == teacherIndexMap.end()) {
        std::cout << "Teacher not found.\n";
        pauseScreen();
        return;
    }

    Teacher& t = teachers[it->second];
    std::cout << "\nCurrent details:\n";
    std::cout << "Name: " << t.getName() << "\n";
    std::cout << "Subject: " << t.getSubject() << "\n";
    std::cout << "Phone: " << t.getPhone() << "\n";
    std::cout << "Address: " << t.getAddress() << "\n\n";
    std::cout << "Leave blank to keep existing value.\n";

    std::cout << "Enter New Name: ";
    std::string newName;
    std::getline(std::cin, newName);
    newName = trim(newName);
    if (!newName.empty()) {
        if (isValidName(newName) && !containsSeparator(newName)) {
            t.setName(newName);
        } else {
            std::cout << "Invalid name. Name not changed.\n";
        }
    }

    std::cout << "Enter New Subject: ";
    std::string newSubject;
    std::getline(std::cin, newSubject);
    newSubject = trim(newSubject);
    if (!newSubject.empty()) {
        if (!containsSeparator(newSubject)) {
            t.setSubject(newSubject);
        } else {
            std::cout << "Subject cannot contain '|'. Subject not changed.\n";
        }
    }

    std::cout << "Enter New Phone: ";
    std::string newPhone;
    std::getline(std::cin, newPhone);
    newPhone = trim(newPhone);
    if (!newPhone.empty()) {
        if (isValidPhone(newPhone)) {
            t.setPhone(newPhone);
        } else {
            std::cout << "Invalid phone number. Phone not changed.\n";
        }
    }

    std::cout << "Enter New Address: ";
    std::string newAddress;
    std::getline(std::cin, newAddress);
    newAddress = trim(newAddress);
    if (!newAddress.empty()) {
        if (!containsSeparator(newAddress)) {
            t.setAddress(newAddress);
        } else {
            std::cout << "Address cannot contain '|'. Address not changed.\n";
        }
    }

    saveTeachersFile();
    logActivity("admin", "Updated teacher " + t.getId());
    std::cout << "Teacher updated successfully!\n";
    pauseScreen();
}

void deleteTeacherWorkflow() {
    clearScreen();
    std::cout << "===== Delete Teacher =====\n";
    std::string teacherId = readLineNonEmpty("Enter Teacher ID to delete: ");
    auto it = teacherIndexMap.find(teacherId);
    if (it == teacherIndexMap.end()) {
        std::cout << "Teacher not found.\n";
        pauseScreen();
        return;
    }

    Teacher& t = teachers[it->second];
    std::vector<Teacher> singleList = { t };
    printTeachersTable(singleList);

    if (!readYesNo("Are you sure you want to delete this teacher? (y/n): ")) {
        std::cout << "Deletion cancelled.\n";
        pauseScreen();
        return;
    }

    teachers.erase(teachers.begin() + it->second);
    rebuildMaps();
    saveTeachersFile();
    logActivity("admin", "Deleted teacher " + teacherId);
    std::cout << "Teacher deleted successfully!\n";
    pauseScreen();
}

void listAllTeachersWorkflow() {
    clearScreen();
    std::cout << "===== All Teachers =====\n";
    std::vector<Teacher> sortedList = teachers;
    std::sort(sortedList.begin(), sortedList.end(), [](const Teacher& a, const Teacher& b) {
        return a.getId() < b.getId();
    });
    printTeachersTable(sortedList);
    std::cout << "Total teachers: " << sortedList.size() << "\n";
    pauseScreen();
}

void manageTeachersSubmenu() {
    while (true) {
        clearScreen();
        std::cout << "===== Manage Teachers =====\n";
        std::cout << "1. Add Teacher\n";
        std::cout << "2. Update Teacher\n";
        std::cout << "3. Delete Teacher\n";
        std::cout << "4. List All Teachers\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 4);
        if (choice == 1) {
            addTeacherWorkflow();
        } else if (choice == 2) {
            updateTeacherWorkflow();
        } else if (choice == 3) {
            deleteTeacherWorkflow();
        } else if (choice == 4) {
            listAllTeachersWorkflow();
        } else if (choice == 0) {
            break;
        }
    }
}

void searchTeacherWorkflow() {
    while (true) {
        clearScreen();
        std::cout << "===== Search Teacher =====\n";
        std::cout << "1. By Name\n";
        std::cout << "2. By ID\n";
        std::cout << "3. By Subject\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 3);
        if (choice == 0) {
            break;
        }

        std::vector<Teacher> results;
        if (choice == 1) {
            std::string nameQuery = readLineNonEmpty("Enter teacher name to search: ");
            std::string lowerQuery = toLower(nameQuery);
            for (const auto& t : teachers) {
                if (toLower(t.getName()).find(lowerQuery) != std::string::npos) {
                    results.push_back(t);
                }
            }
        } else if (choice == 2) {
            std::string idQuery = readLineNonEmpty("Enter teacher ID: ");
            auto it = teacherIndexMap.find(idQuery);
            if (it != teacherIndexMap.end()) {
                results.push_back(teachers[it->second]);
            }
        } else if (choice == 3) {
            std::string subjectQuery = readLineNonEmpty("Enter subject to search: ");
            std::string lowerQuery = toLower(subjectQuery);
            for (const auto& t : teachers) {
                if (toLower(t.getSubject()).find(lowerQuery) != std::string::npos) {
                    results.push_back(t);
                }
            }
        }

        if (results.empty()) {
            std::cout << "No record found.\n";
        } else {
            printTeachersTable(results);
            std::cout << results.size() << " record(s) found.\n";
        }
        pauseScreen();
    }
}

void searchAndFilterSubmenu() {
    while (true) {
        clearScreen();
        std::cout << "===== Search & Filter =====\n";
        std::cout << "1. Search Students\n";
        std::cout << "2. Search Teachers\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 1) {
            searchStudent();
        } else if (choice == 2) {
            searchTeacherWorkflow();
        } else if (choice == 0) {
            break;
        }
    }
}

void viewActivityLogSubmenu() {
    while (true) {
        clearScreen();
        std::cout << "===== View Activity Log =====\n";
        std::cout << "1. View Last 50 Entries\n";
        std::cout << "2. View All Entries\n";
        std::cout << "3. Filter by User ID\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 3);
        if (choice == 0) {
            break;
        }

        std::ifstream file(LOG_FILE);
        if (!file.is_open()) {
            std::cout << "Log file could not be opened.\n";
            pauseScreen();
            continue;
        }

        struct LogEntry {
            std::string timestamp;
            std::string userId;
            std::string action;
        };

        std::vector<LogEntry> entries;
        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            std::vector<std::string> parts = splitLine(line, SEP);
            if (parts.size() >= 3) {
                entries.push_back({ parts[0], parts[1], parts[2] });
            }
        }
        file.close();

        std::string filterId;
        if (choice == 3) {
            filterId = readLineNonEmpty("Enter User ID to filter: ");
        }

        std::vector<LogEntry> filtered;
        for (const auto& entry : entries) {
            if (choice == 3) {
                if (entry.userId == filterId) {
                    filtered.push_back(entry);
                }
            } else {
                filtered.push_back(entry);
            }
        }

        if (choice == 1 && filtered.size() > 50) {
            filtered.erase(filtered.begin(), filtered.end() - 50);
        }

        clearScreen();
        std::cout << "===== Activity Log =====\n";
        std::cout << "------------------------------------------------------------------------------------\n";
        std::cout << std::left << std::setw(18) << "Timestamp"
                  << std::setw(18) << "User ID"
                  << "Action\n";
        std::cout << "------------------------------------------------------------------------------------\n";
        for (const auto& e : filtered) {
            std::cout << std::left << std::setw(18) << e.timestamp
                      << std::setw(18) << e.userId
                      << e.action << "\n";
        }
        std::cout << "------------------------------------------------------------------------------------\n";
        std::cout << "Total entries shown: " << filtered.size() << "\n";
        pauseScreen();
    }
}

void resetPasswordWorkflow() {
    clearScreen();
    std::cout << "===== Reset User Password =====\n";
    std::string targetId = readLineNonEmpty("Enter User ID to reset password: ");

    if (targetId == currentAdmin.getId()) {
        std::string defHash = hashPassword(targetId, "admin123");
        currentAdmin.setPasswordHash(defHash);
        saveAdminFile();
        logActivity("admin", "Reset password for " + targetId);
        std::cout << "Password for admin reset to default (admin123).\n";
        pauseScreen();
        return;
    }

    auto sit = studentIndexMap.find(targetId);
    if (sit != studentIndexMap.end()) {
        std::string defHash = hashPassword(targetId, "1234");
        students[sit->second].setPasswordHash(defHash);
        saveStudentsFile();
        logActivity("admin", "Reset password for " + targetId);
        std::cout << "Password for " << targetId << " reset to default (1234).\n";
        pauseScreen();
        return;
    }

    auto tit = teacherIndexMap.find(targetId);
    if (tit != teacherIndexMap.end()) {
        std::string defHash = hashPassword(targetId, "1234");
        teachers[tit->second].setPasswordHash(defHash);
        saveTeachersFile();
        logActivity("admin", "Reset password for " + targetId);
        std::cout << "Password for " << targetId << " reset to default (1234).\n";
        pauseScreen();
        return;
    }

    auto pit = parentIndexMap.find(targetId);
    if (pit != parentIndexMap.end()) {
        std::string defHash = hashPassword(targetId, "1234");
        parents[pit->second].setPasswordHash(defHash);
        saveParentsFile();
        logActivity("admin", "Reset password for " + targetId);
        std::cout << "Password for " << targetId << " reset to default (1234).\n";
        pauseScreen();
        return;
    }

    std::cout << "User ID not found.\n";
    pauseScreen();
}

void backupRestoreWorkflow() {
    while (true) {
        clearScreen();
        std::cout << "===== Backup / Restore Data =====\n";
        std::cout << "1. Backup Data\n";
        std::cout << "2. Restore Data\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            break;
        }

        if (choice == 1) {
            if (!ensureDirectoryExists("backup")) {
                std::cout << "Failed to create backup directory.\n";
                pauseScreen();
                continue;
            }
            bool ok = true;
            ok = ok && copySingleFile(ADMIN_FILE, "backup/" + ADMIN_FILE);
            ok = ok && copySingleFile(STUDENT_FILE, "backup/" + STUDENT_FILE);
            ok = ok && copySingleFile(TEACHER_FILE, "backup/" + TEACHER_FILE);
            ok = ok && copySingleFile(PARENT_FILE, "backup/" + PARENT_FILE);
            ok = ok && copySingleFile(LOG_FILE, "backup/" + LOG_FILE);
            if (ok) {
                logActivity("admin", "Created data backup");
                std::cout << "Backup created successfully in 'backup' directory.\n";
            } else {
                std::cout << "Warning: Some files could not be backed up.\n";
            }
            pauseScreen();
        } else if (choice == 2) {
            std::cout << "Warning: This will overwrite current data files with backup files.\n";
            if (!readYesNo("Are you sure you want to restore? (y/n): ")) {
                std::cout << "Restore cancelled.\n";
                pauseScreen();
                continue;
            }
            bool ok = true;
            ok = ok && copySingleFile("backup/" + ADMIN_FILE, ADMIN_FILE);
            ok = ok && copySingleFile("backup/" + STUDENT_FILE, STUDENT_FILE);
            ok = ok && copySingleFile("backup/" + TEACHER_FILE, TEACHER_FILE);
            ok = ok && copySingleFile("backup/" + PARENT_FILE, PARENT_FILE);
            ok = ok && copySingleFile("backup/" + LOG_FILE, LOG_FILE);
            if (ok) {
                loadAllData();
                logActivity("admin", "Restored data from backup");
                std::cout << "Data restored successfully from backup.\n";
            } else {
                std::cout << "Restore failed. Please check backup folder.\n";
            }
            pauseScreen();
        }
    }
}
}

void logActivity(string userId, string action) {
    std::ofstream file(LOG_FILE, std::ios::app);
    if (file.is_open()) {
        file << currentTimestamp() << SEP << userId << SEP << action << "\n";
    }
}

bool studentExists(string id) {
    return studentIndexMap.find(id) != studentIndexMap.end();
}

string getStudentName(string id) {
    auto it = studentIndexMap.find(id);
    if (it != studentIndexMap.end()) {
        return students[it->second].getName();
    }
    return "";
}

string getChildId(string parentId) {
    auto it = parentIndexMap.find(parentId);
    if (it != parentIndexMap.end()) {
        return parents[it->second].getChildStudentId();
    }
    return "";
}

bool teacherExists(string id) {
    return teacherIndexMap.find(id) != teacherIndexMap.end();
}

string getTeacherName(string id) {
    auto it = teacherIndexMap.find(id);
    if (it != teacherIndexMap.end()) {
        return teachers[it->second].getName();
    }
    return "";
}

string getTeacherPhone(string id) {
    auto it = teacherIndexMap.find(id);
    if (it != teacherIndexMap.end()) {
        return teachers[it->second].getPhone();
    }
    return "";
}

string getTeacherSubject(string id) {
    auto it = teacherIndexMap.find(id);
    if (it != teacherIndexMap.end()) {
        return teachers[it->second].getSubject();
    }
    return "";
}

int getStudentClass(string id) {
    auto it = studentIndexMap.find(id);
    if (it != studentIndexMap.end()) {
        return std::atoi(students[it->second].getStudentClass().c_str());
    }
    return 0;
}

void searchStudent() {
    while (true) {
        clearScreen();
        std::cout << "===== Search Student =====\n";
        std::cout << "1. By Name\n";
        std::cout << "2. By ID\n";
        std::cout << "3. By Class\n";
        std::cout << "0. Back\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 3);
        if (choice == 0) {
            break;
        }

        std::vector<Student> results;
        if (choice == 1) {
            std::string nameQuery = readLineNonEmpty("Enter student name to search: ");
            std::string lowerQuery = toLower(nameQuery);
            for (const auto& s : students) {
                if (toLower(s.getName()).find(lowerQuery) != std::string::npos) {
                    results.push_back(s);
                }
            }
        } else if (choice == 2) {
            std::string idQuery = readLineNonEmpty("Enter student ID: ");
            auto it = studentIndexMap.find(idQuery);
            if (it != studentIndexMap.end()) {
                results.push_back(students[it->second]);
            }
        } else if (choice == 3) {
            std::cout << "Enter class (1-12): ";
            int c = readInt(1, 12);
            std::ostringstream oss;
            oss << std::setw(2) << std::setfill('0') << c;
            std::string classStr = oss.str();
            for (const auto& s : students) {
                if (s.getStudentClass() == classStr) {
                    results.push_back(s);
                }
            }
        }

        if (results.empty()) {
            std::cout << "No record found.\n";
        } else {
            printStudentsTable(results);
            std::cout << results.size() << " record(s) found.\n";
        }
        pauseScreen();
    }
}

void loadAllData() {
    students.clear();
    teachers.clear();
    parents.clear();

    std::ifstream adminCheck(ADMIN_FILE);
    if (!adminCheck.is_open()) {
        std::string defHash = hashPassword("admin", "admin123");
        currentAdmin = Admin("admin", defHash);
        saveAdminFile();
    } else {
        std::string line;
        if (std::getline(adminCheck, line)) {
            line = trim(line);
            std::vector<std::string> parts = splitLine(line, SEP);
            if (parts.size() >= 2) {
                currentAdmin = Admin(parts[0], parts[1]);
            } else {
                std::cout << "Warning: Corrupted line in " << ADMIN_FILE << ". Using default admin.\n";
                std::string defHash = hashPassword("admin", "admin123");
                currentAdmin = Admin("admin", defHash);
                saveAdminFile();
            }
        }
        adminCheck.close();
    }

    std::ifstream studentCheck(STUDENT_FILE);
    if (!studentCheck.is_open()) {
        std::ofstream createStudent(STUDENT_FILE);
        createStudent.close();
    } else {
        std::string line;
        while (std::getline(studentCheck, line)) {
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            std::vector<std::string> parts = splitLine(line, SEP);
            if (parts.size() == 7) {
                students.emplace_back(parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6]);
            } else {
                std::cout << "Warning: Skipping corrupted line in " << STUDENT_FILE << ": " << line << "\n";
            }
        }
        studentCheck.close();
    }

    std::ifstream teacherCheck(TEACHER_FILE);
    if (!teacherCheck.is_open()) {
        std::ofstream createTeacher(TEACHER_FILE);
        createTeacher.close();
    } else {
        std::string line;
        while (std::getline(teacherCheck, line)) {
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            std::vector<std::string> parts = splitLine(line, SEP);
            if (parts.size() == 6) {
                teachers.emplace_back(parts[0], parts[1], parts[2], parts[3], parts[4], parts[5]);
            } else {
                std::cout << "Warning: Skipping corrupted line in " << TEACHER_FILE << ": " << line << "\n";
            }
        }
        teacherCheck.close();
    }

    std::ifstream parentCheck(PARENT_FILE);
    if (!parentCheck.is_open()) {
        std::ofstream createParent(PARENT_FILE);
        createParent.close();
    } else {
        std::string line;
        while (std::getline(parentCheck, line)) {
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            std::vector<std::string> parts = splitLine(line, SEP);
            if (parts.size() == 5) {
                parents.emplace_back(parts[0], parts[1], parts[2], parts[3], parts[4]);
            } else {
                std::cout << "Warning: Skipping corrupted line in " << PARENT_FILE << ": " << line << "\n";
            }
        }
        parentCheck.close();
    }

    std::ifstream logCheck(LOG_FILE);
    if (!logCheck.is_open()) {
        std::ofstream createLog(LOG_FILE);
        createLog.close();
    } else {
        logCheck.close();
    }

    rebuildMaps();
}

void saveAllData() {
    saveAdminFile();
    saveStudentsFile();
    saveTeachersFile();
    saveParentsFile();
}

User* loginUser() {
    clearScreen();
    std::cout << "===== SDMS Login =====\n";
    std::string id = readLineNonEmpty("Enter ID: ");

    if (lockedAccountsSet.find(id) != lockedAccountsSet.end()) {
        std::cout << "Account is locked due to 3 failed login attempts.\n";
        pauseScreen();
        return nullptr;
    }

    std::string password = maskedPasswordInput("Enter Password: ");
    std::string enteredHash = hashPassword(id, password);

    User* user = nullptr;
    std::string defaultPassword;

    if (id == currentAdmin.getId() && currentAdmin.getPasswordHash() == enteredHash) {
        user = &currentAdmin;
        defaultPassword = "admin123";
    } else {
        auto tit = teacherIndexMap.find(id);
        if (tit != teacherIndexMap.end() && teachers[tit->second].getPasswordHash() == enteredHash) {
            user = &teachers[tit->second];
            defaultPassword = "1234";
        } else {
            auto sit = studentIndexMap.find(id);
            if (sit != studentIndexMap.end() && students[sit->second].getPasswordHash() == enteredHash) {
                user = &students[sit->second];
                defaultPassword = "1234";
            } else {
                auto pit = parentIndexMap.find(id);
                if (pit != parentIndexMap.end() && parents[pit->second].getPasswordHash() == enteredHash) {
                    user = &parents[pit->second];
                    defaultPassword = "1234";
                }
            }
        }
    }

    if (user != nullptr) {
        failedAttemptsMap[id] = 0;
        if (hashPassword(id, defaultPassword) == user->getPasswordHash()) {
            std::cout << "\nFirst login detected. You must change your default password before continuing.\n";
            while (!performPasswordChange(*user, true)) {
                std::cout << "Please provide a valid new password to continue.\n";
            }
        }
        logActivity(id, "Login successful");
        std::cout << "\nLogin successful! Welcome, " << user->getName() << " (" << user->getRole() << ")\n";
        pauseScreen();
        return user;
    }

    failedAttemptsMap[id]++;
    int attemptsLeft = 3 - failedAttemptsMap[id];
    logActivity(id, "Failed login attempt");

    if (failedAttemptsMap[id] >= 3) {
        lockedAccountsSet.insert(id);
        logActivity(id, "Account locked due to 3 failed login attempts");
        std::cout << "Invalid ID or password.\n";
        std::cout << "Account is locked due to 3 failed login attempts.\n";
    } else {
        std::cout << "Invalid ID or password. Attempts left: " << attemptsLeft << "\n";
    }

    pauseScreen();
    return nullptr;
}

void runAdminMenu(Admin& admin) {
    while (true) {
        clearScreen();
        std::cout << "===== Admin Menu =====\n";
        std::cout << "1. Manage Students\n";
        std::cout << "2. Manage Teachers\n";
        std::cout << "3. Search & Filter\n";
        std::cout << "4. View Activity Log\n";
        std::cout << "5. Reset a User's Password\n";
        std::cout << "6. Backup / Restore Data\n";
        std::cout << "7. Manage Fee\n";
        std::cout << "8. Post Notice\n";
        std::cout << "9. View Notice\n";
        std::cout << "10. View Rank List\n";
        std::cout << "11. Generate Report Card\n";
        std::cout << "12. View Profile and Change Own Password\n";
        std::cout << "13. Student Development\n";
        std::cout << "0. Logout\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 13);

        if (choice == 1) {
            manageStudentsSubmenu();
        } else if (choice == 2) {
            manageTeachersSubmenu();
        } else if (choice == 3) {
            searchAndFilterSubmenu();
        } else if (choice == 4) {
            viewActivityLogSubmenu();
        } else if (choice == 5) {
            resetPasswordWorkflow();
        } else if (choice == 6) {
            backupRestoreWorkflow();
        } else if (choice == 7) {
            manageFee();
            pauseScreen();
        } else if (choice == 8) {
            postNotice();
            pauseScreen();
        } else if (choice == 9) {
            viewNotice();
            pauseScreen();
        } else if (choice == 10) {
            viewRankList();
            pauseScreen();
        } else if (choice == 11) {
            std::string studentId = readLineNonEmpty("Enter Student ID: ");
            generateReportCard(studentId);
            pauseScreen();
        } else if (choice == 12) {
            clearScreen();
            admin.viewProfile();
            if (readYesNo("Would you like to change your password? (y/n): ")) {
                performPasswordChange(admin, false);
            }
            pauseScreen();
        } else if (choice == 13) {
            runAdminDevMenu();
        } else if (choice == 0) {
            logActivity(admin.getId(), "Logout");
            std::cout << "Logged out successfully.\n";
            pauseScreen();
            break;
        }
    }
}

void runTeacherMenu(Teacher& teacher) {
    int atRiskCount = 0;
    int watchCount = 0;
    countRiskSummary(atRiskCount, watchCount);
    std::cout << "\nAT RISK: " << atRiskCount << " | Watch: " << watchCount
              << " (open View Early Warning for the full list)\n";
    pauseScreen();

    while (true) {
        clearScreen();
        std::cout << "===== Teacher Menu =====\n";
        std::cout << "1. Take Attendance\n";
        std::cout << "2. Enter Result\n";
        std::cout << "3. View Early Warning\n";
        std::cout << "4. Detect Absence Pattern\n";
        std::cout << "5. View Rank List\n";
        std::cout << "6. Find Weak Subject\n";
        std::cout << "7. Search Student\n";
        std::cout << "8. View Notice\n";
        std::cout << "9. View Profile\n";
        std::cout << "10. Edit Profile (phone, address) and Change Password\n";
        std::cout << "11. Student Development\n";
        std::cout << "0. Logout\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 11);

        if (choice == 1) {
            takeAttendance(teacher.getId());
            pauseScreen();
        } else if (choice == 2) {
            enterResult(teacher.getId());
            pauseScreen();
        } else if (choice == 3) {
            showEarlyWarning();
            pauseScreen();
        } else if (choice == 4) {
            detectAbsencePattern();
            pauseScreen();
        } else if (choice == 5) {
            viewRankList();
            pauseScreen();
        } else if (choice == 6) {
            std::string studentId = readLineNonEmpty("Enter Student ID: ");
            findWeakSubject(studentId);
            pauseScreen();
        } else if (choice == 7) {
            searchStudent();
        } else if (choice == 8) {
            viewNotice();
            pauseScreen();
        } else if (choice == 9) {
            clearScreen();
            teacher.viewProfile();
            pauseScreen();
        } else if (choice == 10) {
            clearScreen();
            std::cout << "===== Edit Profile =====\n";
            std::cout << "Current Phone: " << teacher.getPhone() << "\n";
            std::cout << "Current Address: " << teacher.getAddress() << "\n\n";
            std::cout << "Leave blank to keep existing value.\n";

            std::cout << "Enter New Phone: ";
            std::string newPhone;
            std::getline(std::cin, newPhone);
            newPhone = trim(newPhone);
            if (!newPhone.empty()) {
                if (isValidPhone(newPhone)) {
                    teacher.setPhone(newPhone);
                    logActivity(teacher.getId(), "Teacher " + teacher.getId() + " changed phone number");
                } else {
                    std::cout << "Invalid phone number. Phone not changed.\n";
                }
            }

            std::cout << "Enter New Address: ";
            std::string newAddress;
            std::getline(std::cin, newAddress);
            newAddress = trim(newAddress);
            if (!newAddress.empty()) {
                if (!containsSeparator(newAddress)) {
                    teacher.setAddress(newAddress);
                    logActivity(teacher.getId(), "Teacher " + teacher.getId() + " changed address");
                } else {
                    std::cout << "Address cannot contain '|'. Address not changed.\n";
                }
            }

            saveTeachersFile();

            if (readYesNo("Would you like to change your password? (y/n): ")) {
                performPasswordChange(teacher, false);
            }
            pauseScreen();
        } else if (choice == 11) {
            runTeacherDevMenu(teacher.getId());
        } else if (choice == 0) {
            logActivity(teacher.getId(), "Logout");
            std::cout << "Logged out successfully.\n";
            pauseScreen();
            break;
        }
    }
}

void runStudentMenu(Student& student) {
    double attPct = 0.0;
    int classes = 0;
    double avgMarks = -1.0;
    std::string examName;
    std::string termName;
    std::string riskStatus = getStudentRiskDetails(student.getId(), attPct, classes, avgMarks, examName, termName);
    if (riskStatus == "AT RISK" || riskStatus == "Watch") {
        std::cout << "\n===== Academic Warning =====\n";
        std::cout << getStudentRiskLine(student.getId()) << "\n";
        std::string mName = getMentorNameForStudent(student.getId());
        std::string mPhone = getMentorPhoneForStudent(student.getId());
        if (!mName.empty()) {
            std::cout << "Assigned Mentor: " << mName << " (" << mPhone << ")\n";
        }
        pauseScreen();
    }

    while (true) {
        clearScreen();
        std::cout << "===== Student Menu =====\n";
        std::cout << "1. View Profile\n";
        std::cout << "2. Edit Profile (phone, address) and Change Password\n";
        std::cout << "3. View Attendance\n";
        std::cout << "4. View Attendance Alert\n";
        std::cout << "5. View Result\n";
        std::cout << "6. View Report Card\n";
        std::cout << "7. Find My Weak Subject\n";
        std::cout << "8. View Notice\n";
        std::cout << "9. Student Development\n";
        std::cout << "0. Logout\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 9);

        if (choice == 1) {
            clearScreen();
            student.viewProfile();
            pauseScreen();
        } else if (choice == 2) {
            clearScreen();
            std::cout << "===== Edit Profile =====\n";
            std::cout << "Current Phone: " << student.getPhone() << "\n";
            std::cout << "Current Address: " << student.getAddress() << "\n\n";
            std::cout << "Leave blank to keep existing value.\n";

            std::cout << "Enter New Phone: ";
            std::string newPhone;
            std::getline(std::cin, newPhone);
            newPhone = trim(newPhone);
            if (!newPhone.empty()) {
                if (isValidPhone(newPhone)) {
                    student.setPhone(newPhone);
                    logActivity(student.getId(), "Student " + student.getId() + " changed phone number");
                } else {
                    std::cout << "Invalid phone number. Phone not changed.\n";
                }
            }

            std::cout << "Enter New Address: ";
            std::string newAddress;
            std::getline(std::cin, newAddress);
            newAddress = trim(newAddress);
            if (!newAddress.empty()) {
                if (!containsSeparator(newAddress)) {
                    student.setAddress(newAddress);
                    logActivity(student.getId(), "Student " + student.getId() + " changed address");
                } else {
                    std::cout << "Address cannot contain '|'. Address not changed.\n";
                }
            }

            saveStudentsFile();

            if (readYesNo("Would you like to change your password? (y/n): ")) {
                performPasswordChange(student, false);
            }
            pauseScreen();
        } else if (choice == 3) {
            viewAttendance(student.getId());
            pauseScreen();
        } else if (choice == 4) {
            showAttendanceAlert(student.getId());
            pauseScreen();
        } else if (choice == 5) {
            viewResult(student.getId());
            pauseScreen();
        } else if (choice == 6) {
            generateReportCard(student.getId());
            pauseScreen();
        } else if (choice == 7) {
            findWeakSubject(student.getId());
            pauseScreen();
        } else if (choice == 8) {
            viewNotice();
            pauseScreen();
        } else if (choice == 9) {
            runStudentDevMenu(student.getId());
        } else if (choice == 0) {
            logActivity(student.getId(), "Logout");
            std::cout << "Logged out successfully.\n";
            pauseScreen();
            break;
        }
    }
}

void runParentMenu(Parent& parent) {
    std::string childId = getChildId(parent.getId());
    auto cit = studentIndexMap.find(childId);
    if (cit == studentIndexMap.end()) {
        std::cout << "Child record not found in system.\n";
        pauseScreen();
        return;
    }

    const Student& child = students[cit->second];

    double attPct = 0.0;
    int classes = 0;
    double avgMarks = -1.0;
    std::string examName;
    std::string termName;
    std::string riskStatus = getStudentRiskDetails(childId, attPct, classes, avgMarks, examName, termName);
    if (riskStatus == "AT RISK" || riskStatus == "Watch") {
        std::cout << "\n===== Academic Warning for " << child.getName() << " =====\n";
        std::cout << getStudentRiskLine(childId) << "\n";
        std::string mName = getMentorNameForStudent(childId);
        std::string mPhone = getMentorPhoneForStudent(childId);
        if (!mName.empty()) {
            std::cout << "Assigned Mentor: " << mName << " (" << mPhone << ")\n";
        }
        pauseScreen();
    }

    while (true) {
        clearScreen();
        std::cout << "Child: " << child.getName() << " (" << child.getId() << "), Class " << child.getStudentClass() << "\n";
        std::cout << "===== Parent Menu =====\n";
        std::cout << "1. View Child Attendance\n";
        std::cout << "2. View Child Attendance Alert\n";
        std::cout << "3. View Child Result\n";
        std::cout << "4. View Child Fee Status\n";
        std::cout << "5. View Notice\n";
        std::cout << "6. View Profile\n";
        std::cout << "7. Edit Profile (phone) and Change Password\n";
        std::cout << "8. Student Development\n";
        std::cout << "0. Logout\n";
        std::cout << "Enter your choice: ";
        int choice = readInt(0, 8);

        if (choice == 1) {
            viewAttendance(childId);
            pauseScreen();
        } else if (choice == 2) {
            showAttendanceAlert(childId);
            pauseScreen();
        } else if (choice == 3) {
            viewResult(childId);
            pauseScreen();
        } else if (choice == 4) {
            viewFeeStatus(childId);
            pauseScreen();
        } else if (choice == 5) {
            viewNotice();
            pauseScreen();
        } else if (choice == 6) {
            clearScreen();
            parent.viewProfile();
            pauseScreen();
        } else if (choice == 7) {
            clearScreen();
            std::cout << "===== Edit Profile =====\n";
            std::cout << "Current Phone: " << parent.getPhone() << "\n\n";
            std::cout << "Leave blank to keep existing value.\n";

            std::cout << "Enter New Phone: ";
            std::string newPhone;
            std::getline(std::cin, newPhone);
            newPhone = trim(newPhone);
            if (!newPhone.empty()) {
                if (isValidPhone(newPhone)) {
                    parent.setPhone(newPhone);
                    logActivity(parent.getId(), "Parent " + parent.getId() + " changed phone number");
                } else {
                    std::cout << "Invalid phone number. Phone not changed.\n";
                }
            }

            saveParentsFile();

            if (readYesNo("Would you like to change your password? (y/n): ")) {
                performPasswordChange(parent, false);
            }
            pauseScreen();
        } else if (choice == 8) {
            runParentDevMenu(childId);
        } else if (choice == 0) {
            logActivity(parent.getId(), "Logout");
            std::cout << "Logged out successfully.\n";
            pauseScreen();
            break;
        }
    }
}

