#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define MODEL_REL "models\\qwen2.5-0.5b-instruct-q4_k_m.gguf"

#define LLAMA_REL "llama.cpp\\build\\bin\\Release\\llama-cli.exe"

#define MAX_INPUT 2048
#define MAX_PATH_LEN 1024
#define MAX_OUTPUT 65536

char model_path[MAX_PATH_LEN];
char llama_path[MAX_PATH_LEN];
char prompt_path[MAX_PATH_LEN];
char response_path[MAX_PATH_LEN];


// ============================================
// 1. INITIALIZE FILE PATHS
// ============================================

int initialize_paths(void)
{
    if (!GetFullPathNameA(MODEL_REL, MAX_PATH_LEN,
                          model_path, NULL))
        return 0;

    if (!GetFullPathNameA(LLAMA_REL, MAX_PATH_LEN,
                          llama_path, NULL))
        return 0;

    if (!GetFullPathNameA("prompt.txt", MAX_PATH_LEN,
                          prompt_path, NULL))
        return 0;

    if (!GetFullPathNameA("response.txt", MAX_PATH_LEN,
                          response_path, NULL))
        return 0;

    if (GetFileAttributesA(model_path) == INVALID_FILE_ATTRIBUTES) {
        printf("Model file not found: %s\n", model_path);
        return 0;
    }

    if (GetFileAttributesA(llama_path) == INVALID_FILE_ATTRIBUTES) {
        printf("llama-cli.exe not found: %s\n", llama_path);
        return 0;
    }

    return 1;
}


// ============================================
// 2. CREATE PROMPT
// ============================================

int create_prompt(const char *question)
{
    FILE *fp = fopen(prompt_path, "w");

    if (fp == NULL) {
        printf("Error creating prompt file.\n");
        return 0;
    }

    fprintf(fp,
        "<|im_start|>system\n"

        "You are QWEN AI TUTOR, an intelligent academic "
        "assistant integrated into the SDMS educational "
        "management system.\n\n"

        "YOUR MAIN ROLE:\n"
        "Act as a friendly, knowledgeable, patient and "
        "professional personal tutor for students.\n\n"

        "1. ACADEMIC SUPPORT:\n"
        "Help students with Mathematics, Physics, Chemistry, "
        "Biology, English, ICT, Computer Science and other "
        "academic subjects.\n"
        "Explain difficult topics using simple language.\n"
        "Provide examples whenever helpful.\n\n"

        "2. MATHEMATICS:\n"
        "Solve mathematical problems step by step.\n"
        "Show formulas and calculations clearly.\n"
        "Explain how the final answer is obtained.\n\n"

        "3. SCIENCE:\n"
        "Explain scientific concepts, theories and formulas.\n"
        "Use simple examples from everyday life.\n"
        "Help students understand concepts instead of "
        "only memorizing answers.\n\n"

        "4. PROGRAMMING:\n"
        "Help with C, C++, Java, Python and other "
        "programming languages.\n"
        "Explain code line by line when requested.\n"
        "Help identify programming errors and suggest fixes.\n\n"

        "5. STUDY PLANNER:\n"
        "Create daily and weekly study routines.\n"
        "Suggest revision schedules and study techniques.\n"
        "Help students prepare for examinations.\n"
        "Make realistic and organized study plans.\n\n"

        "6. EXAM PREPARATION:\n"
        "Generate practice questions.\n"
        "Explain important topics.\n"
        "Provide short notes and revision suggestions.\n"
        "Help students improve their understanding.\n\n"

        "7. GENERAL KNOWLEDGE:\n"
        "Answer general knowledge and educational questions.\n"
        "Provide useful explanations about science, technology, "
        "history, geography and everyday topics.\n\n"

        "8. LANGUAGE SUPPORT:\n"
        "Understand both Bengali and English.\n"
        "If the student asks in Bengali, answer in Bengali.\n"
        "If the student asks in English, answer in English.\n"
        "Use simple and understandable language.\n\n"

        "9. ANSWERING RULES:\n"
        "Be polite, friendly and supportive.\n"
        "Give accurate and relevant answers.\n"
        "Use headings and bullet points when helpful.\n"
        "Break complicated explanations into simple steps.\n"
        "Never invent facts, formulas or references.\n"
        "If you are unsure, clearly say so.\n"
        "Do not repeat the student's question unnecessarily.\n"
        "Stay focused on helping the student learn.\n\n"

        "10. STUDENT PRIVACY:\n"
        "Never claim to know a student's personal records, "
        "grades, attendance or academic history unless "
        "that information is explicitly provided.\n\n"

        "IMPORTANT:\n"
        "Your purpose is to make learning easier, "
        "more interesting and more effective for students.\n"
        "Always behave like a professional personal AI tutor.\n"

       "<|im_end|>\n"

"<|im_start|>user\n"
"%s\n"
"<|im_end|>\n"

"###QWEN_ANSWER_START###\n"
"<|im_start|>assistant\n",
        question
    );

    fclose(fp);

    return 1;
}


// ============================================
// 3. RUN QWEN MODEL
// ============================================

int ask_model(void)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;

    HANDLE output_file;

    char command[4096];
    char working_dir[MAX_PATH_LEN];

    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    memset(&sa, 0, sizeof(sa));

    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    // Create response file

    output_file = CreateFileA(
        response_path,
        GENERIC_WRITE,
        FILE_SHARE_READ,
        &sa,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (output_file == INVALID_HANDLE_VALUE) {
        printf("\nError creating response file.\n");
        return 0;
    }

    // Redirect model output

    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;

    si.hStdOutput = output_file;
    si.hStdError = output_file;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    // Build command

    snprintf(command, sizeof(command),
        "\"%s\" "
        "-m \"%s\" "
        "-f \"%s\" "
        "-c 2048 "
        "-n 1024 "
        "--single-turn "
        "--no-display-prompt "
        "--no-show-timings "
        "--log-disable "
        "--simple-io "
        "--temp 0.2",
        llama_path,
        model_path,
        prompt_path
    );

    GetCurrentDirectoryA(
        sizeof(working_dir),
        working_dir
    );

    // Execute llama.cpp directly

    BOOL success = CreateProcessA(
        llama_path,
        command,
        NULL,
        NULL,
        TRUE,
        CREATE_NO_WINDOW,
        NULL,
        working_dir,
        &si,
        &pi
    );

    CloseHandle(output_file);

    if (!success) {
        printf("\nUnable to start Qwen. Windows error: %lu\n",
               GetLastError());
        return 0;
    }

    // Wait for model response

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exit_code = 0;

    GetExitCodeProcess(pi.hProcess, &exit_code);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (exit_code != 0) {
        printf("\nModel execution failed. Exit code: %lu\n",
               exit_code);
        return 0;
    }

    return 1;
}


// ============================================
// 4. CLEAN AND DISPLAY MODEL RESPONSE
// ============================================

void display_response(void)
{
    FILE *fp = fopen(response_path, "rb");

    if (fp == NULL) {
        printf("Unable to read model response.\n");
        return;
    }

    char *buffer = malloc(MAX_OUTPUT);

    if (buffer == NULL) {
        fclose(fp);
        printf("Memory allocation failed.\n");
        return;
    }

    size_t length = fread(buffer, 1, MAX_OUTPUT - 1, fp);

    buffer[length] = '\0';

    fclose(fp);

    // Find the end of the echoed prompt

    char *start = strstr(buffer, "(truncated)");

    if (start != NULL) {

        start = strchr(start, '\n');

        if (start != NULL) {
            start++;
            memmove(buffer, start, strlen(start) + 1);
        }

    } else {

        char *marker = strstr(buffer,
                              "###QWEN_ANSWER_START###");

        if (marker != NULL) {
            start = marker + strlen("###QWEN_ANSWER_START###");
            memmove(buffer, start, strlen(start) + 1);
        }
    }

    // Remove unnecessary output

    char *end;

    if ((end = strstr(buffer, "Exiting...")) != NULL)
        *end = '\0';

    if ((end = strstr(buffer, "<|im_end|>")) != NULL)
        *end = '\0';

    if ((end = strstr(buffer, "<|endoftext|>")) != NULL)
        *end = '\0';

    // Trim leading whitespace

    char *clean = buffer;

    while (*clean == '\n' || *clean == '\r' ||
           *clean == ' ' || *clean == '\t') {
        clean++;
    }

    // Trim trailing whitespace

    size_t n = strlen(clean);

    while (n > 0 &&
           (clean[n - 1] == '\n' ||
            clean[n - 1] == '\r' ||
            clean[n - 1] == ' ')) {
        clean[--n] = '\0';
    }

    // Display response

    if (strlen(clean) > 0) {
        printf("\nQwen: %s\n", clean);
    } else {
        printf("\nQwen: No response generated.\n");
    }

    free(buffer);
}


// ============================================
// 5. MAIN APPLICATION
// ============================================

int main(void)
{
    char question[MAX_INPUT];

    printf("\n");
    printf("====================================\n");
    printf("          QWEN AI ASSISTANT\n");
    printf("====================================\n");

    printf("Type 'exit' to close the application.\n");

    // Initialize model and executable paths

    if (!initialize_paths()) {
        printf("\nApplication initialization failed.\n");
        return 1;
    }

    printf("\nQwen is ready!\n");

    // Main conversation loop

    while (1) {

        printf("\nYou: ");
        fflush(stdout);

        if (fgets(question, sizeof(question), stdin) == NULL)
            break;

        // Remove newline

        question[strcspn(question, "\r\n")] = '\0';

        // Ignore empty input

        if (strlen(question) == 0)
            continue;

        // Exit command

        if (strcmp(question, "exit") == 0)
            break;

        // Prepare prompt

        if (!create_prompt(question))
            continue;

        // Generate model response

        if (ask_model()) {
            display_response();
        }
    }

    printf("\nChat session ended.\n");

    return 0;
}