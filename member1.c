/* MEMBER 1 MODULE: Admin, Hospital Staff, Blood Donor / Blood Bank */
#include "member1.h"
#include "../common.h"
#include "../Member3/member3.h"
/* Feature implementation assigned to this project member. */
static void update_beds(Hospital *h) {
    clear_screen();
    printf("\n--- %s ---\nICU %d/%d  CCU %d/%d  General %d/%d  Oxygen: %s  Ventilator: %s\nLast update: %s\n",
           h->name, h->icu_a, h->icu_t, h->ccu_a, h->ccu_t, h->gen_a, h->gen_t,
           h->oxygen ? "Yes" : "No", h->vent ? "Yes" : "No", fmt_time(h->updated));
    if (is_outdated(h)) puts("REMINDER: your data is older than the allowed time. Please update now.");
    puts("(Available beds can never be more than total beds.)");
    int it = read_int("Total ICU beds: ", 0, 9999);       int ia = read_int("Available ICU beds: ", 0, it);
    int ct = read_int("Total CCU beds: ", 0, 9999);       int ca = read_int("Available CCU beds: ", 0, ct);
    int gt = read_int("Total general beds: ", 0, 99999);  int ga = read_int("Available general beds: ", 0, gt);
    int ox = read_int("Oxygen available? (1 = Yes, 0 = No): ", 0, 1);
    int ve = read_int("Ventilator available? (1 = Yes, 0 = No): ", 0, 1);
    h->icu_t = it; h->icu_a = ia; h->ccu_t = ct; h->ccu_a = ca; h->gen_t = gt; h->gen_a = ga;
    h->oxygen = ox; h->vent = ve; h->updated = time(NULL);
    save_all();
    printf("Update saved at %s.\n", fmt_time(h->updated));
}

static void staff_menu(void) {
    clear_screen();
    int hi = -1;
    for (int t = 1; t <= 3 && hi < 0; t++) {
        int id = read_int("Hospital ID (0 = Back): ", 0, 999999);
        if (id == 0) return;
        char pw[PASSLEN]; read_line("Password (0 = Back): ", pw, sizeof pw);
        if (strcmp(pw, "0") == 0) return;
        int i = find_h(id);
        if (i >= 0 && md5_verify(hosp[i].password, pw)) hi = i;
        else printf("Wrong hospital ID or password (attempt %d of 3).\n", t);
    }
    if (hi < 0) { puts("Account locked after 3 wrong attempts. Access denied."); return; }
    Hospital *h = &hosp[hi];
    if (is_outdated(h)) puts("\nREMINDER: bed data is outdated. Please choose 'Update beds'.");
    for (;;) {
        clear_screen();
        printf("\n=== HOSPITAL STAFF: %s ===\n  1. Update beds & services\n  2. Refer patient\n  3. Show hospital information\n  0. Logout\n", h->name);
        int c = read_int("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1) update_beds(h);
        else if (c == 2) refer_patient(hi);
        else { print_hospital(1, h, 0, 0, 0); print_specs(h); printf("   Verified: %s\n", h->verified ? "Yes" : "No"); }
        pause_screen("\nPress Enter to return to Hospital Staff Menu...");
    }
}

/* ------------------------------------------------------------------ */
/*  UC-09 Blood donor / blood bank                                     */
/* ------------------------------------------------------------------ */
static void donor_menu(void) {
    clear_screen();
    for (;;) {
        clear_screen();
        puts("\n=== BLOOD DONOR / BLOOD BANK ===\n  1. Register as donor\n  2. Update my donation / availability\n  3. Blood bank: update stock\n  0. Back");
        int c = read_int("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            clear_screen();
            if (ndn >= MAX_DONOR) { puts("Donor storage is full."); pause_screen("\nPress Enter to return to Donor Menu..."); continue; }
            Donor candidate;
            memset(&candidate, 0, sizeof candidate);
            read_line("Name (0 = Back): ", candidate.name, sizeof candidate.name);
            if (strcmp(candidate.name, "0") == 0 || !candidate.name[0]) continue;
            int registered = 0;
            for (;;) {
                candidate.group = pick_bg();
                if (candidate.group < 0) break; /* Back to Donor Menu. */
                for (;;) {
                    candidate.district = pick_district("Your district:");
                    if (candidate.district < 0) break; /* Back to blood-group selection. */
                    for (;;) {
                        read_line("Mobile number (0 = Back): ", candidate.phone, sizeof candidate.phone);
                        if (strcmp(candidate.phone, "0") == 0) break; /* Back to district selection. */
                        if (!valid_mobile(candidate.phone)) { puts("Mobile number must be 11 digits and start with 01."); continue; }
                        int dup = 0;
                        for (int i = 0; i < ndn; i++) if (strcmp(donor[i].phone, candidate.phone) == 0) dup = 1;
                        if (dup) {
                            puts("This number is already registered.");
                            pause_screen("\nPress Enter to return to Donor Menu...");
                            registered = 1;
                            break;
                        }
                        int days = read_int("Days since last donation (-1 = never, 0 = Back): ", -1, 36500);
                        if (days == 0) continue; /* Back to mobile-number entry. */
                        candidate.last_donation = days > 0 ? time(NULL) - (time_t)days * 86400 : 0;
                        candidate.available = 1;
                        int mx = 0; for (int i = 0; i < ndn; i++) if (donor[i].id > mx) mx = donor[i].id;
                        candidate.id = mx + 1;
                        donor[ndn++] = candidate;
                        save_all();
                        puts("Thank you! You are registered as a blood donor.");
                        registered = 1;
                        break;
                    }
                    if (registered) break;
                }
                if (registered) break;
            }
        } else if (c == 2) {
            clear_screen();
            char ph[PHONELEN]; read_line("Your registered mobile number (0 = Back): ", ph, sizeof ph);
            if (strcmp(ph, "0") == 0) continue;
            int di = -1; for (int i = 0; i < ndn; i++) if (strcmp(donor[i].phone, ph) == 0) di = i;
            if (di < 0) { puts("Donor not found."); pause_screen("\nPress Enter to return to Donor Menu..."); continue; }
            printf("%s | %s | last donation: %s | status: %s\n", donor[di].name, BG[donor[di].group],
                   fmt_time(donor[di].last_donation), donor[di].available ? "Available" : "Not available");
            puts("  1. I donated blood today\n  2. Change availability (on/off)\n  0. Back");
            int a = read_int("Choice: ", 0, 2);
            if (a == 1) { donor[di].last_donation = time(NULL); save_all(); puts("Saved. You are hidden from search until the gap has passed."); }
            else if (a == 2) { donor[di].available = !donor[di].available; save_all(); puts(donor[di].available ? "You are now Available." : "You are now Not available."); }
        } else {
            clear_screen();
            int id = read_int("Blood bank ID (0 = Back): ", 0, 999999);
            if (id == 0) continue;
            char pw[PASSLEN]; read_line("Password (0 = Back): ", pw, sizeof pw);
            if (strcmp(pw, "0") == 0) continue;
            int bi = -1; for (int i = 0; i < nb; i++) if (bank[i].id == id && md5_verify(bank[i].password, pw)) bi = i;
            if (bi < 0) { puts("Wrong blood bank ID or password."); continue; }
            printf("\n%s - stock:", bank[bi].name);
            for (int i = 0; i < 8; i++) printf(" %s=%d", BG[i], bank[bi].units[i]);
            printf("\n");
            int g = pick_bg();
            if (g < 0) continue;
            int units = read_int("New number of units (-1 = set to zero, 0 = Back): ", -1, 99999);
            if (units == 0) continue;
            bank[bi].units[g] = units < 0 ? 0 : units;
            save_all(); puts("Stock updated.");
        }
        pause_screen("\nPress Enter to return to Donor / Blood Bank Menu...");
    }
}

/* ------------------------------------------------------------------ */
/*  UC-10 / UC-11 Admin                                                */
/* ------------------------------------------------------------------ */
static int next_id_h(void) { int m = 0; for (int i = 0; i < nh; i++) if (hosp[i].id > m) m = hosp[i].id; return m + 1; }
static int next_id_d(void) { int m = 0; for (int i = 0; i < nd; i++) if (doc[i].id  > m) m = doc[i].id;  return m + 1; }

static int select_specs(int *mask) {
    int pending = *mask;
    for (;;) {
        clear_screen();
        printf("Current specializations:");
        for (int i = 1; i < NSPEC; i++) if (pending & (1 << (i - 1))) printf(" %s;", SPEC[i]);
        printf("\n");
        print_menu(SPEC, 1, NSPEC - 1);
        puts("  0. Back / Cancel");
        puts("  9. Done");
        int c = read_int("Toggle specialization: ", 0, 9);
        if (c == 0) return 0;
        if (c == 9) { *mask = pending; return 1; }
        if (c <= NSPEC - 1) pending ^= 1 << (c - 1);
        else puts("Choose a listed specialization, 9 to finish, or 0 to go back.");
    }
}

static void admin_add_hospital(void) {
    clear_screen();
    if (nh >= MAX_H) { puts("Hospital storage is full."); return; }
    Hospital h; memset(&h, 0, sizeof h);
    read_line("Hospital name (0 = Back): ", h.name, sizeof h.name);
    if (strcmp(h.name, "0") == 0 || !h.name[0]) return;
    puts("Level:");
    for (int i = 0; i < 4; i++) printf("  %d. %s\n", i + 1, LEVEL_NAME[i]);
    int level_choice = read_int("Choose (0 = Back): ", 0, 4);
    if (level_choice == 0) return;
    h.level = level_choice - 1;
    h.district = pick_district("District:");
    if (h.district < 0) return;
    for (int i = 0; i < nh; i++)
        if (ci_eq(hosp[i].name, h.name) && hosp[i].district == h.district) { puts("Duplicate hospital. Not saved."); return; }
    puts("Coordinates:\n  1. Use district centre\n  2. Enter latitude / longitude");
    int coordinate_choice = read_int("Choice (0 = Back): ", 0, 2);
    if (coordinate_choice == 0) return;
    if (coordinate_choice == 1) { h.lat = DIST[h.district].lat; h.lon = DIST[h.district].lon; }
    else { h.lat = read_double("Latitude: ", -90, 90); h.lon = read_double("Longitude: ", -180, 180); }
    read_line("Contact phone (0 = Back): ", h.phone, sizeof h.phone);
    if (strcmp(h.phone, "0") == 0 || !h.phone[0]) return;
    char rawpass[PASSLEN]; read_line("Staff login password (0 = Back): ", rawpass, sizeof rawpass);
    if (strcmp(rawpass, "0") == 0 || !rawpass[0]) return;
    md5_hash(rawpass, h.password);
    if (!select_specs(&h.spec_mask)) return;
    h.updated = time(NULL);
    h.verified = confirm("Verify this hospital now?");
    h.id = next_id_h();
    hosp[nh++] = h;
    save_all();
    printf("Hospital saved with ID %d (%s).\n", h.id, h.verified ? "verified" : "UNVERIFIED - hidden from users");
}

static void admin_edit_hospital(void) {
    clear_screen();
    int id = read_int("Hospital ID to edit (0 = Back): ", 0, 999999);
    if (id == 0) return;
    int i = find_h(id);
    if (i < 0) { puts("Hospital not found."); return; }
    char b[PHONELEN];
    printf("%s | phone %s\n", hosp[i].name, hosp[i].phone);
    read_line("New phone (Enter = keep, 0 = Back): ", b, sizeof b);
    if (strcmp(b, "0") == 0) return;
    if (b[0]) strcpy(hosp[i].phone, b);
    if (confirm("Change specializations?")) {
        int old_mask = hosp[i].spec_mask;
        if (!select_specs(&hosp[i].spec_mask)) { hosp[i].spec_mask = old_mask; return; }
    }
    save_all(); puts("Hospital updated.");
}

static void admin_delete_hospital(void) {
    clear_screen();
    int id = read_int("Hospital ID to delete (0 = Back): ", 0, 999999);
    if (id == 0) return;
    int i = find_h(id);
    if (i < 0) { puts("Hospital not found."); return; }
    for (int k = 0; k < nd; k++) if (doc[k].hospital_id == id) { puts("Blocked: doctors are linked to this hospital. Remove them first."); return; }
    int rc = 0; for (int k = 0; k < nr; k++) if (refs[k].from_h == id || refs[k].to_h == id) rc++;
    if (rc) printf("Warning: %d referral record(s) use this hospital.\n", rc);
    if (!confirm("Delete this hospital?")) return;
    memmove(&hosp[i], &hosp[i + 1], (size_t)(nh - i - 1) * sizeof(Hospital));
    nh--; save_all(); puts("Hospital deleted.");
}

static void admin_add_doctor(void) {
    clear_screen();
    if (nd >= MAX_DOC) { puts("Doctor storage is full."); return; }
    Doctor d; memset(&d, 0, sizeof d);
    read_line("Doctor name (0 = Back): ", d.name, sizeof d.name);
    if (strcmp(d.name, "0") == 0 || !d.name[0]) return;
    read_line("BMDC registration number (0 = Back): ", d.bmdc, sizeof d.bmdc);
    if (strcmp(d.bmdc, "0") == 0 || !d.bmdc[0]) return;
    for (int i = 0; i < nd; i++) if (ci_eq(doc[i].bmdc, d.bmdc)) { puts("Duplicate BMDC number. Not saved."); return; }
    char rawpass[PASSLEN]; read_line("Login password (0 = Back): ", rawpass, sizeof rawpass);
    if (strcmp(rawpass, "0") == 0 || !rawpass[0]) return;
    md5_hash(rawpass, d.password);
    puts("Specialization:"); print_menu(SPEC, 1, NSPEC - 1);
    d.spec = read_int("Choose specialization (0 = Back): ", 0, NSPEC - 1);
    if (d.spec == 0) return;
    d.hospital_id = read_int("Hospital ID (0 = Back): ", 0, 999999);
    if (d.hospital_id == 0) return;
    if (find_h(d.hospital_id) < 0) { puts("Hospital not found. Not saved."); return; }
    d.fee = read_double("Consultation fee (Taka): ", 0, 100000);
    strcpy(d.slot[0], "10:00 AM"); strcpy(d.slot[1], "11:00 AM");
    strcpy(d.slot[2], "05:00 PM"); strcpy(d.slot[3], "06:00 PM");
    d.verified = confirm("Verify this doctor now?");
    d.id = next_id_d();
    doc[nd++] = d;
    save_all();
    printf("Doctor saved with ID %d (%s).\n", d.id, d.verified ? "verified" : "UNVERIFIED - hidden from users");
}

static void admin_delete_doctor(void) {
    clear_screen();
    int id = read_int("Doctor ID to remove (0 = Back): ", 0, 999999);
    if (id == 0) return;
    int i = find_doc(id);
    if (i < 0) { puts("Doctor not found."); return; }
    for (int k = 0; k < na; k++) if (appt[k].doctor_id == id && !appt[k].done) { puts("Blocked: the doctor has pending appointments."); return; }
    if (!confirm("Remove this doctor?")) return;
    memmove(&doc[i], &doc[i + 1], (size_t)(nd - i - 1) * sizeof(Doctor));
    nd--; save_all(); puts("Doctor removed.");
}

static void admin_verify(void) {
    clear_screen();
    puts("Verify:\n  1. Hospital\n  2. Doctor");
    int t = read_int("Choice (0 = Back): ", 0, 2), c = 0;
    if (t == 0) return;
    if (t == 1) {
        for (int i = 0; i < nh; i++) if (!hosp[i].verified) { printf("  ID %d: %s (%s)\n", hosp[i].id, hosp[i].name, DIST[hosp[i].district].name); c++; }
        if (!c) { puts("No unverified hospital."); return; }
        int i = find_h(read_int("Hospital ID to verify (0 = cancel): ", 0, 999999));
        if (i >= 0) { hosp[i].verified = 1; save_all(); puts("Hospital verified."); }
    } else {
        for (int i = 0; i < nd; i++) if (!doc[i].verified) { printf("  ID %d: %s (BMDC %s)\n", doc[i].id, doc[i].name, doc[i].bmdc); c++; }
        if (!c) { puts("No unverified doctor."); return; }
        int i = find_doc(read_int("Doctor ID to verify (0 = cancel): ", 0, 999999));
        if (i >= 0) { doc[i].verified = 1; save_all(); puts("Doctor verified."); }
    }
}

static void admin_add_bank(void) {
    clear_screen();
    if (nb >= MAX_BANK) { puts("Blood bank storage is full."); return; }
    BloodBank *b = &bank[nb];
    memset(b, 0, sizeof *b);
    read_line("Blood bank name (0 = Back): ", b->name, sizeof b->name);
    if (strcmp(b->name, "0") == 0 || !b->name[0]) return;
    b->district = pick_district("District:");
    if (b->district < 0) return;
    read_line("Phone (0 = Back): ", b->phone, sizeof b->phone);
    if (strcmp(b->phone, "0") == 0 || !b->phone[0]) return;
    char rawpass[PASSLEN]; read_line("Login password (0 = Back): ", rawpass, sizeof rawpass);
    if (strcmp(rawpass, "0") == 0 || !rawpass[0]) return;
    md5_hash(rawpass, b->password);
    int mx = 0; for (int i = 0; i < nb; i++) if (bank[i].id > mx) mx = bank[i].id;
    b->id = mx + 1;
    nb++; save_all();
    printf("Blood bank saved with ID %d.\n", b->id);
}

static void admin_list_hospitals(void) {
    clear_screen();
    puts("\nID  Name                                        Level                    District      Ver  ICU  CCU  Gen");
    for (int i = 0; i < nh; i++) {
        int level = (hosp[i].level >= 0 && hosp[i].level < 4) ? hosp[i].level : 0;
        int district = (hosp[i].district >= 0 && hosp[i].district < NDIST) ? hosp[i].district : 0;
        printf("%-3d %-43.43s %-24.24s %-13.13s %-4s %3d  %3d  %4d\n", hosp[i].id, hosp[i].name,
               LEVEL_NAME[level], DIST[district].name, hosp[i].verified ? "Yes" : "No",
               hosp[i].icu_a, hosp[i].ccu_a, hosp[i].gen_a);
    }
}

static void admin_list_doctors(void) {
    clear_screen();
    puts("\nID  Name                 BMDC      Specialization     Hospital ID  Fee      Verified");
    for (int i = 0; i < nd; i++) {
        int spec = (doc[i].spec >= 0 && doc[i].spec < NSPEC) ? doc[i].spec : 0;
        printf("%-3d %-20.20s %-9.9s %-18.18s %-12d %-8.2f %s\n", doc[i].id, doc[i].name, doc[i].bmdc,
               SPEC[spec], doc[i].hospital_id, doc[i].fee, doc[i].verified ? "Yes" : "No");
    }
}

static void admin_reports(void) {
    clear_screen();
    puts("\n=== REPORT BY DISTRICT ===");
    puts("District       Hosp  ICU(av)  CCU(av)  Gen(av)  Referrals  Consults  Donors");
    int tot[7] = {0};
    for (int d = 0; d < NDIST; d++) {
        int hc = 0, icu = 0, ccu = 0, gen = 0, rc = 0, cc = 0, dc = 0;
        for (int i = 0; i < nh; i++) if (hosp[i].district == d && hosp[i].verified) { hc++; icu += hosp[i].icu_a; ccu += hosp[i].ccu_a; gen += hosp[i].gen_a; }
        for (int i = 0; i < nr; i++) { int hi = find_h(refs[i].from_h); if (hi >= 0 && hosp[hi].district == d) rc++; }
        for (int i = 0; i < na; i++) if (appt[i].done) { int di = find_doc(appt[i].doctor_id); if (di >= 0) { int hi = find_h(doc[di].hospital_id); if (hi >= 0 && hosp[hi].district == d) cc++; } }
        for (int i = 0; i < ndn; i++) if (donor[i].district == d) dc++;
        if (hc + rc + cc + dc == 0) continue;
        printf("%-13s %5d %8d %8d %8d %10d %9d %7d\n", DIST[d].name, hc, icu, ccu, gen, rc, cc, dc);
        tot[0] += hc; tot[1] += icu; tot[2] += ccu; tot[3] += gen; tot[4] += rc; tot[5] += cc; tot[6] += dc;
    }
    printf("%-13s %5d %8d %8d %8d %10d %9d %7d\n", "TOTAL", tot[0], tot[1], tot[2], tot[3], tot[4], tot[5], tot[6]);
    puts("\nHospitals by level:");
    for (int l = 0; l < 4; l++) { int c = 0; for (int i = 0; i < nh; i++) if (hosp[i].level == l && hosp[i].verified) c++; printf("  %-26s %d\n", LEVEL_NAME[l], c); }
    puts("\nMost searched emergency types:");
    for (int i = 0; i < 6; i++) printf("  Emergency: %-22s %d\n", EMG[i], cfg.emg_hits[i]);
}

static void admin_settings(void) {
    clear_screen();
    for (;;) {
        clear_screen();
        printf("\n=== SETTINGS ===\nScore weights  distance %.0f | specialization %.0f | beds %.0f | rating %.0f\n"
               "Outdated data after %d hours | Donor gap %d days\n"
               "  1. Change score weights\n  2. Change outdated-data hours\n  3. Change donor gap (days)\n  0. Back\n",
               cfg.w_dist, cfg.w_spec, cfg.w_bed, cfg.w_rate, cfg.outdated_hours, cfg.donor_gap_days);
        int c = read_int("Choice: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            double a = read_double("Weight for distance (0-100): ", 0, 100), b = read_double("Weight for specialization (0-100): ", 0, 100);
            double d = read_double("Weight for bed availability (0-100): ", 0, 100), e = read_double("Weight for rating (0-100): ", 0, 100);
            if (a + b + d + e <= 0) { puts("At least one weight must be above zero."); continue; }
            cfg.w_dist = a; cfg.w_spec = b; cfg.w_bed = d; cfg.w_rate = e;
        } else if (c == 2) cfg.outdated_hours = read_int("Hours (1-168): ", 1, 168);
        else cfg.donor_gap_days = read_int("Days (1-365): ", 1, 365);
        save_all(); puts("Settings saved.");
        pause_screen("\nPress Enter to return to Settings...");
    }
}

static void admin_menu(void) {
    clear_screen();
    int ok = 0;
    char admin_id[32];
    read_line("Admin ID (0 = Back): ", admin_id, sizeof admin_id);
    if (strcmp(admin_id, "0") == 0) return;
    if (strcmp(admin_id, "HSBD-ADMIN") != 0) { puts("Invalid admin ID."); return; }
    for (int t = 1; t <= 3 && !ok; t++) {
        char pw[PASSLEN]; read_line("Admin password (0 = Back): ", pw, sizeof pw);
        if (strcmp(pw, "0") == 0) return;
        if (md5_verify(cfg.admin_pass, pw)) ok = 1; else printf("Wrong password (attempt %d of 3).\n", t);
    }
    if (!ok) { puts("Access denied."); return; }
    clear_screen();
    for (;;) {
        clear_screen();
        puts("\n=== ADMIN PANEL ===\n  1. Add hospital\n  2. Edit hospital contact / specializations\n  3. Delete hospital"
             "\n  4. Add doctor\n  5. Remove doctor\n  6. Verify hospital / doctor\n  7. Add blood bank"
             "\n  8. List hospitals\n  9. List doctors\n 10. Reports\n 11. Settings\n 12. Change admin password\n  0. Logout");
        int c = read_int("Choice: ", 0, 12);
        switch (c) {
            case 0: return;
            case 1: admin_add_hospital(); break;
            case 2: admin_edit_hospital(); break;
            case 3: admin_delete_hospital(); break;
            case 4: admin_add_doctor(); break;
            case 5: admin_delete_doctor(); break;
            case 6: admin_verify(); break;
            case 7: admin_add_bank(); break;
            case 8: admin_list_hospitals(); break;
            case 9: admin_list_doctors(); break;
            case 10: admin_reports(); break;
            case 11: admin_settings(); break;
            case 12: {
                char a[PASSLEN], b[PASSLEN];
                read_line("New password (0 = Back): ", a, sizeof a);
                if (strcmp(a, "0") == 0 || !a[0]) break;
                read_line("Repeat new password (0 = Back): ", b, sizeof b);
                if (strcmp(b, "0") == 0 || !b[0]) break;
                if (strcmp(a, b) != 0) puts("Passwords do not match.");
                else { md5_hash(a, cfg.admin_pass); save_all(); puts("Admin password changed."); }
                break;
            }
        }
        pause_screen("\nPress Enter to return to Admin Panel...");
    }
}

void member1_admin(void) { clear_screen(); admin_menu(); }
void member1_hospital(void) { clear_screen(); staff_menu(); }
void member1_blood_bank(void) { clear_screen(); donor_menu(); }
