# AI Tutor Module (`ai_tutor/`)

Offline local LLM tutor integrated into **SDMS (School Development Management System)** using **`llama.cpp`** and **`Qwen 2.5 0.5B Instruct (Q4_K_M)`** — no internet connection or cloud API key required.

---

## How It Works

### 1. Integrated Mode (via SDMS)
From the student menu inside `sdms.exe`, `tutor.cpp` (`runAiTutorMenu`) builds a personalized prompt that includes:
- Student **name** and **class**
- Latest exam marks across all 5 subjects (`Mathematics`, `English`, `Physics`, `Chemistry`, `ICT`) and **weakest subject**
- Term-scoped **attendance %** and **risk status**
- Assigned **mentor** (when available)

User questions are sanitized (control characters and `<|` / `|>` tokens are stripped) and capped at **300 characters**, then executed locally through `llama.cpp\build\bin\Release\llama-cli.exe` with:
- **Model:** `models\qwen2.5-0.5b-instruct-q4_k_m.gguf`
- **Context size:** `2048` tokens
- **Max output:** `512` tokens
- **Timeout:** `90` seconds
- **Languages:** Replies in **English or Bengali**, matching the student's question.

### 2. Standalone Mode (`assistant.c`)
You can also compile and run the standalone C wrapper directly from the `ai_tutor/` directory:

```powershell
cd ai_tutor
gcc assistant.c -o assistant.exe
.\assistant.exe
```

It resolves paths relative to `ai_tutor/` (`models\qwen2.5-0.5b-instruct-q4_k_m.gguf` and `llama.cpp\build\bin\Release\llama-cli.exe`), writes the system + user prompt to `prompt.txt`, runs `llama-cli.exe`, and stores the output in `response.txt`.

---

## Directory Contents

```text
ai_tutor/
├── README.md        # This file
├── assistant.c      # Standalone C CLI wrapper for llama-cli.exe
├── prompt.txt       # Generated prompt buffer sent to llama-cli
├── response.txt     # Latest model response buffer
├── llama.cpp/
│   └── build/bin/Release/   # Prebuilt Windows executables & DLLs (incl. llama-cli.exe)
└── models/
    ├── qwen2.5-0.5b-instruct-q4_k_m.gguf  # Primary model (~469 MB, Git LFS)
    ├── ggml-vocab-*.gguf                  # Vocabulary files (Git LFS)
    ├── ggml-vocab-*.gguf.inp / .out       # Vocabulary test vectors
    └── templates/                         # Chat templates (.jinja)
```

---

## Getting the Model Weights (Git LFS)

All `*.gguf` files are tracked using **Git LFS** (see root `.gitattributes`). After cloning the repository:

```powershell
git lfs install
git lfs pull
```

If you use a different model or binary location, update `AI_TUTOR_MODEL` and `AI_TUTOR_CLI` in [`../config.h`](../config.h) (and `MODEL_REL` / `LLAMA_REL` in `assistant.c` if using standalone mode).
