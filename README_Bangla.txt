HOSPITAL SYSTEM BD (HSBD) - GROUP PROJECT
========================================

ONE PROJECT, THREE SEPARATE MEMBER MODULES
------------------------------------------
main.c: Shared data structures, common utilities, database operations and the
        ONE program main().
Member1/member1.c + Member1/member1.h:
        Admin Login, Hospital Login, Blood Donor / Blood Bank.
Member2/member2.c + Member2/member2.h:
        Patient Login, Doctor Login, AI Health Assistant.
Member3/member3.c + Member3/member3.h:
        Emergency Help, Find Best Hospital, Search Blood Bank / Donor.

There is exactly ONE main() function in main.c. The three member modules are
kept in separate folders and compiled as separate source files by Code::Blocks.
Each module includes its own header and ../common.h. Do not #include a .c file.

BUILD / RUN (Code::Blocks / Windows MinGW GCC)
------------------------------------------------
Open HSBD_CodeBlocks.cbp in Code::Blocks, choose Build > Rebuild, then press F9.
Alternative: double-click run.bat, or run:
  gcc -std=c99 -Wall -Wextra -Wpedantic main.c Member1/member1.c Member2/member2.c Member3/member3.c -lm -o HSBD.exe
  HSBD.exe

FRESH DEMO DATA / RESET
-----------------------
On first run this build resets legacy .dat data because the data-version marker
is absent/outdated, then creates fresh sample data. It creates:
  20 hospitals, 20 doctors, 20 blood donors, 20 blood banks, 20 patients.
  Existing records are preserved when compatible; missing demo records are added
  without deleting existing entries. All generated records are labelled as demo.
  12 districts: Dhaka, Gazipur, Narayanganj, Narsingdi, Manikganj,
  Munshiganj, Tangail, Mymensingh, Cumilla, Chattogram, Sylhet, Rajshahi.

DEMO LOGIN DETAILS
------------------
ADMIN (only admin credentials requested):
  Admin ID:       HSBD-ADMIN
  Password:       HSBD@2026

For testing the other login-protected modules:
  Hospital IDs:   1 through 20; Password: Hosp@2026
  Doctor IDs:     HSBD-DOC-001 through HSBD-DOC-020; Password: Doc@2026
  Blood bank IDs: 1 through 20; Password: Bank@2026
  Patient demo accounts: phone 01830000001 through 01830000020; PIN 2468

Patients can also register a new account. Passwords/PINs are stored as MD5
hashes for the course requirement. MD5 is not suitable for production systems.

DATA FILES
----------
The program stores records in .dat files in the current project directory.
The uploaded legacy database had an older hospitals.dat record size and could not
be read safely by this source version. The original uploaded .dat files are kept
unchanged in legacy_data_backup/. The runnable project includes a fresh compatible
sample database. Do not copy legacy_data_backup files over the active .dat files.

AI HEALTH ASSISTANT (AI-ONLY: QWEN2.5)
---------------------------------------
This project contains one local AI model option: Qwen2.5-3B-Instruct GGUF.
The assistant accepts health-related questions in English and generates answers
locally through llama.cpp. It does not use fixed or rule-based health answers.

Place the downloaded Qwen2.5 quantized GGUF file in:
  HSBD_Project/AI_TinyLlama/models/

Use the Q4_K_M file, for example:
  qwen2.5-3b-instruct-q4_k_m.gguf

The folder name AI_TinyLlama is retained so existing project paths remain
unchanged; it now hosts the Qwen2.5 model. The supplied Windows CPU x64
llama.cpp runtime (llama-cli.exe and its DLL dependencies) is included in this
folder. Keep the EXE and all DLL files together in AI_TinyLlama/.
Move the old TinyLlama GGUF out of models so the program detects only Qwen.

The assistant provides general educational information, not a diagnosis or
prescription. It must not prescribe medicines or doses or recommend
prescription-only medicines. For emergencies, seek urgent medical care and
call Bangladesh 999. Verified HSBD doctors may be shown when the model returns
a specialty label. Local model output can be inaccurate; consult a qualified
health professional for medical decisions.

NOTES
-----
All hospitals, clinicians, donors, phone numbers and bed counts are fictional
demo data. Do not use these contacts for real emergencies or clinical care.
Emergency: call Bangladesh's official emergency service (999).

FULL FUNCTION TEST
------------------
To rebuild and run the automated input-driven acceptance tests, open a terminal
in this folder and run:
  python run_full_acceptance_tests.py
The current acceptance suite runs 60 scripted flows, including Back navigation
checks and two district-locality regression tests. Operation results pause on
screen before the relevant submenu is redrawn; returning to the main menu does
not require an extra Enter press.


BUILD / MODULE NOTE (updated):
- main.c contains the only main() function.
- Member1/member1.c, Member2/member2.c and Member3/member3.c are compiled as separate source files.
- common.h contains shared structures, constants, global declarations and shared function declarations.
- Open HSBD_CodeBlocks.cbp in Code::Blocks, then Build > Clean, Build > Rebuild, and press F9.
- Do not add #include of any .c file; include only the matching .h / common.h headers.


AI update: AI Health Guidelines is AI-only and has separate Llama 3 and TinyLlama
model options. The Windows runner captures the model response through a pipe rather
than fixed output/log files, avoiding the earlier fixed-file sharing violation.
No rule-based or free-health-guideline fallback is present.


হাসপাতাল খোঁজার লোকেশন নিয়ম:
- নির্বাচিত জেলার হাসপাতাল দেখাবে।
- নির্বাচিত অবস্থান থেকে ৬০ কিমির মধ্যে থাকা অন্য জেলার হাসপাতালও দেখাবে।
- ৬০ কিমির বাইরে অন্য জেলার হাসপাতাল লোকাল সার্চে দেখাবে না।
- প্রয়োজনীয় ICU/CCU/Oxygen/বিশেষজ্ঞ না থাকলে fallback তালিকায় সেটিকে মিল আছে বলে দেখাবে না; ফোনে availability নিশ্চিত করতে বলা হবে।
- Referral-এ আগে পরের স্তরের উপযুক্ত হাসপাতাল, না পেলে একই জেলা/৬০ কিমির মধ্যে উপযুক্ত Medical College Hospital খোঁজা হবে।

নোট: এই প্রজেক্টের demo database-এ সীমিত কিছু জেলার sample hospital আছে। কোনো জেলায় data না থাকলে সঠিকভাবে “No hospital data found” দেখাবে; অন্য দূরের জেলার হাসপাতালকে স্থানীয় বলে দেখাবে না।

BACK NAVIGATION
---------------
Use 0 at each displayed menu/selection prompt to return to the previous menu.
Nested navigation: emergency district/coordinate Back returns to the location-method
menu, then 0 there returns to emergency-type selection. Hospital-finder district or
coordinate Back returns to the location-method menu, then 0 there returns to
specialization selection. Blood-search district Back returns to blood-group selection.
Donor registration district Back returns to blood-group selection; mobile Back returns
to district selection. Booking slot Back returns to doctor list, then doctor-list Back
returns to specialization selection.
For data fields where 0 is a valid value (for example bed counts or age), 0 keeps
its normal data meaning; those fields are not treated as navigation commands.
Hospital finder and referral selection lists now number Any as option 1 so that
0 can consistently mean Back. The hospital specialization toggle picker uses 0 to
cancel/back and 9 to finish the selection.
