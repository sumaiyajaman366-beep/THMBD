#ifndef HSBD_COMMON_H
#define HSBD_COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdint.h>

#define MAX_H 500
#define MAX_DOC 300
#define MAX_DONOR 5000
#define MAX_BANK 100
#define MAX_REF 2000
#define MAX_APPT 3000
#define MAX_PAT 3000
#define NSLOT 4
#define NAMELEN 60
#define PHONELEN 20
#define PASSLEN 33
#define NDIST 12
#define NSPEC 8
#define NFAC 6
#define NAMB 7
#define HSBD_NEARBY_RADIUS_KM 60.0
/* ------------------------------------------------------------------ */
typedef struct { const char *name; double lat, lon; } District;

typedef struct {
    int id; char name[NAMELEN]; int level; int district;
    double lat, lon; char phone[PHONELEN]; char password[PASSLEN];
    int spec_mask; int verified;
    int icu_t, icu_a, ccu_t, ccu_a, gen_t, gen_a;
    int oxygen, vent;
    double rating_sum; int rating_n;
    time_t updated;
} Hospital;

typedef struct {
    int id; char name[NAMELEN]; char bmdc[20]; char password[PASSLEN];
    int spec; int hospital_id; double fee; int verified;
    char slot[NSLOT][12]; int booked[NSLOT];
} Doctor;

typedef struct {
    int id; char name[NAMELEN]; int group; int district;
    char phone[PHONELEN]; time_t last_donation; int available;
} Donor;

typedef struct {
    int id; char name[NAMELEN]; int district; char phone[PHONELEN];
    char password[PASSLEN]; int units[8];
} BloodBank;

typedef struct {
    int no; char patient[NAMELEN]; int age; int from_h, to_h;
    int fac, spec; char reason[100]; time_t date;
} Referral;

typedef struct {
    int no; char phone[PHONELEN]; int doctor_id; int slot;
    char problem[120]; char advice[200]; char prescription[200];
    int done; time_t date;
} Appointment;

typedef struct { char phone[PHONELEN]; char pin[33]; char name[NAMELEN]; } Patient;

typedef struct {
    char admin_pass[PASSLEN];
    double w_dist, w_spec, w_bed, w_rate;
    int outdated_hours, donor_gap_days;
    int sym_hits[8], emg_hits[6];
} Settings;

typedef struct { int idx; double dist, score; } Rank;
typedef struct { int district; const char *name; const char *phone; } Amb;

extern const District DIST[NDIST];
extern const char *LEVEL_NAME[4];
extern const char *SPEC[NSPEC];
extern const char *FAC[NFAC];
extern const char *BG[8];
extern const char *EMG[6];
extern const int EMG_FAC[6];
extern const int EMG_SPEC[6];
extern const Amb AMB[NAMB];
extern Settings cfg;
extern Hospital hosp[MAX_H]; extern int nh;
extern Doctor doc[MAX_DOC]; extern int nd;
extern Donor donor[MAX_DONOR]; extern int ndn;
extern BloodBank bank[MAX_BANK]; extern int nb;
extern Referral refs[MAX_REF]; extern int nr;
extern Appointment appt[MAX_APPT]; extern int na;
extern Patient pat[MAX_PAT]; extern int np;
extern Rank rk[MAX_H];

void clear_screen(void);
void read_line(const char *prompt, char *buf, size_t n);
void pause_screen(const char *message);
void trim(char *s);
void read_nonempty(const char *prompt, char *buf, size_t n);
int read_int(const char *prompt, int lo, int hi);
double read_double(const char *prompt, double lo, double hi);
int confirm(const char *q);
int ci_eq(const char *a, const char *b);
int valid_mobile(const char *s);
void read_mobile(const char *prompt, char *buf, size_t n);
void print_menu(const char **items, int from, int to);
void save_file(const char *fn, const void *arr, size_t sz, int n);
int load_file(const char *fn, void *arr, size_t sz, int max);
void save_all(void);
void default_settings(void);
void seed_h(const char *name, int level, int d, int mask,
                   int it, int ia, int ct, int ca, int gt, int ga, int ox, int ve);
void seed_d(const char *name, const char *bmdc, int spec, int hid, double fee);
void seed_donor(const char *name, int g, int d, const char *phone, int days_ago);
void seed_bank(const char *name, int d, const char *phone, int base);
void seed_data(void);
void load_all(void);
double dist_km(double la1, double lo1, double la2, double lo2);
int pick_district(const char *title);
int nearest_district(double lat, double lon);
int get_location(double *lat, double *lon, int *d);
int find_h(int id);
int find_doc(int id);
int is_outdated(const Hospital *h);
int hospital_has(const Hospital *h, int fac, int spec);
double hospital_score(const Hospital *h, double dkm, int fac, int spec);
int cmp_score(const void *a, const void *b);
int cmp_dist(const void *a, const void *b);
int rank_hospitals(double lat, double lon, int fac, int spec, int strict, int by_score);
/* Local search: same district plus nearby hospitals within 60 km. */
int rank_hospitals_near(double lat, double lon, int district, int fac, int spec, int strict, int by_score);
void print_hospital(int pos, const Hospital *h, double dkm, double score, int show_score);
void print_specs(const Hospital *h);
void show_ranked(int n, int top, int show_score);
void show_hotlines(void);
void show_ambulance(int d);
void refer_patient(int from);
static inline uint32_t md5_rotl(uint32_t x, uint32_t n){ return (x<<n)|(x>>(32-n)); }
static inline void md5_hash(const char *input, char output[33]) {
    static const uint32_t k[64]={
    0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
    0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
    0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
    0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
    0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
    0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
    0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
    0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
    static const uint32_t s[64]={7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
    size_t len=strlen(input), newlen=((len+8)/64+1)*64; unsigned char msg[4096];
    if(newlen>sizeof msg){ output[0]=0; return; } memset(msg,0,newlen); memcpy(msg,input,len); msg[len]=0x80;
    uint64_t bits=(uint64_t)len*8; memcpy(msg+newlen-8,&bits,8);
    uint32_t a0=0x67452301,b0=0xefcdab89,c0=0x98badcfe,d0=0x10325476;
    for(size_t off=0;off<newlen;off+=64){ uint32_t m[16]; memcpy(m,msg+off,64); uint32_t a=a0,b=b0,c=c0,d=d0;
      for(uint32_t i=0;i<64;i++){ uint32_t f,g;
        if(i<16){f=(b&c)|(~b&d);g=i;} else if(i<32){f=(d&b)|(~d&c);g=(5*i+1)%16;}
        else if(i<48){f=b^c^d;g=(3*i+5)%16;} else {f=c^(b|~d);g=(7*i)%16;}
        uint32_t tmp=d; d=c; c=b; b=b+md5_rotl(a+f+k[i]+m[g],s[i]); a=tmp;
      } a0+=a;b0+=b;c0+=c;d0+=d; }
    unsigned char digest[16]; memcpy(digest,&a0,4);memcpy(digest+4,&b0,4);memcpy(digest+8,&c0,4);memcpy(digest+12,&d0,4);
    for(int i=0;i<16;i++) { sprintf(output+i*2,"%02x",digest[i]); }
    output[32]=0;
}
static inline int md5_verify(const char stored[33], const char *plain){ char hash[33]; md5_hash(plain,hash); return strcmp(stored,hash)==0; }


const char *fmt_time(time_t t);

#endif
