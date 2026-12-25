#include "user.h"
#include <iostream>

User::User(const std::string& id, const std::string& name, const std::string& phone, const std::string& passwordHash)
    : id(id), name(name), phone(phone), passwordHash(passwordHash) {}

std::string User::getId() const {
    return id;
}

std::string User::getName() const {
    return name;
}

std::string User::getPhone() const {
    return phone;
}

std::string User::getPasswordHash() const {
    return passwordHash;
}

void User::setName(const std::string& newName) {
    name = newName;
}

void User::setPhone(const std::string& newPhone) {
    phone = newPhone;
}

void User::setPasswordHash(const std::string& newHash) {
    passwordHash = newHash;
}

void User::viewProfile() const {
    std::cout << "User ID: " << id << "\n";
    std::cout << "Role: " << getRole() << "\n";
    std::cout << "Name: " << name << "\n";
    std::cout << "Phone: " << phone << "\n";
}

Admin::Admin()
    : User("admin", "Administrator", "", "") {}

Admin::Admin(const std::string& id, const std::string& passwordHash)
    : User(id, "Administrator", "", passwordHash) {}

void Admin::showMenu() {
    runAdminMenu(*this);
}

std::string Admin::getRole() const {
    return "Admin";
}

void Admin::viewProfile() const {
    std::cout << "\n===== User Profile =====\n";
    User::viewProfile();
}

Teacher::Teacher(const std::string& id, const std::string& name, const std::string& subject,
                 const std::string& phone, const std::string& address, const std::string& passwordHash)
    : User(id, name, phone, passwordHash), subject(subject), address(address) {}

std::string Teacher::getSubject() const {
    return subject;
}

std::string Teacher::getAddress() const {
    return address;
}

void Teacher::setSubject(const std::string& newSubject) {
    subject = newSubject;
}

void Teacher::setAddress(const std::string& newAddress) {
    address = newAddress;
}

void Teacher::showMenu() {
    runTeacherMenu(*this);
}

std::string Teacher::getRole() const {
    return "Teacher";
}

void Teacher::viewProfile() const {
    std::cout << "\n===== User Profile =====\n";
    User::viewProfile();
    std::cout << "Subject: " << subject << "\n";
    std::cout << "Address: " << address << "\n";
}

Student::Student(const std::string& id, const std::string& name, const std::string& studentClass,
                 const std::string& roll, const std::string& phone, const std::string& address,
                 const std::string& passwordHash)
    : User(id, name, phone, passwordHash), studentClass(studentClass), roll(roll), address(address) {}

std::string Student::getStudentClass() const {
    return studentClass;
}

std::string Student::getRoll() const {
    return roll;
}

std::string Student::getAddress() const {
    return address;
}

void Student::setStudentClass(const std::string& newClass) {
    studentClass = newClass;
}

void Student::setRoll(const std::string& newRoll) {
    roll = newRoll;
}

void Student::setAddress(const std::string& newAddress) {
    address = newAddress;
}

void Student::showMenu() {
    runStudentMenu(*this);
}

std::string Student::getRole() const {
    return "Student";
}

void Student::viewProfile() const {
    std::cout << "\n===== User Profile =====\n";
    User::viewProfile();
    std::cout << "Class: " << studentClass << "\n";
    std::cout << "Roll: " << roll << "\n";
    std::cout << "Address: " << address << "\n";
}

Parent::Parent(const std::string& id, const std::string& name, const std::string& childStudentId,
               const std::string& phone, const std::string& passwordHash)
    : User(id, name, phone, passwordHash), childStudentId(childStudentId) {}

std::string Parent::getChildStudentId() const {
    return childStudentId;
}

void Parent::setChildStudentId(const std::string& newChildId) {
    childStudentId = newChildId;
}

void Parent::showMenu() {
    runParentMenu(*this);
}

std::string Parent::getRole() const {
    return "Parent";
}

void Parent::viewProfile() const {
    std::cout << "\n===== User Profile =====\n";
    User::viewProfile();
    std::cout << "Linked Child Student ID: " << childStudentId << "\n";
}

