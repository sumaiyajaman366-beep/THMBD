/* MEMBER 3 MODULE: Emergency, Hospital Finder, Blood Search */
#include "member3.h"
#include "../common.h"
/* Feature implementation assigned to this project member. */
static void emergency_help(void) {
    for (;;) {
        clear_screen();
        puts("\n=== EMERGENCY HELP ===");
        show_hotlines();
        puts("\nEmergency type:");
        for (int i = 0; i < 6; i++) printf("  %d. %s\n", i + 1, EMG[i]);
        int choice = read_int("Choose (1-6, 0 = Back): ", 0, 6);
        if (choice == 0) return;
        int t = choice - 1;
        cfg.emg_hits[t]++;
        int fac = EMG_FAC[t], spec = EMG_SPEC[t];
        double lat, lon; int d;
        /* District/coordinate Back returns to location-method selection.
           Back at the location-method menu returns to emergency-type selection. */
        int location_status;
        do { location_status = get_location(&lat, &lon, &d); } while (location_status == 2);
        if (location_status == 0) continue;
        clear_screen();

        int n = rank_hospitals_near(lat, lon, d, fac, spec, 1, 0);
        if (n == 0) {
            puts("\nNo matching facility found locally. Showing only hospitals in this district or within 60 km; call to confirm availability.");
            n = rank_hospitals_near(lat, lon, d, 0, 0, 0, 0);
        } else {
            printf("\nNearest hospitals with: %s%s%s\n", FAC[fac], spec ? " + " : "", spec ? SPEC[spec] : "");
        }
        if (n == 0) puts("No hospital data available. Please call the hotline numbers above.");
        else show_ranked(n, 5, 0);
        show_ambulance(d);
        show_hotlines();
        save_all();
        pause_screen("\nPress Enter to return to Emergency Type...");
    }
}

static void rate_hospital(int idx) {
    clear_screen();
    int r = read_int("\nRate this hospital 1-5 (0 = skip): ", 0, 5);
    if (r > 0) { hosp[idx].rating_sum += r; hosp[idx].rating_n++; save_all(); puts("Thank you for your rating."); }
}

static void find_best_hospital(void) {
    for (;;) {
        clear_screen();
        puts("\n=== FIND BEST HOSPITAL & CHECK ICU ===");
        puts("Required facility (0 = Back):");
        for (int i = 0; i < NFAC; i++) printf("  %d. %s\n", i + 1, FAC[i]);
        int fc = read_int("Choose: ", 0, NFAC);
        if (fc == 0) return;
        int fac = fc - 1;

choose_specialization:
        /* 0 at specialization returns to facility selection. */
        puts("Required specialization (0 = Back):");
        for (int i = 0; i < NSPEC; i++) printf("  %d. %s\n", i + 1, SPEC[i]);
        int sc = read_int("Choose: ", 0, NSPEC);
        if (sc == 0) continue;
        int spec = sc - 1;

        double lat, lon; int d;
        /* District/coordinate Back returns to location-method selection.
           Back at the location-method menu returns to specialization. */
        int location_status;
        do { location_status = get_location(&lat, &lon, &d); } while (location_status == 2);
        if (location_status == 0) {
            puts("Returning to specialization selection...");
            goto choose_specialization;
        }
        clear_screen();

        int n = rank_hospitals_near(lat, lon, d, fac, spec, 1, 1);
        if (n == 0) {
            puts("\nNo exact facility match found locally. Showing only hospitals in this district or within 60 km; confirm facilities by phone.");
            n = rank_hospitals_near(lat, lon, d, fac, spec, 0, 1);
            if (n == 0) { puts("No hospital data found."); show_hotlines(); pause_screen("\nPress Enter to return to specialization selection..."); goto choose_specialization; }
        }
        show_ranked(n, 5, 1);
        int shown = n > 5 ? 5 : n;
        int c = read_int("\nSelect a hospital number for details (0 = Back): ", 0, shown);
        if (c == 0) goto choose_specialization;
        {
            int idx = rk[c - 1].idx;
            print_hospital(c, &hosp[idx], rk[c - 1].dist, rk[c - 1].score, 1);
            print_specs(&hosp[idx]);
            rate_hospital(idx);
        }
        pause_screen("\nPress Enter to return to specialization selection...");
        goto choose_specialization;
    }
}

static int donor_eligible(const Donor *d) {
    if (!d->available) return 0;
    if (d->last_donation == 0) return 1;
    return difftime(time(NULL), d->last_donation) >= cfg.donor_gap_days * 86400.0;
}

static int show_blood(int g, int d) {
    int cnt = 0, hdr = 0;
    for (int i = 0; i < nb; i++)
        if (bank[i].district == d && bank[i].units[g] > 0) {
            if (!hdr) { printf("\n-- %s --\n", DIST[d].name); hdr = 1; }
            printf("  [Blood bank] %s | %s: %d unit(s) | Phone: %s\n", bank[i].name, BG[g], bank[i].units[g], bank[i].phone);
            cnt++;
        }
    for (int i = 0; i < ndn; i++)
        if (donor[i].district == d && donor[i].group == g && donor_eligible(&donor[i])) {
            if (!hdr) { printf("\n-- %s --\n", DIST[d].name); hdr = 1; }
            printf("  [Donor] %s | %s | %s | Phone: %s\n", donor[i].name, BG[g], DIST[d].name, donor[i].phone);
            cnt++;
        }
    return cnt;
}

int pick_bg(void) {
    clear_screen();
    puts("\nBlood group:");
    for (int i = 0; i < 8; i++) printf("  %d. %s\n", i + 1, BG[i]);
    puts("  0. Back");
    return read_int("Choose (1-8, 0 = Back): ", 0, 8) - 1;
}

static void search_blood(void) {
    for (;;) {
        clear_screen();
        puts("\n=== SEARCH BLOOD BANK / DONOR ===");
        int g = pick_bg();
        if (g < 0) return;
        /* Back from district selection returns to blood-group selection. */
        int d = pick_district("Select district:");
        if (d < 0) continue;
        clear_screen();
        int found = show_blood(g, d);
        if (!found) {
            puts("\nNo match in this district. Searching neighbouring districts (within 60 km)...");
            for (int i = 0; i < NDIST; i++)
                if (i != d && dist_km(DIST[d].lat, DIST[d].lon, DIST[i].lat, DIST[i].lon) <= HSBD_NEARBY_RADIUS_KM)
                    found += show_blood(g, i);
        }
        if (!found) { puts("\nNo blood bank or eligible donor found. Please call the hotline."); show_hotlines(); }
        else puts("\n(Only name, group, district and phone of donors are shown.)");
        pause_screen("\nPress Enter to search another district/group...");
    }
}

void member3_emergency(void) { emergency_help(); }
void member3_hospital_search(void) { find_best_hospital(); }
void member3_blood_search(void) { search_blood(); }
