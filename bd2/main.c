/* APL121 Бие даалт №2 - Цаг агаарын өдрийн тэмдэглэл (Өвлийн хүйтэн) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_DAYS  366
#define DATA_FILE "data/weather.txt"
#define MIN_TEMP  -50.0
#define MAX_TEMP   10.0

typedef struct {
    char   date[11];   /* YYYY-MM-DD */
    double temp;       /* хэм, °C */
    double wind;       /* салхи, м/с */
    char   note[64];   /* тэмдэглэл */
} Day;

static const char *WEEKDAY[7] = {"Даваа", "Мягмар", "Лхагва", "Пүрэв",
                                 "Баасан", "Бямба", "Ням"};

/* ---------- прототипууд ---------- */
int    readLine(const char *prompt, char *buf, int size);
int    readDouble(const char *prompt, double lo, double hi, double *out);
int    isLeap(int y);
int    parseDate(const char *s, int *y, int *m, int *d);
int    weekdayIndex(int y, int m, int d);
double windChill(double tempC, double windMs);
const char *category(double t);
const char *advice(double t);
int    findByDate(const Day *arr, int n, const char *date);
int    addDay(Day *arr, int *n);
void   editNote(Day *d);
void   swapDays(Day *a, Day *b);
void   sortDays(Day *arr, int n, int byTemp);
void   listDays(const Day *arr, int n, int limit);
double sumMonth(const Day *arr, int n, const char *ym, int *cnt);
void   monthlyAverage(const Day *arr, int n);
int    loadData(Day *arr, int *n);
int    saveData(const Day *arr, int n);
void   printMenu(void);

/* ---------- аюулгүй оролт ---------- */
int readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) { buf[0] = '\0'; return 0; }
    if (strchr(buf, '\n') == NULL) {            /* хэт урт оролт: үлдсийг уншиж хаяна */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

int readDouble(const char *prompt, double lo, double hi, double *out) {
    char buf[64], *end;
    while (readLine(prompt, buf, sizeof buf)) {
        double v = strtod(buf, &end);
        if (end != buf && *end == '\0' && v >= lo && v <= hi) { *out = v; return 1; }
        printf("  Алдаа: %.0f ... %.0f завсарт тоо оруулна уу.\n", lo, hi);
    }
    return 0;                                    /* оролт дууссан (EOF) */
}

/* ---------- огноо ---------- */
int isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int parseDate(const char *s, int *y, int *m, int *d) {
    static const int dim[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int i, maxd;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) return 0;
    if (sscanf(s, "%d-%d-%d", y, m, d) != 3) return 0;
    if (*y < 1900 || *y > 2100 || *m < 1 || *m > 12) return 0;
    maxd = dim[*m - 1] + (*m == 2 && isLeap(*y));
    return *d >= 1 && *d <= maxd;
}

int weekdayIndex(int y, int m, int d) {          /* 0 = Даваа ... 6 = Ням */
    static const int t[12] = {0,3,2,5,0,3,5,1,4,6,2,4};
    int w;
    if (m < 3) y--;
    w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;   /* 0 = Ням */
    return (w + 6) % 7;
}

/* ---------- цаг агаарын тооцоо ---------- */
double windChill(double tempC, double windMs) {
    double v = windMs * 3.6;                     /* км/цаг */
    if (tempC > 10.0 || v <= 4.8) return tempC;
    return 13.12 + 0.6215 * tempC - 11.37 * pow(v, 0.16)
         + 0.3965 * tempC * pow(v, 0.16);
}

const char *category(double t) {                 /* давхцахгүй ангилал */
    if (t <= -35.0) return "Аюултай хүйтэн";
    if (t <= -25.0) return "Хүчтэй хүйтэн";
    if (t <= -15.0) return "Хүйтэн";
    if (t <=  -5.0) return "Сэрүүн";
    return "Зөөлөн";
}

const char *advice(double t) {
    if (t <= -35.0) return "Гадаа гарахгүй байх. Заавал гарвал нүүр, гараа бүрэн таглах.";
    if (t <= -25.0) return "Дулаан дээл, малгай, бээлий, ороолт заавал.";
    if (t <= -15.0) return "Зузаан хувцас, дотуур хувцас, чихтэй малгай.";
    if (t <=  -5.0) return "Хүрэм, малгай, бээлий хангалттай.";
    return "Хөнгөн хүрэм хангалттай.";
}

/* ---------- бичлэгийн үйлдлүүд ---------- */
int findByDate(const Day *arr, int n, const char *date) {
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(arr[i].date, date) == 0) return i;
    return -1;
}

int addDay(Day *arr, int *n) {                   /* заагчаар массив ба тоог өөрчилнө */
    char buf[64];
    int y, m, d, i;
    Day *p;
    if (*n >= MAX_DAYS) { printf("  Санах ой дүүрсэн.\n"); return 0; }
    p = &arr[*n];
    do {
        if (!readLine("Огноо (YYYY-MM-DD): ", buf, sizeof buf)) return 0;
        if (!parseDate(buf, &y, &m, &d)) printf("  Алдаа: огноо буруу (жишээ: 2026-01-15).\n");
        else if (findByDate(arr, *n, buf) >= 0) { printf("  Энэ огноо бүртгэлтэй байна.\n"); buf[0] = '\0'; }
        else break;
    } while (1);
    strcpy(p->date, buf);
    if (!readDouble("Хэм (-50 ... 10): ", MIN_TEMP, MAX_TEMP, &p->temp)) return 0;
    if (!readDouble("Салхи м/с (0 ... 40): ", 0.0, 40.0, &p->wind)) return 0;
    readLine("Тэмдэглэл: ", buf, sizeof buf);
    buf[sizeof p->note - 1] = '\0';
    for (i = 0; buf[i]; i++) if (buf[i] == '|') buf[i] = '/';
    if (strlen(buf) == 0) strcpy(buf, "-");
    strcpy(p->note, buf);
    (*n)++;
    printf("  Нэмэгдлээ: %s, мэдрэгдэх хүйтэн %.1f °C\n",
           p->date, windChill(p->temp, p->wind));
    return 1;
}

void editNote(Day *d) {
    char buf[128];
    int i;
    printf("  Одоогийн тэмдэглэл: %s\n", d->note);
    readLine("  Шинэ тэмдэглэл: ", buf, sizeof buf);
    if (strlen(buf) == 0) { printf("  Өөрчлөгдсөнгүй.\n"); return; }
    if (strlen(buf) > sizeof d->note - 1) buf[sizeof d->note - 1] = '\0';
    for (i = 0; buf[i]; i++) if (buf[i] == '|') buf[i] = '/';
    strcpy(d->note, buf);
    printf("  Тэмдэглэл шинэчлэгдлээ.\n");
}

void swapDays(Day *a, Day *b) { Day t = *a; *a = *b; *b = t; }

void sortDays(Day *arr, int n, int byTemp) {     /* byTemp=1: хэмээр, 0: огнооор */
    int i, j;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++) {
            int bad = byTemp ? arr[j].temp > arr[j+1].temp
                             : strcmp(arr[j].date, arr[j+1].date) > 0;
            if (bad) swapDays(&arr[j], &arr[j+1]);
        }
}

void listDays(const Day *arr, int n, int limit) {
    int i, y, m, d, shown = (limit > 0 && limit < n) ? limit : n;
    if (n == 0) { printf("  Бүртгэл хоосон байна.\n"); return; }
    printf("  %-12s %-8s %7s %6s %9s  %-16s %s\n",
           "Огноо", "Гараг", "Хэм", "Салхи", "Мэдрэгдэх", "Ангилал", "Тэмдэглэл");
    for (i = 0; i < shown; i++) {
        parseDate(arr[i].date, &y, &m, &d);
        printf("  %-12s %-8s %7.1f %6.1f %9.1f  %-16s %s\n",
               arr[i].date, WEEKDAY[weekdayIndex(y, m, d)], arr[i].temp, arr[i].wind,
               windChill(arr[i].temp, arr[i].wind), category(arr[i].temp), arr[i].note);
    }
}

/* ---------- РЕКУРС: сарын хэмийн нийлбэр ---------- */
double sumMonth(const Day *arr, int n, const char *ym, int *cnt) {
    if (n == 0) return 0.0;
    if (strncmp(arr[n-1].date, ym, 7) == 0) {
        (*cnt)++;
        return arr[n-1].temp + sumMonth(arr, n - 1, ym, cnt);
    }
    return sumMonth(arr, n - 1, ym, cnt);
}

void monthlyAverage(const Day *arr, int n) {
    char buf[32];
    int y, m, d, cnt = 0;
    double s;
    if (!readLine("Сар (YYYY-MM): ", buf, sizeof buf)) return;
    strcat(buf, "-01");
    if (!parseDate(buf, &y, &m, &d)) { printf("  Алдаа: сар буруу (жишээ: 2026-01).\n"); return; }
    buf[7] = '\0';
    s = sumMonth(arr, n, buf, &cnt);
    if (cnt == 0) printf("  %s сард бүртгэл алга.\n", buf);
    else printf("  %s: %d өдөр, дундаж хэм %.1f °C\n", buf, cnt, s / cnt);
}

/* ---------- ФАЙЛ ---------- */
int loadData(Day *arr, int *n) {
    FILE *f = fopen(DATA_FILE, "r");
    Day t;
    int y, m, d;
    if (f == NULL) return 0;                     /* анхны ажиллуулалт */
    while (*n < MAX_DAYS &&
           fscanf(f, " %10[^|]|%lf|%lf|%63[^\n]", t.date, &t.temp, &t.wind, t.note) == 4) {
        if (!parseDate(t.date, &y, &m, &d) || t.temp < MIN_TEMP || t.temp > MAX_TEMP) {
            printf("  Анхааруулга: файлын эвдэрсэн мөр алгасав (%s)\n", t.date);
            continue;
        }
        arr[(*n)++] = t;
    }
    fclose(f);
    return 1;
}

int saveData(const Day *arr, int n) {
    int i;
    FILE *f = fopen(DATA_FILE, "w");
    if (f == NULL) { printf("  Алдаа: %s файлыг нээж чадсангүй (data/ хавтас байгаа юу?)\n", DATA_FILE); return 0; }
    for (i = 0; i < n; i++)
        fprintf(f, "%s|%.1f|%.1f|%s\n", arr[i].date, arr[i].temp, arr[i].wind, arr[i].note);
    fclose(f);
    return 1;
}

void printMenu(void) {
    printf("\n=== ЦАГ АГААРЫН ТЭМДЭГЛЭЛ ===\n"
           "1. Өдөр нэмэх\n2. Бүх өдрийг харах (огнооор)\n3. Огноогоор хайх\n"
           "4. Хамгийн хүйтэн өдрүүд (эрэмбэлэх)\n5. Сарын дундаж хэм\n"
           "6. Тэмдэглэл засах\n0. Хадгалаад гарах\n");
}

int main(void) {
    Day days[MAX_DAYS];
    int n = 0, choice = -1, idx;
    double c;
    char buf[64];
    loadData(days, &n);
    printf("Файлаас %d бичлэг ачааллаа.\n", n);
    while (choice != 0) {
        printMenu();
        if (!readDouble("Сонголт: ", 0, 6, &c)) break;
        choice = (int)c;
        switch (choice) {
            case 1: addDay(days, &n); break;
            case 2: sortDays(days, n, 0); listDays(days, n, 0); break;
            case 3:
                readLine("Огноо (YYYY-MM-DD): ", buf, sizeof buf);
                idx = findByDate(days, n, buf);
                if (idx < 0) printf("  Олдсонгүй.\n");
                else { printf("  Олдлоо: "); listDays(&days[idx], 1, 0); printf("  Зөвлөгөө: %s\n", advice(days[idx].temp)); }
                break;
            case 4: sortDays(days, n, 1); listDays(days, n, 5); break;
            case 5: monthlyAverage(days, n); break;
            case 6:
                readLine("Засах огноо: ", buf, sizeof buf);
                idx = findByDate(days, n, buf);
                if (idx < 0) printf("  Олдсонгүй.\n"); else editNote(&days[idx]);
                break;
            case 0: break;
        }
    }
    if (saveData(days, n)) printf("Хадгаллаа (%d бичлэг). Баяртай!\n", n);
    return 0;
}
