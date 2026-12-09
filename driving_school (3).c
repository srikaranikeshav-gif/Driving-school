/*
 * Driving School Manager - PPS Hackathon (Transport and Safety)
 * Terminal-based C program.
 *
 * Features:
 *  1) Enrol a learner in a course
 *  2) Book a daily practice slot (refuses same car + date + slot)
 *  3) Record fee payments
 *  4) Record test result and list who passed
 *
 * Data is saved in learners.dat and bookings.dat.
 *
 * Compile: gcc driving_school.c -o driving_school
 * Run:     ./driving_school
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEARNERS 200
#define MAX_BOOKINGS 2000
#define NUM_COURSES  3
#define NUM_CARS     3
#define NUM_SLOTS    6

#define LEARNER_FILE "learners.dat"
#define BOOKING_FILE "bookings.dat"

enum TestStatus { PENDING = 0, PASS = 1, FAIL = 2 };

typedef struct {
    int  id;
    char name[50];
    char phone[11];
    int  course;        /* index into course tables */
    int  fee;           /* total fee */
    int  paid;          /* amount paid so far */
    int  test;          /* TestStatus */
} Learner;

typedef struct {
    int  learnerId;
    int  car;           /* 1..NUM_CARS */
    char date[11];      /* YYYY-MM-DD */
    int  slot;          /* 1..NUM_SLOTS */
} Booking;

static const char *courseNames[NUM_COURSES] = {"Two-wheeler", "Basic car", "Advanced car"};
static const int   courseFees[NUM_COURSES]  = {3500, 6000, 9000};
static const char *slotTimes[NUM_SLOTS]     = {"06:00", "07:00", "08:00", "17:00", "18:00", "19:00"};

static Learner learners[MAX_LEARNERS];
static Booking bookings[MAX_BOOKINGS];
static int learnerCount = 0;
static int bookingCount = 0;

/* ---------- input helpers ---------- */

static void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {   /* EOF: leave cleanly */
        printf("\nInput ended. Exiting.\n");
        exit(0);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {                                  /* line too long: discard the rest */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
}

/* Reads an integer; returns -1 on invalid input. */
static int readInt(const char *prompt) {
    char buf[32], *end;
    readLine(prompt, buf, sizeof buf);
    if (buf[0] == '\0') return -1;
    long v = strtol(buf, &end, 10);
    if (*end != '\0' || v < 0 || v > 1000000) return -1;
    return (int)v;
}

static int isValidName(const char *s) {
    int letters = 0;
    for (; *s; s++) {
        if (isalpha((unsigned char)*s)) letters++;
        else if (*s != ' ' && *s != '.' && *s != '\'') return 0;
    }
    return letters > 0;
}

static int isValidPhone(const char *s) {
    if (strlen(s) != 10) return 0;
    for (; *s; s++) if (!isdigit((unsigned char)*s)) return 0;
    return 1;
}

static int isValidDate(const char *s) {
    int y, m, d;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    if (sscanf(s, "%4d-%2d-%2d", &y, &m, &d) != 3) return 0;
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return 0;
    int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) dim[1] = 29;
    return d <= dim[m - 1];
}

/* ---------- lookup helpers ---------- */

static Learner *findLearner(int id) {
    for (int i = 0; i < learnerCount; i++)
        if (learners[i].id == id) return &learners[i];
    return NULL;
}

static const char *testText(int t) {
    return t == PASS ? "Pass" : t == FAIL ? "Fail" : "Pending";
}

/* ---------- file storage ---------- */

static void saveData(void) {
    FILE *f = fopen(LEARNER_FILE, "wb");
    if (f) {
        fwrite(&learnerCount, sizeof(int), 1, f);
        fwrite(learners, sizeof(Learner), learnerCount, f);
        fclose(f);
    } else printf("Warning: could not save learners.\n");

    f = fopen(BOOKING_FILE, "wb");
    if (f) {
        fwrite(&bookingCount, sizeof(int), 1, f);
        fwrite(bookings, sizeof(Booking), bookingCount, f);
        fclose(f);
    } else printf("Warning: could not save bookings.\n");
}

static void loadData(void) {
    FILE *f = fopen(LEARNER_FILE, "rb");
    if (f) {
        int n = 0;
        if (fread(&n, sizeof(int), 1, f) == 1 && n >= 0 && n <= MAX_LEARNERS)
            learnerCount = (int)fread(learners, sizeof(Learner), n, f);
        fclose(f);
    }
    f = fopen(BOOKING_FILE, "rb");
    if (f) {
        int n = 0;
        if (fread(&n, sizeof(int), 1, f) == 1 && n >= 0 && n <= MAX_BOOKINGS)
            bookingCount = (int)fread(bookings, sizeof(Booking), n, f);
        fclose(f);
    }
}

/* ---------- 1) Enrol learner ---------- */

static void enrolLearner(void) {
    char name[50], phone[11];
    printf("\n--- Enrol Learner ---\n");

    if (learnerCount >= MAX_LEARNERS) {
        printf("Error: learner list is full.\n");
        return;
    }

    readLine("Name           : ", name, sizeof name);
    if (!isValidName(name)) { printf("Error: invalid name.\n"); return; }

    readLine("Phone (10 dig) : ", phone, sizeof phone);
    if (!isValidPhone(phone)) { printf("Error: phone must be exactly 10 digits.\n"); return; }

    printf("Courses:\n");
    for (int i = 0; i < NUM_COURSES; i++)
        printf("  %d. %-13s Rs %d\n", i + 1, courseNames[i], courseFees[i]);
    int c = readInt("Choose course  : ");
    if (c < 1 || c > NUM_COURSES) { printf("Error: invalid course.\n"); return; }

    Learner l;
    memset(&l, 0, sizeof l);
    l.id = (learnerCount == 0) ? 101 : learners[learnerCount - 1].id + 1;
    strcpy(l.name, name);
    strcpy(l.phone, phone);
    l.course = c - 1;
    l.fee = courseFees[c - 1];
    l.paid = 0;
    l.test = PENDING;
    learners[learnerCount++] = l;
    saveData();

    printf("Enrolled %s with ID %d in %s. Fee: Rs %d\n", l.name, l.id, courseNames[l.course], l.fee);
}

/* ---------- 2) Book practice slot ---------- */

static void bookSlot(void) {
    char date[11];
    printf("\n--- Book Practice Slot ---\n");

    int id = readInt("Learner ID     : ");
    Learner *l = findLearner(id);
    if (!l) { printf("Error: no learner with that ID.\n"); return; }

    int car = readInt("Car (1-3)      : ");
    if (car < 1 || car > NUM_CARS) { printf("Error: car must be 1 to %d.\n", NUM_CARS); return; }

    readLine("Date YYYY-MM-DD: ", date, sizeof date);
    if (!isValidDate(date)) { printf("Error: invalid date.\n"); return; }

    printf("Slots:\n");
    for (int i = 0; i < NUM_SLOTS; i++) {
        int taken = 0;
        for (int j = 0; j < bookingCount; j++)
            if (bookings[j].car == car && bookings[j].slot == i + 1 &&
                strcmp(bookings[j].date, date) == 0) taken = 1;
        printf("  %d. %s %s\n", i + 1, slotTimes[i], taken ? "[TAKEN]" : "[free]");
    }
    int slot = readInt("Choose slot    : ");
    if (slot < 1 || slot > NUM_SLOTS) { printf("Error: invalid slot.\n"); return; }

    if (bookingCount >= MAX_BOOKINGS) { printf("Error: booking list is full.\n"); return; }

    /* Level up: refuse two learners for the same car in the same slot */
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].car == car && bookings[i].slot == slot &&
            strcmp(bookings[i].date, date) == 0) {
            printf("REFUSED: Car %d is already booked at %s on %s by learner %d.\n",
                   car, slotTimes[slot - 1], date, bookings[i].learnerId);
            return;
        }
        /* A learner cannot be in two cars at the same time */
        if (bookings[i].learnerId == id && bookings[i].slot == slot &&
            strcmp(bookings[i].date, date) == 0) {
            printf("REFUSED: %s already has a booking at %s on %s.\n",
                   l->name, slotTimes[slot - 1], date);
            return;
        }
    }

    Booking b;
    memset(&b, 0, sizeof b);
    b.learnerId = id;
    b.car = car;
    strcpy(b.date, date);
    b.slot = slot;
    bookings[bookingCount++] = b;
    saveData();

    printf("Booked %s: Car %d on %s at %s.\n", l->name, car, date, slotTimes[slot - 1]);
}

/* ---------- 3) Record payment ---------- */

static void recordPayment(void) {
    printf("\n--- Record Fee Payment ---\n");

    int id = readInt("Learner ID     : ");
    Learner *l = findLearner(id);
    if (!l) { printf("Error: no learner with that ID.\n"); return; }

    int due = l->fee - l->paid;
    printf("%s | Fee Rs %d | Paid Rs %d | Due Rs %d\n", l->name, l->fee, l->paid, due);
    if (due == 0) { printf("Fee already fully paid.\n"); return; }

    int amt = readInt("Amount (Rs)   : ");
    if (amt <= 0) { printf("Error: enter a positive whole number.\n"); return; }
    if (amt > due) { printf("Error: amount exceeds balance of Rs %d.\n", due); return; }

    l->paid += amt;
    saveData();
    printf("Received Rs %d. Balance now Rs %d.\n", amt, l->fee - l->paid);
}

/* ---------- 4) Test result and passed list ---------- */

static void recordTest(void) {
    printf("\n--- Record Test Result ---\n");

    int id = readInt("Learner ID     : ");
    Learner *l = findLearner(id);
    if (!l) { printf("Error: no learner with that ID.\n"); return; }

    printf("%s | Current result: %s\n", l->name, testText(l->test));
    int r = readInt("Result (1=Pass, 2=Fail): ");
    if (r != PASS && r != FAIL) { printf("Error: enter 1 or 2.\n"); return; }

    l->test = r;
    saveData();
    printf("Result recorded: %s -> %s\n", l->name, testText(l->test));
}

static void listPassed(void) {
    int count = 0;
    printf("\n--- Learners Who Passed ---\n");
    printf("%-6s %-25s %-13s\n", "ID", "Name", "Course");
    for (int i = 0; i < learnerCount; i++) {
        if (learners[i].test == PASS) {
            printf("%-6d %-25s %-13s\n", learners[i].id, learners[i].name,
                   courseNames[learners[i].course]);
            count++;
        }
    }
    if (count == 0) printf("No one has passed yet.\n");
    else printf("Total passed: %d\n", count);
}

/* ---------- extra views ---------- */

static void viewLearners(void) {
    printf("\n--- All Learners ---\n");
    if (learnerCount == 0) { printf("No learners enrolled.\n"); return; }
    printf("%-5s %-20s %-12s %-12s %6s %6s %6s %-8s\n",
           "ID", "Name", "Phone", "Course", "Fee", "Paid", "Due", "Test");
    for (int i = 0; i < learnerCount; i++) {
        Learner *l = &learners[i];
        printf("%-5d %-20s %-12s %-12s %6d %6d %6d %-8s\n", l->id, l->name, l->phone,
               courseNames[l->course], l->fee, l->paid, l->fee - l->paid, testText(l->test));
    }
}

static void viewBookings(void) {
    printf("\n--- All Bookings ---\n");
    if (bookingCount == 0) { printf("No bookings yet.\n"); return; }
    printf("%-8s %-5s %-12s %-6s\n", "Learner", "Car", "Date", "Time");
    for (int i = 0; i < bookingCount; i++)
        printf("%-8d %-5d %-12s %-6s\n", bookings[i].learnerId, bookings[i].car,
               bookings[i].date, slotTimes[bookings[i].slot - 1]);
}

/* ---------- main menu ---------- */

int main(void) {
    loadData();

    for (;;) {
        printf("\n==============================\n");
        printf("   DRIVING SCHOOL MANAGER\n");
        printf("==============================\n");
        printf(" 1. Enrol learner\n");
        printf(" 2. Book practice slot\n");
        printf(" 3. Record fee payment\n");
        printf(" 4. Record test result\n");
        printf(" 5. List learners who passed\n");
        printf(" 6. View all learners\n");
        printf(" 7. View all bookings\n");
        printf(" 0. Exit\n");

        int choice = readInt("Choose option: ");
        switch (choice) {
            case 1: enrolLearner();  break;
            case 2: bookSlot();      break;
            case 3: recordPayment(); break;
            case 4: recordTest();    break;
            case 5: listPassed();    break;
            case 6: viewLearners();  break;
            case 7: viewBookings();  break;
            case 0: saveData(); printf("Goodbye!\n"); return 0;
            default: printf("Invalid option. Try again.\n");
        }
    }
}
