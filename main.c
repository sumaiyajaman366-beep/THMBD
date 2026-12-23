/*
 * Hospital System BD (HSBD) - C terminal prototype
 * SE 133 Software Development Capstone Project (Group 07)
 *
 * Build : gcc -std=c99 -Wall -Wextra -Wpedantic main.c Member1/member1.c Member2/member2.c Member3/member3.c -lm -o HSBD
 * Run   : ./HSBD          (Windows: run.bat)
 *
 * Data is saved in .dat files in the current folder (hospitals.dat,
 * doctors.dat, donors.dat, banks.dat, referrals.dat, appointments.dat,
 * patients.dat, settings.dat). Delete them to reset to the demo data.
 *
 * DEMO LOGINS (fresh project data)
 *   Admin ID/password   : HSBD-ADMIN / HSBD@2026
 *   Hospital ID         : 1..20, password Hosp@2026
 *   Doctor BMDC IDs     : HSBD-DOC-001..HSBD-DOC-020, password Doc@2026
 *   Blood bank ID       : 1..20, password Bank@2026
 *   Demo patient PIN    : 2468 (20 sample accounts; see README)
 * All hospital, doctor, donor and phone data below is SAMPLE DATA only.
 */

#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS   /* Visual Studio: allow fopen/strncpy etc. */
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include "Member1/member1.h"
#include "Member2/member2.h"
#include "Member3/member3.h"
#include "common.h"

/* ------------------------------------------------------------------ */
/*  Constant tables                                                    */
/* ------------------------------------------------------------------ */
const District DIST[NDIST] = {
    {"Dhaka",23.8103,90.4125},{"Gazipur",23.9999,90.4203},
    {"Narayanganj",23.6238,90.5000},{"Narsingdi",23.9322,90.7151},
    {"Manikganj",23.8617,90.0003},{"Munshiganj",23.5422,90.5305},
    {"Tangail",24.2513,89.9167},{"Mymensingh",24.7471,90.4203},
    {"Cumilla",23.4607,91.1809},{"Chattogram",22.3569,91.7832},
    {"Sylhet",24.8949,91.8687},{"Rajshahi",24.3745,88.6042}
};


const char *LEVEL_NAME[4] = {"Upazila Health Complex", "District Hospital",
                                   "Medical College Hospital", "Private Hospital"};
const char *SPEC[NSPEC] = {"Any", "General Medicine", "Cardiology", "Neurology",
                             "Surgery", "Gynecology", "Pediatrics", "Orthopedics"};
const char *FAC[NFAC] = {"Any", "ICU bed", "CCU bed", "General bed", "Oxygen", "Ventilator"};
const char *BG[8] = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
const char *EMG[6] = {"Accident", "Heart problem", "Breathing problem",
                            "Pregnancy complication", "Burn", "Other"};
const int EMG_FAC[6]  = {1, 2, 4, 3, 1, 3};
const int EMG_SPEC[6] = {4, 2, 0, 5, 4, 0};

const Amb AMB[NAMB] = {
    {0,"Demo Ambulance Dhaka-1","01700000101"}, {0,"Demo Ambulance Dhaka-2","01700000102"},
    {1,"Demo Ambulance Gazipur","01700000201"}, {2,"Demo Ambulance Narayanganj","01700000301"},
    {9,"Demo Ambulance Chattogram","01700000401"}, {10,"Demo Ambulance Sylhet","01700000501"},
    {11,"Demo Ambulance Rajshahi","01700000601"}
};



/* ------------------------------------------------------------------ */
/*  Global data                                                        */
/* ------------------------------------------------------------------ */
Settings    cfg;
Hospital    hosp[MAX_H];       int nh;
Doctor      doc[MAX_DOC];      int nd;
Donor       donor[MAX_DONOR];  int ndn;
BloodBank   bank[MAX_BANK];    int nb;
Referral    refs[MAX_REF];     int nr;
Appointment appt[MAX_APPT];    int na;
Patient     pat[MAX_PAT];      int np;
Rank        rk[MAX_H];

/* ------------------------------------------------------------------ */
/*  Small utilities                                                    */
/* ------------------------------------------------------------------ */
/* Clear terminal screen (Windows: cls, Linux/macOS: clear). */
void clear_screen(void) {
#ifdef _WIN32
    (void)system("cls");
#else
    (void)system("clear");
#endif
}

void read_line(const char *prompt, char *buf, size_t n);
void pause_screen(const char *message) {
    char wait[8];
    read_line(message ? message : "\nPress Enter to continue...", wait, sizeof wait);
}

void trim(char *s) {
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = 0;
}

void read_line(const char *prompt, char *buf, size_t n) {
    if (prompt) { printf("%s", prompt); fflush(stdout); }
    if (!fgets(buf, (int)n, stdin)) { puts("\nInput closed. Goodbye."); exit(0); }
    if (!strchr(buf, '\n')) { int c; while ((c = getchar()) != '\n' && c != EOF) {} }
    buf[strcspn(buf, "\r\n")] = 0;
    trim(buf);
}

void read_nonempty(const char *prompt, char *buf, size_t n) {
    for (;;) {
        read_line(prompt, buf, n);
        if (buf[0]) return;
        puts("This field cannot be empty.");
    }
}

int read_int(const char *prompt, int lo, int hi) {
    char b[64];
    for (;;) {
        read_line(prompt, b, sizeof b);
        char *e; long v = strtol(b, &e, 10);
        if (b[0] && *e == 0 && v >= lo && v <= hi) return (int)v;
        printf("Invalid input. Enter a number from %d to %d.\n", lo, hi);
    }
}

double read_double(const char *prompt, double lo, double hi) {
    char b[64];
    for (;;) {
        read_line(prompt, b, sizeof b);
        char *e; double v = strtod(b, &e);
        if (b[0] && *e == 0 && v >= lo && v <= hi) return v;
        printf("Invalid input. Enter a number from %g to %g.\n", lo, hi);
    }
}

int confirm(const char *q) {
    printf("%s\n", q);
    return read_int("1 = Yes, 2 = No : ", 1, 2) == 1;
}

int ci_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

int valid_mobile(const char *s) {
    if (strlen(s) != 11 || s[0] != '0' || s[1] != '1') return 0;
    for (int i = 0; s[i]; i++) if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}

void read_mobile(const char *prompt, char *buf, size_t n) {
    for (;;) {
        read_line(prompt, buf, n);
        if (valid_mobile(buf)) return;
        puts("Mobile number must be 11 digits and start with 01.");
    }
}

const char *fmt_time(time_t t) {
    static char b[32];
    if (t == 0) { strcpy(b, "never"); return b; }
    struct tm *tm = localtime(&t);
    strftime(b, sizeof b, "%Y-%m-%d %H:%M", tm);
    return b;
}

void print_menu(const char **items, int from, int to) {
    for (int i = from; i <= to; i++) printf("  %d. %s\n", i, items[i]);
}

/* ------------------------------------------------------------------ */
/*  Persistence                                                        */
/* ------------------------------------------------------------------ */
void save_file(const char *fn, const void *arr, size_t sz, int n) {
    FILE *f = fopen(fn, "wb");
    if (!f) { printf("Warning: cannot save %s\n", fn); return; }
    fwrite(&n, sizeof n, 1, f);
    if (n > 0) fwrite(arr, sz, (size_t)n, f);
    fclose(f);
}

int load_file(const char *fn, void *arr, size_t sz, int max) {
    FILE *f = fopen(fn, "rb");
    int n = 0;
    if (!f) return -1;
    if (fread(&n, sizeof n, 1, f) != 1 || n < 0 || n > max ||
        (n > 0 && fread(arr, sz, (size_t)n, f) != (size_t)n)) { fclose(f); return -1; }
    fclose(f);
    return n;
}

void save_all(void) {
    save_file("hospitals.dat",    hosp,  sizeof(Hospital),    nh);
    save_file("doctors.dat",      doc,   sizeof(Doctor),      nd);
    save_file("donors.dat",       donor, sizeof(Donor),       ndn);
    save_file("banks.dat",        bank,  sizeof(BloodBank),   nb);
    save_file("referrals.dat",    refs,  sizeof(Referral),    nr);
    save_file("appointments.dat", appt,  sizeof(Appointment), na);
    save_file("patients.dat",     pat,   sizeof(Patient),     np);
    FILE *f = fopen("settings.dat", "wb");
    if (f) { fwrite(&cfg, sizeof cfg, 1, f); fclose(f); }
}

void default_settings(void) {
    memset(&cfg, 0, sizeof cfg);
    md5_hash("HSBD@2026", cfg.admin_pass);
    cfg.w_dist = 40; cfg.w_spec = 25; cfg.w_bed = 25; cfg.w_rate = 10;
    cfg.outdated_hours = 24; cfg.donor_gap_days = 120;
}

void seed_h(const char *name, int level, int d, int mask,
                   int it, int ia, int ct, int ca, int gt, int ga, int ox, int ve) {
    Hospital *h = &hosp[nh];
    memset(h, 0, sizeof *h);
    h->id = nh + 1;
    strncpy(h->name, name, NAMELEN - 1);
    h->level = level; h->district = d;
    h->lat = DIST[d].lat + 0.01 * (nh % 5);
    h->lon = DIST[d].lon + 0.01 * (nh % 3);
    snprintf(h->phone, PHONELEN, "0170000%04d", nh + 1);
    md5_hash("Hosp@2026", h->password);
    h->spec_mask = mask; h->verified = 1;
    h->icu_t = it; h->icu_a = ia; h->ccu_t = ct; h->ccu_a = ca; h->gen_t = gt; h->gen_a = ga;
    h->oxygen = ox; h->vent = ve; h->updated = time(NULL);
    nh++;
}

void seed_d(const char *name, const char *bmdc, int spec, int hid, double fee) {
    Doctor *d = &doc[nd];
    memset(d, 0, sizeof *d);
    d->id = nd + 1;
    strncpy(d->name, name, NAMELEN - 1);
    strncpy(d->bmdc, bmdc, sizeof d->bmdc - 1);
    md5_hash("Doc@2026", d->password);
    d->spec = spec; d->hospital_id = hid; d->fee = fee; d->verified = 1;
    strcpy(d->slot[0], "10:00 AM"); strcpy(d->slot[1], "11:00 AM");
    strcpy(d->slot[2], "05:00 PM"); strcpy(d->slot[3], "06:00 PM");
    nd++;
}

void seed_donor(const char *name, int g, int d, const char *phone, int days_ago) {
    Donor *x = &donor[ndn];
    memset(x, 0, sizeof *x);
    x->id = ndn + 1;
    strncpy(x->name, name, NAMELEN - 1);
    x->group = g; x->district = d;
    strncpy(x->phone, phone, PHONELEN - 1);
    x->last_donation = days_ago > 0 ? time(NULL) - (time_t)days_ago * 86400 : 0;
    x->available = 1;
    ndn++;
}

void seed_bank(const char *name, int d, const char *phone, int base) {
    BloodBank *b = &bank[nb];
    memset(b, 0, sizeof *b);
    b->id = nb + 1;
    strncpy(b->name, name, NAMELEN - 1);
    b->district = d;
    strncpy(b->phone, phone, PHONELEN - 1);
    md5_hash("Bank@2026", b->password);
    for (int i = 0; i < 8; i++) b->units[i] = (i + base) % 5 == 0 ? 0 : (i + base) * 2;
    nb++;
}

static void top_up_demo_data(void) {
    /* Add clearly labelled fictional records without replacing existing records. */
    while (nh < 20 && nh < MAX_H) {
        int k = nh;
        static const int demo_districts[] = {0, 1, 2, 3, 4, 6, 7, 8, 9};
        int district = demo_districts[(k - 10) % (int)(sizeof demo_districts / sizeof demo_districts[0])];
        char name[NAMELEN];
        snprintf(name, sizeof name, "Demo Sample Hospital %02d", k + 1);
        seed_h(name, k % 4, district, 0x7F,
               8 + (k % 8), 2 + (k % 4), 4 + (k % 5), 1 + (k % 3),
               100 + 10 * k, 20 + 2 * k, 1, k % 2);
    }
    while (nd < 20 && nd < MAX_DOC && nh > 0) {
        int k = nd + 1;
        char name[NAMELEN], bmdc[32];
        snprintf(name, sizeof name, "Demo Doctor %02d", k);
        snprintf(bmdc, sizeof bmdc, "HSBD-DOC-%03d", k);
        seed_d(name, bmdc, 1 + (k % (NSPEC - 1)), 1 + ((k - 1) % nh), 400.0 + 25.0 * (k % 10));
    }
    while (ndn < 20 && ndn < MAX_DONOR) {
        int k = ndn + 1;
        char name[NAMELEN], phone[PHONELEN];
        snprintf(name, sizeof name, "Demo Donor %02d", k);
        snprintf(phone, sizeof phone, "0173000%04d", k);
        seed_donor(name, k % 8, (k - 1) % NDIST, phone, (k % 3) ? 180 + k : 0);
    }
    while (nb < 20 && nb < MAX_BANK) {
        int k = nb + 1;
        char name[NAMELEN], phone[PHONELEN];
        snprintf(name, sizeof name, "Demo Sample Blood Bank %02d", k);
        snprintf(phone, sizeof phone, "0174000%04d", k);
        seed_bank(name, (k - 1) % NDIST, phone, k % 7);
    }
    while (np < 20 && np < MAX_PAT) {
        int candidate = 1;
        char phone[PHONELEN];
        do {
            snprintf(phone, sizeof phone, "0183000%04d", candidate++);
            int duplicate = 0;
            for (int i = 0; i < np; i++) if (strcmp(pat[i].phone, phone) == 0) duplicate = 1;
            if (!duplicate) break;
        } while (candidate < 10000);
        if (candidate >= 10000) break;
        memset(&pat[np], 0, sizeof pat[np]);
        strncpy(pat[np].phone, phone, sizeof pat[np].phone - 1);
        snprintf(pat[np].name, sizeof pat[np].name, "Demo Patient %02d", np + 1);
        md5_hash("2468", pat[np].pin);
        np++;
    }
}

void seed_data(void) {
    /* 10 hospitals across 12 supported districts */
    seed_h("Dhaka Medical College Hospital",2,0,0x7F,40,12,20,6,1200,150,1,1);
    seed_h("Sir Salimullah Medical College Hospital",2,0,0x7F,30,8,12,3,900,80,1,1);
    seed_h("Savar Upazila Health Complex",0,4,0x01,0,0,0,0,50,10,1,0);
    seed_h("Gazipur District Hospital",1,1,0x39,6,2,2,0,250,40,1,0);
    seed_h("Narayanganj District Hospital",1,2,0x39,4,1,2,1,200,30,1,0);
    seed_h("Narsingdi General Hospital",1,3,0x19,3,1,0,0,180,25,1,0);
    seed_h("Tangail Medical Centre",3,6,0x7F,12,4,6,2,300,45,1,1);
    seed_h("Mymensingh Medical College Hospital",2,7,0x7F,24,5,10,2,800,60,1,1);
    seed_h("Cumilla Medical College Hospital",2,8,0x7F,20,4,8,2,650,55,1,1);
    seed_h("Chattogram Medical College Hospital",2,9,0x7F,30,8,16,4,1000,120,1,1);

    /* 10 doctors. Demo password for all: Doc@2026 */
    seed_d("Dr. Esfar Jamil Joy","HSBD-DOC-001",2,1,800);
    seed_d("Dr. Sumaiya Akter","HSBD-DOC-002",6,4,500);
    seed_d("Dr. Sami Mahmud","HSBD-DOC-003",1,1,500);
    seed_d("Dr. Ayesha Rahman","HSBD-DOC-004",3,2,700);
    seed_d("Dr. Tanvir Hasan","HSBD-DOC-005",4,7,650);
    seed_d("Dr. Nusrat Jahan","HSBD-DOC-006",5,1,600);
    seed_d("Dr. Mahmudul Islam","HSBD-DOC-007",7,8,550);
    seed_d("Dr. Farhana Akter","HSBD-DOC-008",2,10,750);
    seed_d("Dr. Rashed Karim","HSBD-DOC-009",1,3,450);
    seed_d("Dr. Sadia Sultana","HSBD-DOC-010",6,9,600);

    /* 15 sample donors */
    seed_donor("Karim Uddin",6,0,"01710001001",200);
    seed_donor("Nasrin Akter",0,1,"01710001002",0);
    seed_donor("Rafi Ahmed",6,2,"01710001003",180);
    seed_donor("Sumi Rahman",2,9,"01710001004",0);
    seed_donor("Hasan Mahmud",4,3,"01710001005",240);
    seed_donor("Mitu Saha",1,4,"01710001006",0);
    seed_donor("Fahim Khan",7,5,"01710001007",190);
    seed_donor("Tania Islam",3,6,"01710001008",0);
    seed_donor("Nayeem Hossain",6,7,"01710001009",210);
    seed_donor("Jannat Ara",0,8,"01710001010",0);
    seed_donor("Sabbir Alam",2,9,"01710001011",160);
    seed_donor("Morsheda Begum",5,10,"01710001012",0);
    seed_donor("Imran Hossain",7,11,"01710001013",200);
    seed_donor("Lamia Chowdhury",4,0,"01710001014",0);
    seed_donor("Arif Hossain",1,1,"01710001015",150);

    /* 10 blood banks. Demo password for all: Bank@2026 */
    seed_bank("HSBD Blood Bank Dhaka-1",0,"01720002001",1);
    seed_bank("HSBD Blood Bank Dhaka-2",0,"01720002002",2);
    seed_bank("Gazipur Blood Centre",1,"01720002003",3);
    seed_bank("Narayanganj Blood Bank",2,"01720002004",4);
    seed_bank("Narsingdi Blood Centre",3,"01720002005",5);
    seed_bank("Manikganj Blood Bank",4,"01720002006",6);
    seed_bank("Tangail Blood Centre",6,"01720002007",7);
    seed_bank("Mymensingh Blood Bank",7,"01720002008",1);
    seed_bank("Cumilla Blood Centre",8,"01720002009",2);
    seed_bank("Chattogram Blood Bank",9,"01720002010",3);

    /* 10 demo patients. PIN for all: 2468 */
    static const char *pn[] = {"Aminul Islam","Raisa Akter","Sakib Hasan","Nabila Rahman","Fahad Karim","Mim Sultana","Rakib Hossain","Tanjila Noor","Shuvo Ahmed","Sadia Islam"};
    for (int i=0;i<10;i++) {
        memset(&pat[np],0,sizeof(Patient));
        snprintf(pat[np].phone,sizeof pat[np].phone,"0183000%04d",i+1);
        strncpy(pat[np].name,pn[i],NAMELEN-1);
        md5_hash("2468",pat[np].pin);
        np++;
    }
}

void load_all(void) {
    int n;
    FILE *f;
    int version = 0;
    f = fopen("hsbd_data_version.dat", "r");
    if (f) { (void)fscanf(f, "%d", &version); fclose(f); }
    if (version != 2) {
        remove("hospitals.dat"); remove("doctors.dat"); remove("donors.dat");
        remove("banks.dat"); remove("referrals.dat"); remove("appointments.dat");
        remove("patients.dat"); remove("settings.dat");
        nh=nd=ndn=nb=nr=na=np=0;
        default_settings(); seed_data(); top_up_demo_data(); save_all();
        f=fopen("hsbd_data_version.dat","w");
        if(f){ fputs("2\n",f); fclose(f); }
        return;
    }
    default_settings();

    n = load_file("hospitals.dat", hosp, sizeof(Hospital), MAX_H);
    if (n < 0) {
        /* First run (or a missing hospital database): restore the complete demo set. */
        seed_data();
        top_up_demo_data();
        save_all();
        return;
    }
    nh = n;

    /* Recover an individually missing/corrupt data file without losing other records. */
    n = load_file("doctors.dat", doc, sizeof(Doctor), MAX_DOC);
    if (n >= 0) nd = n;
    else { nd = 0; seed_d("Dr. Esfar Jamil Joy", "HSBD-DOC-001", 2, 1, 800.0);
           seed_d("Dr. Sumaiya Akter", "HSBD-DOC-002", 6, 4, 500.0);
           seed_d("Dr. Sami Mahmud", "HSBD-DOC-003", 1, 1, 500.0); }

    n = load_file("donors.dat", donor, sizeof(Donor), MAX_DONOR);
    if (n >= 0) ndn = n;
    else { ndn = 0; seed_donor("Karim Uddin", 6, 0, "01710001001", 200);
           seed_donor("Nasrin Akter", 0, 1, "01710001002", 0);
           seed_donor("Rafi Ahmed", 6, 2, "01710001003", 180);
           seed_donor("Sumi Rahman", 2, 9, "01710001004", 0); }

    n = load_file("banks.dat", bank, sizeof(BloodBank), MAX_BANK);
    if (n >= 0) nb = n;
    else { nb = 0; seed_bank("HSBD Blood Bank Dhaka-1", 0, "01720002001", 1);
           seed_bank("HSBD Blood Bank Chattogram", 9, "01720002002", 2); }

    n = load_file("referrals.dat", refs, sizeof(Referral), MAX_REF);
    nr = n >= 0 ? n : 0;
    n = load_file("appointments.dat", appt, sizeof(Appointment), MAX_APPT);
    na = n >= 0 ? n : 0;
    n = load_file("patients.dat", pat, sizeof(Patient), MAX_PAT);
    np = n >= 0 ? n : 0;

    f = fopen("settings.dat", "rb");
    if (f) {
        if (fread(&cfg, sizeof cfg, 1, f) != 1) default_settings();
        fclose(f);
    }
    top_up_demo_data();
    save_all();
}

/* ------------------------------------------------------------------ */
/*  Geography and hospital helpers                                     */
/* ------------------------------------------------------------------ */
double dist_km(double la1, double lo1, double la2, double lo2) {
    const double R = 6371.0, rad = 3.14159265358979323846 / 180.0;
    double dla = (la2 - la1) * rad, dlo = (lo2 - lo1) * rad;
    double a = sin(dla / 2) * sin(dla / 2) +
               cos(la1 * rad) * cos(la2 * rad) * sin(dlo / 2) * sin(dlo / 2);
    return 2 * R * asin(sqrt(a));
}

int pick_district(const char *title) {
    clear_screen();
    printf("\n%s\n", title);
    for (int i = 0; i < NDIST; i++) {
        printf("%2d. %-13s", i + 1, DIST[i].name);
        if (i % 3 == 2 || i == NDIST - 1) printf("\n");
    }
    puts(" 0. Back");
    return read_int("Choose district number: ", 0, NDIST) - 1;
}

int nearest_district(double lat, double lon) {
    int best = 0; double bd = 1e18;
    for (int i = 0; i < NDIST; i++) {
        double d = dist_km(lat, lon, DIST[i].lat, DIST[i].lon);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

int get_location(double *lat, double *lon, int *d) {
    clear_screen();
    puts("\nYour location:\n  1. Choose district\n  2. Enter coordinates\n  0. Back");
    int choice = read_int("Choice: ", 0, 2);
    if (choice == 0) return 0;
    if (choice == 1) {
        *d = pick_district("Select your district:");
        if (*d < 0) return 2; /* Back one level to location method selection. */
        *lat = DIST[*d].lat; *lon = DIST[*d].lon;
    } else {
        char input[64], *end;
        for (;;) {
            read_line("Latitude (0 = Back): ", input, sizeof input);
            if (strcmp(input, "0") == 0) return 2; /* Back to location method selection. */
            *lat = strtod(input, &end);
            if (input[0] && *end == '\0' && *lat >= -90 && *lat <= 90) break;
            puts("Enter a valid latitude from -90 to 90, or 0 to go back.");
        }
        for (;;) {
            read_line("Longitude (0 = Back): ", input, sizeof input);
            if (strcmp(input, "0") == 0) return 2; /* Back to location method selection. */
            *lon = strtod(input, &end);
            if (input[0] && *end == '\0' && *lon >= -180 && *lon <= 180) break;
            puts("Enter a valid longitude from -180 to 180, or 0 to go back.");
        }
        *d = nearest_district(*lat, *lon);
    }
    return 1;
}

int find_h(int id) { for (int i = 0; i < nh; i++) if (hosp[i].id == id) return i; return -1; }
int find_doc(int id) { for (int i = 0; i < nd; i++) if (doc[i].id == id) return i; return -1; }

int is_outdated(const Hospital *h) {
    return difftime(time(NULL), h->updated) > cfg.outdated_hours * 3600.0;
}

int hospital_has(const Hospital *h, int fac, int spec) {
    int ok = 1;
    switch (fac) {
        case 1: ok = h->icu_a > 0; break;
        case 2: ok = h->ccu_a > 0; break;
        case 3: ok = h->gen_a > 0; break;
        case 4: ok = h->oxygen;    break;
        case 5: ok = h->vent;      break;
        default: break;
    }
    if (ok && spec > 0) {
        if (spec >= NSPEC) return 0;
        ok = (h->spec_mask & (1u << (spec - 1))) != 0;
    }
    return ok;
}

double hospital_score(const Hospital *h, double dkm, int fac, int spec) {
    double s_dist = 1.0 - dkm / 300.0; if (s_dist < 0) s_dist = 0;
    double s_spec = (spec <= 0 || spec >= NSPEC ||
                     (h->spec_mask & (1u << (spec - 1)))) ? 1.0 : 0.0;
    double s_bed;
    if (fac == 4) s_bed = h->oxygen ? 1.0 : 0.0;
    else if (fac == 5) s_bed = h->vent ? 1.0 : 0.0;
    else {
        int a = fac == 1 ? h->icu_a : fac == 2 ? h->ccu_a : fac == 3 ? h->gen_a
                                   : h->icu_a + h->ccu_a + h->gen_a;
        s_bed = a >= 10 ? 1.0 : a / 10.0;
    }
    double rate = h->rating_n ? h->rating_sum / h->rating_n / 5.0 : 0.6;
    double ws = cfg.w_dist + cfg.w_spec + cfg.w_bed + cfg.w_rate;
    if (ws <= 0) ws = 1;
    return 100.0 * (cfg.w_dist * s_dist + cfg.w_spec * s_spec + cfg.w_bed * s_bed + cfg.w_rate * rate) / ws;
}

int cmp_score(const void *a, const void *b) {
    const Rank *x = a, *y = b;
    return (y->score > x->score) - (y->score < x->score);
}
int cmp_dist(const void *a, const void *b) {
    const Rank *x = a, *y = b;
    return (x->dist > y->dist) - (x->dist < y->dist);
}

int rank_hospitals(double lat, double lon, int fac, int spec, int strict, int by_score) {
    int n = 0;
    for (int i = 0; i < nh; i++) {
        if (!hosp[i].verified) continue;
        if (strict && !hospital_has(&hosp[i], fac, spec)) continue;
        rk[n].idx = i;
        rk[n].dist = dist_km(lat, lon, hosp[i].lat, hosp[i].lon);
        rk[n].score = hospital_score(&hosp[i], rk[n].dist, fac, spec);
        n++;
    }
    qsort(rk, (size_t)n, sizeof(Rank), by_score ? cmp_score : cmp_dist);
    return n;
}

/* Never return hospitals from far-away districts in a local search. */
int rank_hospitals_near(double lat, double lon, int district, int fac, int spec, int strict, int by_score) {
    int n = 0;
    for (int i = 0; i < nh && n < MAX_H; i++) {
        double distance;
        if (!hosp[i].verified) continue;
        distance = dist_km(lat, lon, hosp[i].lat, hosp[i].lon);
        if (hosp[i].district != district && distance > HSBD_NEARBY_RADIUS_KM) continue;
        if (strict && !hospital_has(&hosp[i], fac, spec)) continue;
        rk[n].idx = i;
        rk[n].dist = distance;
        rk[n].score = hospital_score(&hosp[i], distance, fac, spec);
        n++;
    }
    qsort(rk, (size_t)n, sizeof(Rank), by_score ? cmp_score : cmp_dist);
    return n;
}

void print_hospital(int pos, const Hospital *h, double dkm, double score, int show_score) {
    printf("\n%d. %s  (%s, %s)\n", pos, h->name, LEVEL_NAME[h->level], DIST[h->district].name);
    printf("   Distance: %.1f km", dkm);
    if (show_score) printf(" | Score: %.1f", score);
    if (h->rating_n) printf(" | Rating: %.1f/5 (%d)", h->rating_sum / h->rating_n, h->rating_n);
    printf("\n   ICU %d/%d  CCU %d/%d  General %d/%d  Oxygen: %s  Ventilator: %s\n",
           h->icu_a, h->icu_t, h->ccu_a, h->ccu_t, h->gen_a, h->gen_t,
           h->oxygen ? "Yes" : "No", h->vent ? "Yes" : "No");
    printf("   Phone: %s | Updated: %s%s\n", h->phone, fmt_time(h->updated),
           is_outdated(h) ? "  [DATA MAY BE OUTDATED - please call before going]" : "");
}

void print_specs(const Hospital *h) {
    printf("   Specializations:");
    for (int i = 1; i < NSPEC; i++) if (h->spec_mask & (1 << (i - 1))) printf(" %s;", SPEC[i]);
    printf("\n");
}

void show_ranked(int n, int top, int show_score) {
    if (n > top) n = top;
    for (int i = 0; i < n; i++) print_hospital(i + 1, &hosp[rk[i].idx], rk[i].dist, rk[i].score, show_score);
}

void show_hotlines(void) {
    puts("\n+--------------------------------------------------+");
    puts("|  NATIONAL EMERGENCY HOTLINES:  999   and   16263 |");
    puts("+--------------------------------------------------+");
}

void show_ambulance(int d) {
    int c = 0;
    printf("\nAmbulance contacts (%s):\n", DIST[d].name);
    for (int i = 0; i < NAMB; i++)
        if (AMB[i].district == d) { printf("  - %s : %s\n", AMB[i].name, AMB[i].phone); c++; }
    if (!c) puts("  No ambulance number stored for this district. Please call 999 or 16263.");
}

/* ------------------------------------------------------------------ */
/*  UC-02 Request Emergency Help / UC-03 Find Best Hospital            */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*  AI Health Assistant is provided by Member 2.                      */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*  UC-04 Search Blood Bank / Donor                                    */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*  UC-07 Refer Patient to Higher-Level Hospital                       */
/* ------------------------------------------------------------------ */
void refer_patient(int from) {
    Hospital *fh = &hosp[from];
    char pname[NAMELEN], reason[100];
    clear_screen();
    puts("\n=== REFER PATIENT ===");
    read_line("Patient name or ID (0 = Back): ", pname, sizeof pname);
    if (strcmp(pname, "0") == 0 || !pname[0]) return;
    int age = read_int("Patient age (0-120): ", 0, 120);

    for (;;) {
        clear_screen();
        puts("\nRequired facility (0 = Back):");
        for (int i = 0; i < NFAC; i++) printf("  %d. %s\n", i + 1, FAC[i]);
        int fc = read_int("Choose: ", 0, NFAC);
        if (fc == 0) return;
        int fac = fc - 1;

        for (;;) {
            clear_screen();
            puts("Required specialization (0 = Back to facility selection):");
            for (int i = 0; i < NSPEC; i++) printf("  %d. %s\n", i + 1, SPEC[i]);
            int sc = read_int("Choose: ", 0, NSPEC);
            if (sc == 0) break;
            int spec = sc - 1;
            if (fac == 0 && spec == 0) {
                puts("Please select at least one facility or specialization.");
                pause_screen("\nPress Enter to return to specialization selection...");
                continue;
            }
            if (hospital_has(fh, fac, spec)) {
                puts("Current hospital already has the required facility. No referral needed.");
                pause_screen("\nPress Enter to return to specialization selection...");
                continue;
            }
            read_line("Reason for referral (0 = Back): ", reason, sizeof reason);
            if (strcmp(reason, "0") == 0) continue;
            if (!reason[0]) { puts("Please enter a reason."); continue; }

            int target = fh->level >= 2 ? 2 : fh->level + 1;
            int n = 0;
            for (int i = 0; i < nh && n < MAX_H; i++) {
                Hospital *h = &hosp[i];
                double distance;
                if (!h->verified || i == from || h->level != target || !hospital_has(h, fac, spec)) continue;
                distance = dist_km(fh->lat, fh->lon, h->lat, h->lon);
                if (h->district != fh->district && distance > HSBD_NEARBY_RADIUS_KM) continue;
                rk[n].idx = i; rk[n].dist = distance; rk[n].score = 0; n++;
            }
            if (n == 0) {
                for (int i = 0; i < nh && n < MAX_H; i++) {
                    Hospital *h = &hosp[i];
                    double distance;
                    if (!h->verified || i == from || h->level != 2 || !hospital_has(h, fac, spec)) continue;
                    distance = dist_km(fh->lat, fh->lon, h->lat, h->lon);
                    if (h->district != fh->district && distance > HSBD_NEARBY_RADIUS_KM) continue;
                    rk[n].idx = i; rk[n].dist = distance; rk[n].score = 0; n++;
                }
            }
            if (n == 0) {
                puts("\nNo suitable referral hospital found in this district or within 60 km.");
                puts("No distant hospital will be shown as a local recommendation.");
                show_hotlines();
                pause_screen("\nPress Enter to return to specialization selection...");
                continue;
            }
            qsort(rk, (size_t)n, sizeof(Rank), cmp_dist);
            show_ranked(n, 5, 0);
            int c = read_int("\nSelect destination hospital number (0 = Back to specialization): ", 0, n > 5 ? 5 : n);
            if (c == 0) continue;
            if (nr >= MAX_REF) { puts("Referral storage is full."); return; }

            Referral *r = &refs[nr];
            memset(r, 0, sizeof *r);
            for (int i = 0; i < nr; i++) if (refs[i].no > r->no) r->no = refs[i].no;
            r->no++;
            strncpy(r->patient, pname, NAMELEN - 1);
            r->age = age; r->from_h = fh->id; r->to_h = hosp[rk[c - 1].idx].id;
            r->fac = fac; r->spec = spec;
            strncpy(r->reason, reason, sizeof r->reason - 1);
            r->date = time(NULL);
            nr++;
            save_all();

            Hospital *th = &hosp[rk[c - 1].idx];
            puts("\n========== REFERRAL SLIP ==========");
            printf("Referral no : R-%04d\nDate / time : %s\n", r->no, fmt_time(r->date));
            printf("Patient     : %s (age %d)\nFrom        : %s\n", r->patient, r->age, fh->name);
            printf("To          : %s (%s)\n", th->name, th->phone);
            printf("Required    : %s%s%s\nReason      : %s\n", FAC[fac], spec ? " + " : "", spec ? SPEC[spec] : "", r->reason);
            puts("===================================");
            printf("Notice sent to receiving hospital: %s\n", th->name);
            return;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  UC-05 / UC-06 Online consultation                                  */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*  Main                                                               */
/* ------------------------------------------------------------------ */
/* Member 1 module entry points. */
/* Public bridges: implementations stay in their assigned member files. */
int main(void) {
    load_all();
    puts("==============================================");
    puts("   HOSPITAL SYSTEM BD (HSBD)");
    puts("   AI health guidelines and emergency care");
    puts("   hospital finder for Bangladesh");
    puts("==============================================");
    puts("Emergency hotlines: 999 / 16263");
    for (;;) {
        clear_screen();
        puts("\n========== MAIN MENU ==========");
        puts("  1. AI Health Guidelines (Llama 3 / TinyLlama)");
        puts("  2. Emergency Help");
        puts("  3. Find Best Hospital & Check ICU");
        puts("  4. Search Blood Bank / Donor");
        puts("  5. Patient Log In");
        puts("  6. Hospital Log In");
        puts("  7. Doctor Log In");
        puts("  8. Blood Donor / Blood Bank");
        puts("  9. Admin Login");
        puts("  0. Exit");
        int choice = read_int("Choice: ", 0, 9);
        switch (choice) {
            case 1: member2_ai_health(); break;
            case 2: member3_emergency(); break;
            case 3: member3_hospital_search(); break;
            case 4: member3_blood_search(); break;
            case 5: member2_patient(); break;
            case 6: member1_hospital(); break;
            case 7: member2_doctor(); break;
            case 8: member1_blood_bank(); break;
            case 9: member1_admin(); break;
            case 0: save_all(); puts("Thank you! Stay healthy."); return 0;
        }
    }
}
