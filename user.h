#ifndef USER_H
#define USER_H

#include <string>

class User {
protected:
    std::string id;
    std::string name;
    std::string phone;
    std::string passwordHash;

public:
    User(const std::string& id, const std::string& name, const std::string& phone, const std::string& passwordHash);
    virtual ~User() = default;

    std::string getId() const;
    std::string getName() const;
    std::string getPhone() const;
    std::string getPasswordHash() const;

    void setName(const std::string& newName);
    void setPhone(const std::string& newPhone);
    void setPasswordHash(const std::string& newHash);

    virtual void showMenu() = 0;
    virtual std::string getRole() const = 0;
    virtual void viewProfile() const;
};

class Admin : public User {
public:
    Admin();
    Admin(const std::string& id, const std::string& passwordHash);

    void showMenu() override;
    std::string getRole() const override;
    void viewProfile() const override;
};

class Teacher : public User {
private:
    std::string subject;
    std::string address;

public:
    Teacher(const std::string& id, const std::string& name, const std::string& subject,
            const std::string& phone, const std::string& address, const std::string& passwordHash);

    std::string getSubject() const;
    std::string getAddress() const;
    void setSubject(const std::string& newSubject);
    void setAddress(const std::string& newAddress);

    void showMenu() override;
    std::string getRole() const override;
    void viewProfile() const override;
};

class Student : public User {
private:
    std::string studentClass;
    std::string roll;
    std::string address;

public:
    Student(const std::string& id, const std::string& name, const std::string& studentClass,
            const std::string& roll, const std::string& phone, const std::string& address,
            const std::string& passwordHash);

    std::string getStudentClass() const;
    std::string getRoll() const;
    std::string getAddress() const;
    void setStudentClass(const std::string& newClass);
    void setRoll(const std::string& newRoll);
    void setAddress(const std::string& newAddress);

    void showMenu() override;
    std::string getRole() const override;
    void viewProfile() const override;
};

class Parent : public User {
private:
    std::string childStudentId;

public:
    Parent(const std::string& id, const std::string& name, const std::string& childStudentId,
           const std::string& phone, const std::string& passwordHash);

    std::string getChildStudentId() const;
    void setChildStudentId(const std::string& newChildId);

    void showMenu() override;
    std::string getRole() const override;
    void viewProfile() const override;
};

void runAdminMenu(Admin& admin);
void runTeacherMenu(Teacher& teacher);
void runStudentMenu(Student& student);
void runParentMenu(Parent& parent);

void loadAllData();
void saveAllData();
User* loginUser();

#endif

