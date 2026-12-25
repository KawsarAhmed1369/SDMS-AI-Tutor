#include "functions.h"
#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using std::cout;
using std::vector;

struct M5Book {
    string id;
    string title;
    string author;
    string subject;
    int totalCopies;
    int availableCopies;
};

struct M5Issue {
    string bookId;
    string studentId;
    string issueDate;
    string dueDate;
    string returnDate;
    int fine;
};

static vector<M5Book> m5LoadBooks() {
    vector<M5Book> list;
    vector<string> lines = devReadLines(BOOKS_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 6) {
            continue;
        }
        M5Book b;
        b.id = trim(f[0]);
        b.title = trim(f[1]);
        b.author = trim(f[2]);
        b.subject = trim(f[3]);
        if (!devParseInt(trim(f[4]), b.totalCopies) || !devParseInt(trim(f[5]), b.availableCopies)) {
            continue;
        }
        if (b.id.empty() || b.totalCopies < 0 || b.availableCopies < 0) {
            continue;
        }
        list.push_back(b);
    }
    return list;
}

static bool m5SaveBooks(const vector<M5Book>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].id << SEP << list[i].title << SEP << list[i].author << SEP
            << list[i].subject << SEP << list[i].totalCopies << SEP << list[i].availableCopies;
        lines.push_back(oss.str());
    }
    return devWriteLines(BOOKS_FILE, lines);
}

static vector<M5Issue> m5LoadIssues() {
    vector<M5Issue> list;
    vector<string> lines = devReadLines(ISSUES_FILE);
    for (size_t i = 0; i < lines.size(); ++i) {
        vector<string> f = splitLine(lines[i], SEP);
        if (f.size() != 6) {
            continue;
        }
        M5Issue iss;
        iss.bookId = trim(f[0]);
        iss.studentId = trim(f[1]);
        iss.issueDate = trim(f[2]);
        iss.dueDate = trim(f[3]);
        iss.returnDate = trim(f[4]);
        if (!devParseInt(trim(f[5]), iss.fine) || iss.fine < 0) {
            continue;
        }
        if (iss.bookId.empty() || iss.studentId.empty()) {
            continue;
        }
        list.push_back(iss);
    }
    return list;
}

static bool m5SaveIssues(const vector<M5Issue>& list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); ++i) {
        std::ostringstream oss;
        oss << list[i].bookId << SEP << list[i].studentId << SEP << list[i].issueDate << SEP
            << list[i].dueDate << SEP << list[i].returnDate << SEP << list[i].fine;
        lines.push_back(oss.str());
    }
    return devWriteLines(ISSUES_FILE, lines);
}

static int m5FindBook(const vector<M5Book>& books, const string& bookId) {
    for (size_t i = 0; i < books.size(); ++i) {
        if (books[i].id == bookId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static string m5BookTitle(const vector<M5Book>& books, const string& bookId) {
    int idx = m5FindBook(books, bookId);
    if (idx >= 0) {
        return books[idx].title;
    }
    return bookId;
}

static void m5PrintBooksTable(const vector<M5Book>& books) {
    if (books.empty()) {
        cout << "No books found.\n";
        return;
    }
    cout << std::left << std::setw(8) << "ID"
         << std::setw(26) << "Title"
         << std::setw(20) << "Author"
         << std::setw(16) << "Subject"
         << "Avail/Total\n";
    cout << "------------------------------------------------------------------------------------\n";
    for (size_t i = 0; i < books.size(); ++i) {
        cout << std::left << std::setw(8) << books[i].id
             << std::setw(26) << books[i].title
             << std::setw(20) << books[i].author
             << std::setw(16) << books[i].subject
             << books[i].availableCopies << "/" << books[i].totalCopies << "\n";
    }
    cout << "------------------------------------------------------------------------------------\n";
}

void searchBooksLibrary() {
    cout << "\n===== Library Book Search =====\n";
    string query = toLower(readLineNonEmpty("Search by title, author, or subject: "));
    if (query.empty()) {
        return;
    }
    vector<M5Book> books = m5LoadBooks();
    vector<M5Book> matches;
    for (size_t i = 0; i < books.size(); ++i) {
        if (toLower(books[i].title).find(query) != string::npos ||
            toLower(books[i].author).find(query) != string::npos ||
            toLower(books[i].subject).find(query) != string::npos) {
            matches.push_back(books[i]);
        }
    }
    if (matches.empty()) {
        cout << "No matching books found.\n";
        return;
    }
    m5PrintBooksTable(matches);
}

static void m5AddBook() {
    cout << "\n===== Add Book =====\n";
    string title = devReadBoundedLine("Book Title (no '|'): ", 80);
    if (title.empty()) return;
    string author = devReadBoundedLine("Author (no '|'): ", 60);
    if (author.empty()) return;
    string subject = devReadBoundedLine("Subject (no '|'): ", 40);
    if (subject.empty()) return;
    cout << "Total Copies (1-100): ";
    int copies = readInt(1, 100);

    vector<M5Book> books = m5LoadBooks();
    vector<string> ids;
    for (size_t i = 0; i < books.size(); ++i) {
        ids.push_back(books[i].id);
    }
    string newId = devNextPrefixedId(ids, "B", 3);
    books.push_back({ newId, title, author, subject, copies, copies });
    if (!m5SaveBooks(books)) {
        cout << "Error: could not save books file.\n";
        return;
    }
    logActivity("admin", "Added book " + newId + " (" + title + ")");
    cout << "Book added with ID: " << newId << "\n";
}

static void m5EditCopies() {
    cout << "\n===== Edit Book Copies =====\n";
    vector<M5Book> books = m5LoadBooks();
    m5PrintBooksTable(books);
    if (books.empty()) return;
    string bid = readLineNonEmpty("Enter Book ID: ");
    int idx = m5FindBook(books, bid);
    if (idx < 0) {
        cout << "Book not found.\n";
        return;
    }
    int issued = books[idx].totalCopies - books[idx].availableCopies;
    if (issued < 0) issued = 0;
    cout << "Current Total: " << books[idx].totalCopies << " | Currently Issued: " << issued << "\n";
    int minTotal = (issued > 1) ? issued : 1;
    cout << "New Total Copies (" << minTotal << "-100): ";
    int newTotal = readInt(minTotal, 100);
    books[idx].totalCopies = newTotal;
    books[idx].availableCopies = newTotal - issued;
    if (!m5SaveBooks(books)) {
        cout << "Error: could not save books file.\n";
        return;
    }
    logActivity("admin", "Updated copies of book " + bid + " to " + std::to_string(newTotal));
    cout << "Book copies updated.\n";
}

static void m5DeleteBook() {
    cout << "\n===== Delete Book =====\n";
    vector<M5Book> books = m5LoadBooks();
    m5PrintBooksTable(books);
    if (books.empty()) return;
    string bid = readLineNonEmpty("Enter Book ID to delete: ");
    int idx = m5FindBook(books, bid);
    if (idx < 0) {
        cout << "Book not found.\n";
        return;
    }
    vector<M5Issue> issues = m5LoadIssues();
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].bookId == bid && issues[i].returnDate == "-") {
            cout << "Cannot delete: this book currently has active issued copies.\n";
            return;
        }
    }
    if (!readYesNo("Confirm deleting book " + books[idx].title + " (" + bid + ")? (y/n): ")) {
        cout << "Cancelled.\n";
        return;
    }
    books.erase(books.begin() + idx);
    if (!m5SaveBooks(books)) {
        cout << "Error: could not save books file.\n";
        return;
    }
    logActivity("admin", "Deleted book " + bid);
    cout << "Book deleted.\n";
}

static void m5IssueBook() {
    cout << "\n===== Issue Book =====\n";
    string sid = readLineNonEmpty("Enter Student ID: ");
    if (!studentExists(sid)) {
        cout << "Student not found.\n";
        return;
    }
    vector<M5Book> books = m5LoadBooks();
    m5PrintBooksTable(books);
    if (books.empty()) return;
    string bid = readLineNonEmpty("Enter Book ID: ");
    int bIdx = m5FindBook(books, bid);
    if (bIdx < 0) {
        cout << "Book not found.\n";
        return;
    }
    if (books[bIdx].availableCopies <= 0) {
        cout << "No copies available for this book.\n";
        return;
    }

    vector<M5Issue> issues = m5LoadIssues();
    string today = devToday();
    int activeCount = 0;
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].studentId == sid && issues[i].returnDate == "-") {
            activeCount++;
            if (issues[i].bookId == bid) {
                cout << "This student already has an active copy of " << bid << ".\n";
                return;
            }
            if (today > issues[i].dueDate) {
                cout << "Cannot issue: student has an overdue book (" << issues[i].bookId
                     << ", due " << issues[i].dueDate << ").\n";
                return;
            }
        }
    }
    if (activeCount >= LIBRARY_MAX_BOOKS) {
        cout << "Cannot issue: student already holds " << LIBRARY_MAX_BOOKS << " active books.\n";
        return;
    }

    string dueDate = devAddDays(today, LIBRARY_LOAN_DAYS);
    issues.push_back({ bid, sid, today, dueDate, "-", 0 });
    books[bIdx].availableCopies--;
    if (!m5SaveBooks(books) || !m5SaveIssues(issues)) {
        cout << "Error: could not save library records.\n";
        return;
    }
    logActivity("admin", "Issued book " + bid + " to student " + sid);
    cout << "Book issued to " << getStudentName(sid) << " (" << sid << "). Due Date: " << dueDate << "\n";
}

static void m5ReturnBook() {
    cout << "\n===== Return Book =====\n";
    string sid = readLineNonEmpty("Enter Student ID: ");
    if (!studentExists(sid)) {
        cout << "Student not found.\n";
        return;
    }
    string bid = readLineNonEmpty("Enter Book ID: ");
    vector<M5Issue> issues = m5LoadIssues();
    int found = -1;
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].studentId == sid && issues[i].bookId == bid && issues[i].returnDate == "-") {
            found = static_cast<int>(i);
            break;
        }
    }
    if (found < 0) {
        cout << "No active issue found for this student and book.\n";
        return;
    }

    string today = devToday();
    int daysLate = devDaysBetween(issues[found].dueDate, today);
    int fine = (daysLate > 0) ? (daysLate * LIBRARY_FINE_PER_DAY) : 0;
    issues[found].returnDate = today;
    issues[found].fine = fine;

    vector<M5Book> books = m5LoadBooks();
    int bIdx = m5FindBook(books, bid);
    if (bIdx >= 0 && books[bIdx].availableCopies < books[bIdx].totalCopies) {
        books[bIdx].availableCopies++;
    }
    if (!m5SaveBooks(books) || !m5SaveIssues(issues)) {
        cout << "Error: could not save library records.\n";
        return;
    }
    logActivity("admin", "Returned book " + bid + " from student " + sid + " (fine " + std::to_string(fine) + ")");
    cout << "Book returned on " << today << ".\n";
    if (fine > 0) {
        cout << "Overdue by " << daysLate << " day(s). Late Fine: " << fine << " taka (collected at counter).\n";
    } else {
        cout << "Returned on time. Fine: 0 taka.\n";
    }
}

static void m5OverdueList() {
    cout << "\n===== Overdue Books =====\n";
    vector<M5Book> books = m5LoadBooks();
    vector<M5Issue> issues = m5LoadIssues();
    string today = devToday();
    int count = 0;

    cout << std::left << std::setw(14) << "Student ID"
         << std::setw(20) << "Student Name"
         << std::setw(8) << "Book"
         << std::setw(22) << "Title"
         << std::setw(12) << "Due Date"
         << std::setw(9) << "Overdue"
         << "Fine\n";
    cout << "---------------------------------------------------------------------------------------------\n";
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].returnDate != "-" || today <= issues[i].dueDate) {
            continue;
        }
        int days = devDaysBetween(issues[i].dueDate, today);
        int fine = days * LIBRARY_FINE_PER_DAY;
        string sName = studentExists(issues[i].studentId) ? getStudentName(issues[i].studentId) : "Unknown";
        cout << std::left << std::setw(14) << issues[i].studentId
             << std::setw(20) << sName
             << std::setw(8) << issues[i].bookId
             << std::setw(22) << m5BookTitle(books, issues[i].bookId)
             << std::setw(12) << issues[i].dueDate
             << std::setw(9) << (std::to_string(days) + "d")
             << fine << " taka\n";
        count++;
    }
    cout << "---------------------------------------------------------------------------------------------\n";
    if (count == 0) {
        cout << "No overdue books.\n";
    }
}

void viewStudentBooks(string studentId) {
    if (!studentExists(studentId)) {
        cout << "Student not found.\n";
        return;
    }
    cout << "\n===== Library Books: " << getStudentName(studentId) << " (" << studentId << ") =====\n";
    vector<M5Book> books = m5LoadBooks();
    vector<M5Issue> issues = m5LoadIssues();
    string today = devToday();

    cout << "\n--- Active Issued Books ---\n";
    int activeCount = 0;
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].studentId != studentId || issues[i].returnDate != "-") {
            continue;
        }
        activeCount++;
        int diff = devDaysBetween(today, issues[i].dueDate);
        cout << issues[i].bookId << " | " << m5BookTitle(books, issues[i].bookId)
             << " | Issued: " << issues[i].issueDate
             << " | Due: " << issues[i].dueDate << " | ";
        if (diff >= 0) {
            cout << diff << " day(s) left | Fine: 0 taka\n";
        } else {
            int late = -diff;
            cout << "OVERDUE by " << late << " day(s) | Fine so far: "
                 << (late * LIBRARY_FINE_PER_DAY) << " taka\n";
        }
    }
    if (activeCount == 0) {
        cout << "No active issued books.\n";
    }

    cout << "\n--- Borrow History ---\n";
    int histCount = 0;
    for (size_t i = 0; i < issues.size(); ++i) {
        if (issues[i].studentId != studentId || issues[i].returnDate == "-") {
            continue;
        }
        histCount++;
        cout << issues[i].bookId << " | " << m5BookTitle(books, issues[i].bookId)
             << " | Issued: " << issues[i].issueDate
             << " | Returned: " << issues[i].returnDate
             << " | Fine paid: " << issues[i].fine << " taka\n";
    }
    if (histCount == 0) {
        cout << "No returned book history.\n";
    }
}

void studentLibraryMenu(string studentId) {
    while (true) {
        clearScreen();
        cout << "===== Library (Student) =====\n";
        cout << "1. Search Books\n";
        cout << "2. My Books\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            searchBooksLibrary();
        } else if (choice == 2) {
            viewStudentBooks(studentId);
        }
        pauseScreen();
    }
}

void adminLibraryMenu() {
    while (true) {
        clearScreen();
        cout << "===== Library Management (Admin) =====\n";
        cout << "1. Add Book\n";
        cout << "2. Edit Book Copies\n";
        cout << "3. Delete Book\n";
        cout << "4. Issue Book\n";
        cout << "5. Return Book\n";
        cout << "6. Overdue List\n";
        cout << "7. List All Books\n";
        cout << "8. Search Books\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 8);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            m5AddBook();
        } else if (choice == 2) {
            m5EditCopies();
        } else if (choice == 3) {
            m5DeleteBook();
        } else if (choice == 4) {
            m5IssueBook();
        } else if (choice == 5) {
            m5ReturnBook();
        } else if (choice == 6) {
            m5OverdueList();
        } else if (choice == 7) {
            m5PrintBooksTable(m5LoadBooks());
        } else if (choice == 8) {
            searchBooksLibrary();
        }
        pauseScreen();
    }
}
