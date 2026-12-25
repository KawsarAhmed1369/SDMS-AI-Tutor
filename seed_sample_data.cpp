#include "config.h"
#include "utils.h"

#include <iostream>
#include <fstream>
#include <vector>

int main() {
    std::ofstream adminFile(ADMIN_FILE);
    if (adminFile.is_open()) {
        adminFile << "admin" << SEP << hashPassword("admin", "admin123") << "\n";
        adminFile.close();
    }

    std::ofstream studentFile(STUDENT_FILE);
    if (studentFile.is_open()) {
        std::vector<std::vector<std::string>> sampleStudents = {
            { "2026-08-001", "Rahim Ahmed", "08", "1", "01711111101", "Dhaka" },
            { "2026-08-002", "Karim Ullah", "08", "2", "01711111102", "Chittagong" },
            { "2026-08-003", "Sadia Islam", "08", "3", "01711111103", "Sylhet" },
            { "2026-08-004", "Tanvir Hasan", "08", "4", "01711111104", "Rajshahi" },
            { "2026-08-005", "Nusrat Jahan", "08", "5", "01711111105", "Khulna" },
            { "2026-08-006", "Fahim Faisal", "08", "6", "01711111106", "Barisal" }
        };
        for (const auto& row : sampleStudents) {
            studentFile << row[0] << SEP
                        << row[1] << SEP
                        << row[2] << SEP
                        << row[3] << SEP
                        << row[4] << SEP
                        << row[5] << SEP
                        << hashPassword(row[0], "1234") << "\n";
        }
        studentFile.close();
    }

    std::ofstream teacherFile(TEACHER_FILE);
    if (teacherFile.is_open()) {
        std::vector<std::vector<std::string>> sampleTeachers = {
            { "T001", "Dr. Kamal Hossain", "Mathematics", "01811111101", "Dhaka" },
            { "T002", "Nasreen Sultana", "Physics", "01811111102", "Dhaka" },
            { "T003", "Rafiqul Islam", "English", "01811111103", "Dhaka" }
        };
        for (const auto& row : sampleTeachers) {
            teacherFile << row[0] << SEP
                        << row[1] << SEP
                        << row[2] << SEP
                        << row[3] << SEP
                        << row[4] << SEP
                        << hashPassword(row[0], "1234") << "\n";
        }
        teacherFile.close();
    }

    std::ofstream parentFile(PARENT_FILE);
    if (parentFile.is_open()) {
        std::vector<std::vector<std::string>> sampleParents = {
            { "P001", "Mr. Ahmed Ali", "2026-08-001", "01911111101" },
            { "P002", "Mrs. Ullah Begum", "2026-08-002", "01911111102" },
            { "P003", "Mr. Nurul Islam", "2026-08-003", "01911111103" }
        };
        for (const auto& row : sampleParents) {
            parentFile << row[0] << SEP
                       << row[1] << SEP
                       << row[2] << SEP
                       << row[3] << SEP
                       << hashPassword(row[0], "1234") << "\n";
        }
        parentFile.close();
    }

    std::ofstream logFile(LOG_FILE, std::ios::trunc);
    logFile.close();

    std::cout << "Sample data seeded successfully.\n";
    return 0;
}

