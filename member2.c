/* MEMBER 2 MODULE: Patient, Doctor, AI Health Assistant */
#include "member2.h"
#include "../common.h"
#include "../Member3/member3.h"
#ifdef _WIN32
#include <windows.h>
#endif
static int read_pin_or_back(char *pin) {
    for (;;) {
        read_line("4-digit PIN (0 = Back): ", pin, 8);
        if (strcmp(pin, "0") == 0) return 0;
        int ok = strlen(pin) == 4;
        for (int i = 0; ok && pin[i]; i++) if (!isdigit((unsigned char)pin[i])) ok = 0;
        if (ok) return 1;
        puts("PIN must be exactly 4 digits, or enter 0 to go back.");
    }
}

static int patient_auth(void) {
    for (;;) {
        clear_screen();
        puts("\n1. Login\n2. New registration\n0. Back");
        int c = read_int("Choice: ", 0, 2);
        char ph[PHONELEN], pin[8];
        if (c == 0) return -1;
        if (c == 2) {
            if (np >= MAX_PAT) { puts("Patient storage is full."); return -1; }
            for (;;) {
                read_line("Mobile number (0 = Back): ", ph, sizeof ph);
                if (strcmp(ph, "0") == 0) break;
                if (!valid_mobile(ph)) { puts("Mobile number must be 11 digits and start with 01."); continue; }
                int duplicate = 0;
                for (int i = 0; i < np; i++) if (strcmp(pat[i].phone, ph) == 0) duplicate = 1;
                if (duplicate) { puts("This number is already registered. Please login."); break; }
                Patient candidate;
                memset(&candidate, 0, sizeof candidate);
                strcpy(candidate.phone, ph);
                read_line("Your name (0 = Back): ", candidate.name, sizeof candidate.name);
                if (strcmp(candidate.name, "0") == 0) break;
                if (!candidate.name[0]) { puts("Name cannot be empty."); continue; }
                if (!read_pin_or_back(pin)) break;
                md5_hash(pin, candidate.pin);
                pat[np] = candidate;
                np++; save_all();
                puts("Registration complete.");
                return np - 1;
            }
            continue;
        }
        for (int t = 1; t <= 3; t++) {
            read_line("Mobile number (0 = Back): ", ph, sizeof ph);
            if (strcmp(ph, "0") == 0) break;
            read_line("PIN (0 = Back): ", pin, sizeof pin);
            if (strcmp(pin, "0") == 0) break;
            for (int i = 0; i < np; i++)
                if (strcmp(pat[i].phone, ph) == 0 && md5_verify(pat[i].pin, pin)) { printf("Welcome, %s.\n", pat[i].name); return i; }
            printf("Wrong mobile number or PIN (attempt %d of 3).\n", t);
        }
        return -1;
    }
}

static int free_slots(const Doctor *d) { int c = 0; for (int i = 0; i < NSLOT; i++) if (!d->booked[i]) c++; return c; }

static void book_one(int p) {
    for (;;) {
        clear_screen();
        puts("\nSpecialization:");
        print_menu(SPEC, 1, NSPEC - 1);
        puts("  0. Back to Patient Menu");
        int sp = read_int("Choose: ", 0, NSPEC - 1);
        if (sp == 0) return;

        for (;;) {
            int list[MAX_DOC], n = 0;
            clear_screen();
            printf("\nAvailable doctors - %s\n", SPEC[sp]);
            for (int i = 0; i < nd; i++)
                if (doc[i].verified && doc[i].spec == sp && free_slots(&doc[i]) > 0) list[n++] = i;
            if (n == 0) {
                puts("No doctor with a free slot. Choose another specialization.");
                pause_screen("\nPress Enter to return to Specialization...");
                break;
            }
            for (int i = 0; i < n; i++) {
                Doctor *d = &doc[list[i]];
                int hi = find_h(d->hospital_id);
                printf("  %d. %s | %s | Fee: %.2f Taka | Free slots: %d\n", i + 1, d->name,
                       hi >= 0 ? hosp[hi].name : "-", d->fee, free_slots(d));
            }
            puts("  0. Back to Specialization");
            int c = read_int("Select doctor: ", 0, n);
            if (c == 0) break;
            Doctor *d = &doc[list[c - 1]];

            for (;;) {
                clear_screen();
                printf("\nFree slots for %s\n", d->name);
                for (int i = 0; i < NSLOT; i++) if (!d->booked[i]) printf("  %d. %s\n", i + 1, d->slot[i]);
                puts("  0. Back to Doctor List");
                int slot_choice = read_int("Choose slot number: ", 0, NSLOT);
                if (slot_choice == 0) break;
                int slot = slot_choice - 1;
                if (d->booked[slot]) { puts("That slot is already booked."); continue; }
                if (na >= MAX_APPT) { puts("Appointment storage is full."); return; }
                char problem[120];
                read_line("Describe your problem briefly (0 = Back): ", problem, sizeof problem);
                if (strcmp(problem, "0") == 0) continue;
                if (!problem[0]) { puts("Please enter a short description."); continue; }
                Appointment *a = &appt[na];
                memset(a, 0, sizeof *a);
                for (int i = 0; i < na; i++) if (appt[i].no > a->no) a->no = appt[i].no;
                a->no++;
                strcpy(a->phone, pat[p].phone);
                a->doctor_id = d->id; a->slot = slot; a->date = time(NULL);
                strncpy(a->problem, problem, sizeof a->problem - 1);
                d->booked[slot] = 1;
                na++;
                save_all();
                printf("\nAppointment confirmed. Appointment no: A-%04d | %s | %s\n", a->no, d->name, d->slot[slot]);
                return;
            }
        }
    }
}

static void consult_history(int p) {
    clear_screen();
    int c = 0;
    puts("\n--- My consultations ---");
    for (int i = 0; i < na; i++) {
        if (strcmp(appt[i].phone, pat[p].phone) != 0) continue;
        int di = find_doc(appt[i].doctor_id);
        const char *slot_name = (di >= 0 && appt[i].slot >= 0 && appt[i].slot < NSLOT)
                                ? doc[di].slot[appt[i].slot] : "Unknown";
        printf("\nA-%04d | %s | slot %s | %s\n  Problem: %s\n", appt[i].no,
               di >= 0 ? doc[di].name : "?", slot_name,
               appt[i].done ? "Completed" : "Pending", appt[i].problem);
        if (appt[i].done) printf("  Advice: %s\n  Prescription: %s\n", appt[i].advice, appt[i].prescription);
        c++;
    }
    if (!c) puts("No consultations yet.");
}

static void patient_menu(void) {
    clear_screen();
    int p = patient_auth();
    if (p < 0) return;
    pause_screen("\nPress Enter to continue to Patient Menu...");
    for (;;) {
        clear_screen();
        puts("\n=== ONLINE CONSULTATION ===\n  1. Book consultation\n  2. My consultation history\n  0. Back");
        int c = read_int("Choice: ", 0, 2);
        if (c == 1) book_one(p);
        else if (c == 2) consult_history(p);
        else return;
        pause_screen("\nPress Enter to return to Patient Menu...");
    }
}

static void doctor_menu(void) {
    clear_screen();
    char bm[20], pw[PASSLEN];
    int di = -1;
    for (int t = 1; t <= 3 && di < 0; t++) {
        read_line("BMDC registration number (0 = Back): ", bm, sizeof bm);
        if (strcmp(bm, "0") == 0) return;
        read_line("Password (0 = Back): ", pw, sizeof pw);
        if (strcmp(pw, "0") == 0) return;
        for (int i = 0; i < nd; i++)
            if (ci_eq(doc[i].bmdc, bm) && md5_verify(doc[i].password, pw)) { di = i; break; }
        if (di < 0) printf("Wrong BMDC number or password (attempt %d of 3).\n", t);
    }
    if (di < 0) { puts("Too many wrong attempts. Access denied."); return; }
    clear_screen();
    if (!doc[di].verified) { puts("Your registration is not verified yet. Please contact the admin."); return; }
    Doctor *d = &doc[di];
    for (;;) {
        clear_screen();
        printf("\n=== DOCTOR MENU: %s ===\n  1. My pending appointments\n  2. Give consultation & prescription\n  3. Refer patient\n  0. Logout\n", d->name);
        int c = read_int("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1 || c == 2) {
            clear_screen();
            int cnt = 0;
            puts("\nPending appointments:");
            for (int i = 0; i < na; i++)
                if (appt[i].doctor_id == d->id && !appt[i].done) {
                    printf("  A-%04d | patient %s | %s | %s\n", appt[i].no, appt[i].phone, d->slot[appt[i].slot], appt[i].problem);
                    cnt++;
                }
            if (!cnt) { puts("  None."); pause_screen("\nPress Enter to return to Doctor Menu..."); continue; }
            if (c == 2) {
                int no = read_int("Appointment number (digits only, 0 = cancel): ", 0, 999999);
                if (no == 0) continue;
                int found = -1;
                for (int i = 0; i < na; i++) if (appt[i].no == no && appt[i].doctor_id == d->id && !appt[i].done) found = i;
                if (found < 0) { puts("Pending appointment not found."); pause_screen("\nPress Enter to return to Doctor Menu..."); continue; }
                read_line("Advice (0 = Back): ", appt[found].advice, sizeof appt[found].advice);
                if (strcmp(appt[found].advice, "0") == 0 || !appt[found].advice[0]) continue;
                read_line("Prescription (0 = Back): ", appt[found].prescription, sizeof appt[found].prescription);
                if (strcmp(appt[found].prescription, "0") == 0 || !appt[found].prescription[0]) continue;
                appt[found].done = 1;
                if (appt[found].slot >= 0 && appt[found].slot < NSLOT) {
                    d->booked[appt[found].slot] = 0;
                }
                save_all();
                puts("Consultation record saved. The appointment slot is now available again.");
            }
        } else {
            clear_screen();
            int hi = find_h(d->hospital_id);
            if (hi < 0) puts("Your hospital is not registered."); else refer_patient(hi);
        }
        pause_screen("\nPress Enter to return to Doctor Menu...");
    }
}

/* ------------------------------------------------------------------ */
/*  AI HEALTH GUIDELINES: AI-ONLY Llama 3 / TinyLlama                  */
/* ------------------------------------------------------------------ */
#ifdef _WIN32
static int file_exists(const char *path) {
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int first_gguf_in(const char *dir, char *model, size_t cap) {
    char pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    snprintf(pattern, sizeof pattern, "%s\\*.gguf", dir);
    h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            snprintf(model, cap, "%s\\%s", dir, fd.cFileName);
            FindClose(h);
            return 1;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 0;
}

static int locate_ai_model(const char *root, const char *folder,
                           char *exe, size_t exe_cap,
                           char *model, size_t model_cap,
                           char *workdir, size_t work_cap) {
    char base[MAX_PATH], candidate[MAX_PATH], model_dir[MAX_PATH];
    snprintf(base, sizeof base, "%s\\%s", root, folder);

    snprintf(candidate, sizeof candidate, "%s\\llama-cli.exe", base);
    if (file_exists(candidate)) {
        snprintf(exe, exe_cap, "%s", candidate);
        snprintf(workdir, work_cap, "%s", base);
    } else {
        snprintf(candidate, sizeof candidate, "%s\\bin\\llama-cli.exe", base);
        if (file_exists(candidate)) {
            snprintf(exe, exe_cap, "%s", candidate);
            snprintf(workdir, work_cap, "%s\\bin", base);
        } else {
            snprintf(candidate, sizeof candidate, "%s\\llama\\llama-cli.exe", base);
            if (!file_exists(candidate)) return 0;
            snprintf(exe, exe_cap, "%s", candidate);
            snprintf(workdir, work_cap, "%s\\llama", base);
        }
    }
    snprintf(model_dir, sizeof model_dir, "%s\\models", base);
    if (first_gguf_in(model_dir, model, model_cap)) return 1;
    if (first_gguf_in(base, model, model_cap)) return 1;
    return 0;
}

static int find_project_root(char *root, size_t cap) {
    char exe_path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, exe_path, MAX_PATH);
    char *cut;
    if (n == 0 || n >= MAX_PATH) return 0;
    cut = strrchr(exe_path, '\\');
    if (!cut) return 0;
    *cut = '\0';
    for (int level = 0; level < 6; ++level) {
        char marker[MAX_PATH];
        snprintf(marker, sizeof marker, "%s\\HSBD_CodeBlocks.cbp", exe_path);
        if (file_exists(marker)) {
            snprintf(root, cap, "%s", exe_path);
            return 1;
        }
        cut = strrchr(exe_path, '\\');
        if (!cut) break;
        *cut = '\0';
    }
    return 0;
}

static int run_ai_process(const char *exe, const char *model,
                          const char *workdir, const char *question,
                          char *response, size_t response_cap) {
    SECURITY_ATTRIBUTES sa;
    HANDLE read_pipe = NULL, write_pipe = NULL, nul_handle = NULL;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char prompt[7000];
    char command[10000];
    DWORD exit_code = 1;
    size_t used = 0;
    snprintf(prompt, sizeof prompt,
        "<|im_start|>system\n"
        "You are HSBD AI Health Assistant, an English-only educational health information assistant. "
        "Answer clearly, accurately, and compassionately in English. Provide general health information, not a diagnosis. "
        "Explain possible causes as possibilities only. Suggest low-risk general self-care when appropriate and explain warning signs. "
        "Do not prescribe medicines, doses, or treatment schedules. Do not recommend antibiotics or prescription-only medicines. "
        "Do not claim certainty or promise a cure. Ask a brief follow-up question when important information is missing. "
        "For severe or emergency symptoms, advise immediate help from a trusted adult and urgent medical care; in Bangladesh call 999. "
        "At the end, output exactly one separate line: SPECIALTY: General Medicine. "
        "Choose one label only from General Medicine, Cardiology, Neurology, Surgery, Gynecology, Pediatrics, Orthopedics. "
        "Use General Medicine if uncertain.\n<|im_end|>\n"
        "<|im_start|>user\n%s\n<|im_end|>\n"
        "<|im_start|>assistant\n", question);
    for (size_t i = 0; prompt[i]; ++i) if (prompt[i] == '"') prompt[i] = '\'';
    snprintf(command, sizeof command, "\"%s\" -m \"%s\" -p \"%s\" -n 300 -r \"<|im_end|>\"",
             exe, model, prompt);

    memset(&sa, 0, sizeof sa);
    sa.nLength = sizeof sa;
    sa.bInheritHandle = TRUE;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) return (int)GetLastError();
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);
    nul_handle = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (nul_handle == INVALID_HANDLE_VALUE) {
        int err = (int)GetLastError();
        CloseHandle(read_pipe); CloseHandle(write_pipe);
        return err;
    }
    memset(&si, 0, sizeof si);
    memset(&pi, 0, sizeof pi);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = write_pipe;
    si.hStdError = nul_handle;
    if (!CreateProcessA(exe, command, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                        NULL, workdir, &si, &pi)) {
        int err = (int)GetLastError();
        CloseHandle(read_pipe); CloseHandle(write_pipe); CloseHandle(nul_handle);
        return err;
    }
    CloseHandle(write_pipe);
    CloseHandle(nul_handle);
    for (;;) {
        char chunk[1024];
        DWORD got = 0;
        if (!ReadFile(read_pipe, chunk, sizeof chunk, &got, NULL) || got == 0) break;
        if (used < response_cap - 1) {
            size_t take = got;
            if (take > response_cap - 1 - used) take = response_cap - 1 - used;
            memcpy(response + used, chunk, take);
            used += take;
        }
    }
    response[used] = '\0';
    CloseHandle(read_pipe);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return exit_code == 0 && used > 0 ? 0 : (exit_code == 0 ? 1 : (int)exit_code);
}
#endif

#ifdef _WIN32
static int ai_specialty_index(const char *response) {
    static const char *labels[NSPEC] = {
        "", "General Medicine", "Cardiology", "Neurology",
        "Surgery", "Gynecology", "Pediatrics", "Orthopedics"
    };
    const char *tag = NULL;
    const char *scan = response;
    while ((scan = strstr(scan, "SPECIALTY:")) != NULL) {
        tag = scan;
        scan += strlen("SPECIALTY:");
    }
    if (!tag) return 0;
    tag += strlen("SPECIALTY:");
    while (*tag == ' ' || *tag == '\t') ++tag;
    for (int i = 1; i < NSPEC; ++i) {
        size_t n = strlen(labels[i]);
        size_t j = 0;
        while (j < n && tolower((unsigned char)tag[j]) == tolower((unsigned char)labels[i][j])) ++j;
        if (j == n && (tag[n] == '\0' || tag[n] == '\r' || tag[n] == '\n' || tag[n] == ' ' || tag[n] == '.' || tag[n] == ','))
            return i;
    }
    return 0;
}

static void strip_ai_prompt_echo(char *response, const char *question) {
    char *marker = strstr(response, "User question:");
    if (!marker) return;
    char *echoed_question = strstr(marker, question);
    if (!echoed_question) return;
    echoed_question += strlen(question);
    while (*echoed_question == '\r' || *echoed_question == '\n' || *echoed_question == ' ' || *echoed_question == '\t')
        ++echoed_question;
    memmove(response, echoed_question, strlen(echoed_question) + 1);
}

static void show_ai_doctors(int specialty) {
    int shown = 0;
    if (specialty <= 0 || specialty >= NSPEC) return;
    printf("\n--- VERIFIED HSBD DOCTORS: %s ---\n", SPEC[specialty]);
    for (int i = 0; i < nd; ++i) {
        int hi;
        if (!doc[i].verified || doc[i].spec != specialty) continue;
        hi = find_h(doc[i].hospital_id);
        printf("Doctor: %s | BMDC ID: %s | Fee: Tk %.2f | Hospital: %s\n",
               doc[i].name, doc[i].bmdc[0] ? doc[i].bmdc : "Not listed",
               doc[i].fee, hi >= 0 ? hosp[hi].name : "Hospital not listed");
        ++shown;
    }
    if (!shown) puts("No verified doctor in this specialty is currently listed in the HSBD database.");
}

#endif

void member2_ai_health(void) {
#ifdef _WIN32
    char root[MAX_PATH];
    char qwen_exe[MAX_PATH], qwen_model[MAX_PATH], qwen_work[MAX_PATH];
    int qwen_ok;
    if (!find_project_root(root, sizeof root)) {
        clear_screen();
        puts("Could not locate the HSBD project folder. Keep HSBD_CodeBlocks.cbp beside AI_TinyLlama.");
        pause_screen("\nPress Enter to return...");
        return;
    }
    qwen_ok = locate_ai_model(root, "AI_TinyLlama", qwen_exe, sizeof qwen_exe,
                              qwen_model, sizeof qwen_model, qwen_work, sizeof qwen_work);
    if (!qwen_ok) qwen_ok = locate_ai_model(root, "Qwen", qwen_exe, sizeof qwen_exe,
                                             qwen_model, sizeof qwen_model, qwen_work, sizeof qwen_work);
    for (;;) {
        char question[1500];
        char answer[12000];
        int status;
        clear_screen();
        puts("\n========== AI HEALTH ASSISTANT (QWEN2.5) ==========");
        printf("  Qwen2.5 AI: [%s]\n", qwen_ok ? "Ready" : "Model not found");
        if (!qwen_ok) {
            puts("Place one Qwen2.5 .gguf model inside AI_TinyLlama\\models.");
            puts("Keep llama-cli.exe and all required DLL files inside AI_TinyLlama.");
            puts("  0. Back to Main Menu");
            pause_screen("\nPress Enter to check again...");
            qwen_ok = locate_ai_model(root, "AI_TinyLlama", qwen_exe, sizeof qwen_exe,
                                       qwen_model, sizeof qwen_model, qwen_work, sizeof qwen_work);
            if (!qwen_ok) qwen_ok = locate_ai_model(root, "Qwen", qwen_exe, sizeof qwen_exe,
                                                    qwen_model, sizeof qwen_model, qwen_work, sizeof qwen_work);
            if (!qwen_ok) return;
            continue;
        }
        puts("Ask a health-related question in English. Type 0 to return to Main Menu.");
        read_line("Your question: ", question, sizeof question);
        if (strcmp(question, "0") == 0) return;
        if (!question[0]) {
            puts("Please enter a question.");
            pause_screen("\nPress Enter to try again...");
            continue;
        }
        clear_screen();
        puts("Qwen2.5 is generating an answer. Please wait...\n");
        answer[0] = '\0';
        status = run_ai_process(qwen_exe, qwen_model, qwen_work, question, answer, sizeof answer);
        if (status != 0) {
            printf("AI could not generate a response. Runtime/model error: %d\n", status);
            puts("No fixed or rule-based health answer will be displayed.");
        } else {
            strip_ai_prompt_echo(answer, question);
            puts("=============== AI-GENERATED RESPONSE ===============\n");
            fputs(answer, stdout);
            if (answer[0] && answer[strlen(answer) - 1] != '\n') putchar('\n');
            show_ai_doctors(ai_specialty_index(answer));
            puts("\nSafety note: This is general health information, not a diagnosis or prescription. For emergencies, seek urgent medical care and call Bangladesh 999.");
        }
        pause_screen("\nPress Enter to ask another question...");
    }
#else
    clear_screen();
    puts("Qwen2.5 local inference is available in the Windows Code::Blocks build.");
    pause_screen("\nPress Enter to return...");
#endif
}

void member2_patient(void) { clear_screen(); patient_menu(); }
void member2_doctor(void) { clear_screen(); doctor_menu(); }

