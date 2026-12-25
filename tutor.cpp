#include "functions.h"
#include "config.h"
#include "utils.h"
#include "devtools.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using std::cout;
using std::string;

static const int TT_SUBJECTS = 5;
static const char* TT_SUBJECT_NAMES[TT_SUBJECTS] = {
    "Mathematics", "English", "Physics", "Chemistry", "ICT"
};

static string ttSanitizeQuestion(const string& raw) {
    string cleaned;
    cleaned.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(raw[i]);
        if (c < 32 || c == 127) {
            continue;
        }
        cleaned.push_back(raw[i]);
    }
    size_t pos = string::npos;
    while ((pos = cleaned.find("<|")) != string::npos) {
        cleaned.erase(pos, 2);
    }
    while ((pos = cleaned.find("|>")) != string::npos) {
        cleaned.erase(pos, 2);
    }
    return trim(cleaned);
}

static string ttFindWeakestSubjectName(const string& studentId) {
    string latestExam = getLatestExamName(studentId);
    if (latestExam.empty()) {
        return "";
    }
    double avg = 0.0;
    double gpa = 0.0;
    bool pass = false;
    int marks[TT_SUBJECTS] = {0, 0, 0, 0, 0};
    if (!getStudentExamResult(studentId, latestExam, avg, gpa, pass, marks)) {
        return "";
    }
    int weakIdx = 0;
    for (int i = 1; i < TT_SUBJECTS; ++i) {
        if (marks[i] < marks[weakIdx]) {
            weakIdx = i;
        }
    }
    return TT_SUBJECT_NAMES[weakIdx];
}

static string ttBuildStudentContext(const string& studentId) {
    std::ostringstream oss;
    oss << "STUDENT CONTEXT:\n";
    oss << "Name: " << getStudentName(studentId) << "\n";
    oss << "Class: " << getStudentClass(studentId) << "\n";

    string latestExam = getLatestExamName(studentId);
    if (!latestExam.empty()) {
        double avg = 0.0;
        double gpa = 0.0;
        bool pass = false;
        int marks[TT_SUBJECTS] = {0, 0, 0, 0, 0};
        if (getStudentExamResult(studentId, latestExam, avg, gpa, pass, marks)) {
            int weakIdx = 0;
            for (int i = 1; i < TT_SUBJECTS; ++i) {
                if (marks[i] < marks[weakIdx]) {
                    weakIdx = i;
                }
            }
            oss << "Latest Exam (" << latestExam << "): ";
            for (int i = 0; i < TT_SUBJECTS; ++i) {
                if (i > 0) {
                    oss << ", ";
                }
                oss << TT_SUBJECT_NAMES[i] << " " << marks[i];
            }
            oss << "\nWeakest Subject: " << TT_SUBJECT_NAMES[weakIdx] << "\n";
        }
    }

    double attPct = 0.0;
    int classes = 0;
    double riskAvg = -1.0;
    string riskExam;
    string termName;
    string riskStatus = getStudentRiskDetails(studentId, attPct, classes, riskAvg, riskExam, termName);
    oss << "Attendance (" << termName << "): " << devFmtDouble(attPct, 1) << "%\n";
    oss << "Risk Status: " << riskStatus << "\n";

    string mentorName = getMentorNameForStudent(studentId);
    if (!mentorName.empty()) {
        oss << "Mentor: " << mentorName << "\n";
    }
    return oss.str();
}

static string ttBuildPrompt(const string& studentId, const string& question) {
    std::ostringstream oss;
    oss << "<|im_start|>system\n";
    oss << "You are a friendly, patient school tutor in SDMS. ";
    oss << "Explain step by step in simple words. ";
    oss << "Answer in the language of the question (Bengali or English). ";
    oss << "Keep answers short and clear. ";
    oss << "Never invent facts, formulas, or references; say when you are unsure. ";
    oss << "Stay focused on studying. ";
    oss << "Use the student context below only when relevant, and never talk about other students.\n\n";
    oss << ttBuildStudentContext(studentId);
    oss << "<|im_end|>\n";
    oss << "<|im_start|>user\n";
    oss << question << "\n";
    oss << "<|im_end|>\n";
    oss << "<|im_start|>assistant\n";
    return oss.str();
}

static void ttShowFallback(const string& studentId, const string& reason) {
    cout << "\nAI Tutor unavailable (" << reason << ").\n";
    cout << "Showing rule-based study help instead:\n";
    findWeakSubject(studentId);
}

#ifdef _WIN32

static string ttStripAnsi(const string& input) {
    string out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '\x1B') {
            if (i + 1 < input.size() && input[i + 1] == '[') {
                i += 2;
                while (i < input.size()) {
                    unsigned char ch = static_cast<unsigned char>(input[i]);
                    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) {
                        break;
                    }
                    ++i;
                }
            } else if (i + 1 < input.size()) {
                ++i;
            }
            continue;
        }
        if (input[i] != '\r') {
            out.push_back(input[i]);
        }
    }
    return out;
}

static string ttCleanModelOutput(const string& raw) {
    string text = ttStripAnsi(raw);

    size_t truncPos = text.find("(truncated)");
    if (truncPos != string::npos) {
        size_t nl = text.find('\n', truncPos);
        if (nl != string::npos) {
            text = text.substr(nl + 1);
        }
    } else {
        size_t astPos = text.rfind("<|im_start|>assistant");
        if (astPos != string::npos) {
            text = text.substr(astPos + string("<|im_start|>assistant").size());
        } else {
            size_t cmdPos = text.find("available commands:");
            if (cmdPos != string::npos) {
                size_t blank = text.find("\n\n", cmdPos);
                if (blank != string::npos) {
                    text = text.substr(blank + 2);
                }
            }
        }
    }

    const char* endMarkers[4] = {"Exiting...", "<|im_end|>", "<|endoftext|>", "<|im_start|>"};
    size_t cutPos = text.size();
    for (int i = 0; i < 4; ++i) {
        size_t p = text.find(endMarkers[i]);
        if (p != string::npos && p < cutPos) {
            cutPos = p;
        }
    }
    text = text.substr(0, cutPos);
    return trim(text);
}

static bool ttFileExists(const string& path) {
    DWORD attr = GetFileAttributesA(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

static string ttGetExeDir() {
    char buf[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return ".";
    }
    string full(buf, len);
    size_t slash = full.find_last_of("\\/");
    if (slash == string::npos) {
        return ".";
    }
    return full.substr(0, slash);
}

static bool ttResolvePaths(string& modelPath, string& cliPath, string& workDir) {
    string exeDir = ttGetExeDir();
    string m1 = exeDir + "\\" + AI_TUTOR_MODEL;
    string c1 = exeDir + "\\" + AI_TUTOR_CLI;
    if (ttFileExists(m1) && ttFileExists(c1)) {
        modelPath = m1;
        cliPath = c1;
        workDir = exeDir;
        return true;
    }

    char curBuf[MAX_PATH];
    DWORD curLen = GetCurrentDirectoryA(MAX_PATH, curBuf);
    string curDir = (curLen > 0 && curLen < MAX_PATH) ? string(curBuf, curLen) : ".";
    string m2 = curDir + "\\" + AI_TUTOR_MODEL;
    string c2 = curDir + "\\" + AI_TUTOR_CLI;
    if (ttFileExists(m2) && ttFileExists(c2)) {
        modelPath = m2;
        cliPath = c2;
        workDir = curDir;
        return true;
    }

    modelPath = m1;
    cliPath = c1;
    workDir = exeDir;
    return false;
}

static string ttMakeTempFilePath(const string& tag) {
    char tmpDir[MAX_PATH];
    DWORD len = GetTempPathA(MAX_PATH, tmpDir);
    string dir = (len > 0 && len < MAX_PATH) ? string(tmpDir, len) : ".\\";
    std::ostringstream oss;
    oss << dir << "sdms_" << tag << "_" << GetCurrentProcessId() << ".txt";
    return oss.str();
}

static bool ttRunModel(const string& promptText, string& answerOut, string& errorReason) {
    string modelPath;
    string cliPath;
    string workDir;
    if (!ttResolvePaths(modelPath, cliPath, workDir)) {
        if (!ttFileExists(modelPath)) {
            errorReason = "model file not found";
        } else {
            errorReason = "llama-cli.exe not found";
        }
        return false;
    }

    string promptFile = ttMakeTempFilePath("prompt");
    string responseFile = ttMakeTempFilePath("response");

    {
        std::ofstream pf(promptFile.c_str(), std::ios::binary);
        if (!pf.is_open()) {
            errorReason = "could not create temporary prompt file";
            return false;
        }
        pf.write(promptText.data(), static_cast<std::streamsize>(promptText.size()));
        pf.flush();
        if (!pf) {
            std::remove(promptFile.c_str());
            errorReason = "could not write temporary prompt file";
            return false;
        }
    }

    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;

    HANDLE outHandle = CreateFileA(
        responseFile.c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        &sa,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (outHandle == INVALID_HANDLE_VALUE) {
        std::remove(promptFile.c_str());
        errorReason = "could not create temporary response file";
        return false;
    }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = outHandle;
    si.hStdError = outHandle;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    std::ostringstream cmd;
    cmd << "\"" << cliPath << "\" "
        << "-m \"" << modelPath << "\" "
        << "-f \"" << promptFile << "\" "
        << "-c " << AI_TUTOR_CONTEXT_SIZE << " "
        << "-n " << AI_TUTOR_MAX_TOKENS << " "
        << "--single-turn --no-display-prompt --no-show-timings --log-disable --simple-io --temp 0.2";

    string cmdStr = cmd.str();
    std::vector<char> cmdBuf(cmdStr.begin(), cmdStr.end());
    cmdBuf.push_back('\0');

    BOOL started = CreateProcessA(
        cliPath.c_str(),
        cmdBuf.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        workDir.c_str(),
        &si,
        &pi
    );

    CloseHandle(outHandle);

    if (!started) {
        std::remove(promptFile.c_str());
        std::remove(responseFile.c_str());
        errorReason = "failed to start llama-cli.exe";
        return false;
    }

    cout << "\nThinking... please wait (up to " << AI_TUTOR_TIMEOUT_SECONDS << " seconds)...\n";
    cout.flush();

    DWORD waitMs = static_cast<DWORD>(AI_TUTOR_TIMEOUT_SECONDS) * 1000UL;
    DWORD waitRes = WaitForSingleObject(pi.hProcess, waitMs);

    if (waitRes == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, 2000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        std::remove(promptFile.c_str());
        std::remove(responseFile.c_str());
        errorReason = "model timed out";
        return false;
    }

    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    string rawOutput;
    {
        std::ifstream rf(responseFile.c_str(), std::ios::binary);
        if (rf.is_open()) {
            std::ostringstream buf;
            buf << rf.rdbuf();
            rawOutput = buf.str();
        }
    }

    std::remove(promptFile.c_str());
    std::remove(responseFile.c_str());

    if (waitRes != WAIT_OBJECT_0 || exitCode != 0) {
        errorReason = "model exited with error";
        return false;
    }

    answerOut = ttCleanModelOutput(rawOutput);
    if (answerOut.empty()) {
        errorReason = "empty model response";
        return false;
    }

    return true;
}

#else

static bool ttRunModel(const string& promptText, string& answerOut, string& errorReason) {
    (void)promptText;
    (void)answerOut;
    errorReason = "AI Tutor requires Windows";
    return false;
}

#endif

static void ttProcessQuestion(const string& studentId, const string& question) {
    logActivity(studentId, "Used AI Tutor");
    string promptText = ttBuildPrompt(studentId, question);
    string answer;
    string errorReason;
    if (ttRunModel(promptText, answer, errorReason)) {
        cout << "\nAI Tutor:\n" << answer << "\n\n";
        cout << "Note: this answer comes from a small AI model (Qwen 0.5B) and may contain mistakes. "
             << "Please check important answers with your teacher.\n";
    } else {
        ttShowFallback(studentId, errorReason);
    }
}

static void ttAskQuestionLoop(const string& studentId) {
    while (true) {
        cout << "\nEnter your study question (max " << AI_TUTOR_MAX_QUESTION << " chars): ";
        string raw;
        if (!std::getline(std::cin, raw)) {
            return;
        }
        raw = trim(raw);
        if (raw.empty()) {
            cout << "Question cannot be empty. Please try again.\n";
            continue;
        }
        if (raw.size() > static_cast<size_t>(AI_TUTOR_MAX_QUESTION)) {
            cout << "Question too long (maximum " << AI_TUTOR_MAX_QUESTION << " characters). Please try again.\n";
            continue;
        }
        string clean = ttSanitizeQuestion(raw);
        if (clean.empty()) {
            cout << "Question has no valid text. Please try again.\n";
            continue;
        }

        ttProcessQuestion(studentId, clean);

        if (!readYesNo("\nAsk another question? (y/n): ")) {
            return;
        }
    }
}

static void ttWeakestSubjectHelp(const string& studentId) {
    string weakSubj = ttFindWeakestSubjectName(studentId);
    if (weakSubj.empty()) {
        cout << "\nNo exam result has been entered for you yet.\n";
        return;
    }
    string question = "Explain how I can improve in " + weakSubj +
                      ". Give 5 study tips and 3 short practice questions.";
    cout << "\nAsking AI Tutor for help with your weakest subject (" << weakSubj << ")...\n";
    ttProcessQuestion(studentId, question);
}

void runAiTutorMenu(string studentId) {
    while (true) {
        clearScreen();
        cout << "===== AI Tutor (Student) =====\n";
        cout << "1. Ask a question\n";
        cout << "2. Get help for my weakest subject\n";
        cout << "0. Back\n";
        cout << "Enter your choice: ";
        int choice = readInt(0, 2);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            ttAskQuestionLoop(studentId);
        } else if (choice == 2) {
            ttWeakestSubjectHelp(studentId);
        }
        pauseScreen();
    }
}
