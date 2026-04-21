
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NAME_LEN 64
#define MAX_NOTES 256

/* ---------- Data structures ---------- */

typedef struct {
    int id;
    char name[NAME_LEN];
    int age;
    char gender[16];
    char contact[32];
    char address[128];
} Patient;

typedef struct {
    int id;
    char name[NAME_LEN];
    char role[32];
    char contact[32];
} Staff;

typedef struct {
    int id;
    char type[32]; /* e.g., "General", "ICU", "Operation" */
    int number;    /* room number */
    int capacity;  /* beds */
    int occupied;  /* 0/1 - simplified */
} Room;

typedef struct {
    int id;
    int patient_id;
    int staff_id;    /* doctor in charge (optional) */
    int room_id;     /* room assigned */
    char datetime[32]; /* simple datetime string */
    char notes[MAX_NOTES];
} Appointment;

/* ---------- File names ---------- */

const char *PATIENT_FILE = "patients.dat";
const char *STAFF_FILE   = "staff.dat";
const char *ROOM_FILE    = "rooms.dat";
const char *APPT_FILE    = "appts.dat";

/* ---------- Utility helpers ---------- */

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void read_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
    } else {
        /* fgets failed, ensure string is empty */
        if (size > 0) buf[0] = '\0';
    }
}

/* Returns next id for any record type by scanning file and returning max+1 */
int next_id(const char *filename, size_t recsize) {
    FILE *f = fopen(filename, "rb");
    if (!f) return 1;
    int maxid = 0;
    char *buf = malloc(recsize);
    while (fread(buf, recsize, 1, f) == 1) {
        int id = *((int *)buf); /* id is first field in structs */
        if (id > maxid) maxid = id;
    }
    free(buf);
    fclose(f);
    return maxid + 1;
}

/* ---------- Patients ---------- */

void add_patient() {
    Patient p;
    p.id = next_id(PATIENT_FILE, sizeof(Patient));
    printf("Adding new patient (ID %d)\n", p.id);
    printf("Name: "); read_line(p.name, NAME_LEN);
    printf("Age: "); scanf("%d", &p.age); clear_input_buffer();
    printf("Gender: "); read_line(p.gender, sizeof(p.gender));
    printf("Contact: "); read_line(p.contact, sizeof(p.contact));
    printf("Address: "); read_line(p.address, sizeof(p.address));

    FILE *f = fopen(PATIENT_FILE, "ab");
    if (!f) { perror("Unable to open patient file"); return; }
    fwrite(&p, sizeof(Patient), 1, f);
    fclose(f);
    printf("Patient added.\n");
}

void list_patients() {
    FILE *f = fopen(PATIENT_FILE, "rb");
    if (!f) { printf("No patients found.\n"); return; }
    Patient p;
    printf("Patients:\n");
    printf("ID\tName\tAge\tGender\tContact\n");
    while (fread(&p, sizeof(Patient), 1, f) == 1) {
        printf("%d\t%s\t%d\t%s\t%s\n", p.id, p.name, p.age, p.gender, p.contact);
    }
    fclose(f);
}

Patient *find_patient_by_id(int id) {
    FILE *f = fopen(PATIENT_FILE, "rb");
    if (!f) return NULL;
    Patient *p = malloc(sizeof(Patient));
    while (fread(p, sizeof(Patient), 1, f) == 1) {
        if (p->id == id) { fclose(f); return p; }
    }
    free(p);
    fclose(f);
    return NULL;
}

void search_patient() {
    int id;
    printf("Enter patient ID to search: "); scanf("%d", &id); clear_input_buffer();
    Patient *p = find_patient_by_id(id);
    if (!p) { printf("Patient with ID %d not found.\n", id); return; }
    printf("Patient details:\n");
    printf("ID: %d\nName: %s\nAge: %d\nGender: %s\nContact: %s\nAddress: %s\n",
           p->id, p->name, p->age, p->gender, p->contact, p->address);
    free(p);
}

void delete_patient() {
    int id;
    printf("Enter patient ID to delete: "); scanf("%d", &id); clear_input_buffer();
    FILE *f = fopen(PATIENT_FILE, "rb");
    if (!f) { printf("No patients stored.\n"); return; }
    FILE *tmp = fopen("tmp.dat", "wb");
    Patient p;
    int found = 0;
    while (fread(&p, sizeof(Patient), 1, f) == 1) {
        if (p.id == id) { found = 1; continue; }
        fwrite(&p, sizeof(Patient), 1, tmp);
    }
    fclose(f); fclose(tmp);
    if (found) {
        remove(PATIENT_FILE);
        rename("tmp.dat", PATIENT_FILE);
        printf("Patient %d deleted.\n", id);
    } else {
        remove("tmp.dat");
        printf("Patient not found.\n");
    }
}

/* ---------- Staff ---------- */

void add_staff() {
    Staff s;
    s.id = next_id(STAFF_FILE, sizeof(Staff));
    printf("Adding staff (ID %d)\n", s.id);
    printf("Name: "); read_line(s.name, NAME_LEN);
    printf("Role (Doctor/Nurse/Admin/...): "); read_line(s.role, sizeof(s.role));
    printf("Contact: "); read_line(s.contact, sizeof(s.contact));

    FILE *f = fopen(STAFF_FILE, "ab");
    if (!f) { perror("Unable to open staff file"); return; }
    fwrite(&s, sizeof(Staff), 1, f);
    fclose(f);
    printf("Staff added.\n");
}

void list_staff() {
    FILE *f = fopen(STAFF_FILE, "rb");
    if (!f) { printf("No staff found.\n"); return; }
    Staff s;
    printf("Staff:\n");
    printf("ID\tName\tRole\tContact\n");
    while (fread(&s, sizeof(Staff), 1, f) == 1) {
        printf("%d\t%s\t%s\t%s\n", s.id, s.name, s.role, s.contact);
    }
    fclose(f);
}

/* ---------- Rooms ---------- */

void add_room() {
    Room r;
    r.id = next_id(ROOM_FILE, sizeof(Room));
    printf("Add Room (ID %d)\n", r.id);
    printf("Room Number (int): "); scanf("%d", &r.number); clear_input_buffer();
    printf("Type (General/ICU/Operation/etc): "); read_line(r.type, sizeof(r.type));
    printf("Capacity (beds): "); scanf("%d", &r.capacity); clear_input_buffer();
    r.occupied = 0;

    FILE *f = fopen(ROOM_FILE, "ab");
    if (!f) { perror("Unable to open room file"); return; }
    fwrite(&r, sizeof(Room), 1, f);
    fclose(f);
    printf("Room added.\n");
}

void list_rooms() {
    FILE *f = fopen(ROOM_FILE, "rb");
    if (!f) { printf("No rooms found.\n"); return; }
    Room r;
    printf("Rooms:\n");
    printf("ID\tNumber\tType\tCapacity\tOccupied\n");
    while (fread(&r, sizeof(Room), 1, f) == 1) {
        printf("%d\t%d\t%s\t%d\t\t%d\n", r.id, r.number, r.type, r.capacity, r.occupied);
    }
    fclose(f);
}

Room *find_room_by_id(int id) {
    FILE *f = fopen(ROOM_FILE, "rb");
    if (!f) return NULL;
    Room *r = malloc(sizeof(Room));
    while (fread(r, sizeof(Room), 1, f) == 1) {
        if (r->id == id) { fclose(f); return r; }
    }
    free(r);
    fclose(f);
    return NULL;
}

/* ---------- Appointments ---------- */

int appointment_conflicts(int room_id, const char *datetime) {
    /* Very simple conflict check: same datetime & room => conflict */
    FILE *f = fopen(APPT_FILE, "rb");
    if (!f) return 0;
    Appointment a;
    while (fread(&a, sizeof(Appointment), 1, f) == 1) {
        if (a.room_id == room_id && strcmp(a.datetime, datetime) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

void schedule_appointment() {
    Appointment a;
    a.id = next_id(APPT_FILE, sizeof(Appointment));
    printf("Scheduling appointment (ID %d)\n", a.id);

    printf("Patient ID: "); scanf("%d", &a.patient_id); clear_input_buffer();
    Patient *p = find_patient_by_id(a.patient_id);
    if (!p) { printf("Patient not found. Aborting.\n"); return; }
    free(p);

    printf("Staff ID (doctor) [enter 0 if none]: "); scanf("%d", &a.staff_id); clear_input_buffer();
    if (a.staff_id != 0) {
        FILE *sf = fopen(STAFF_FILE, "rb");
        int found = 0;
        Staff s;
        if (sf) {
            while (fread(&s, sizeof(Staff), 1, sf) == 1) {
                if (s.id == a.staff_id) { found = 1; break; }
            }
            fclose(sf);
        }
        if (!found) { printf("Staff ID not found. Continue with staff_id=0.\n"); a.staff_id = 0; }
    }

    printf("Room ID: "); scanf("%d", &a.room_id); clear_input_buffer();
    Room *r = find_room_by_id(a.room_id);
    if (!r) { printf("Room not found. Aborting.\n"); return; }
    free(r);

    printf("Datetime (YYYY-MM-DD HH:MM) : "); read_line(a.datetime, sizeof(a.datetime));

    if (appointment_conflicts(a.room_id, a.datetime)) {
        printf("Conflict: that room is already booked at that datetime.\n");
        return;
    }

    printf("Notes (short): "); read_line(a.notes, MAX_NOTES);

    FILE *f = fopen(APPT_FILE, "ab");
    if (!f) { perror("Unable to open appointments file"); return; }
    fwrite(&a, sizeof(Appointment), 1, f);
    fclose(f);
    printf("Appointment scheduled.\n");
}

void list_appointments() {
    FILE *f = fopen(APPT_FILE, "rb");
    if (!f) { printf("No appointments.\n"); return; }
    Appointment a;
    printf("Appointments:\n");
    printf("ID\tPatientID\tStaffID\tRoomID\tDatetime\n");
    while (fread(&a, sizeof(Appointment), 1, f) == 1) {
        printf("%d\t%d\t\t%d\t%d\t%s\n", a.id, a.patient_id, a.staff_id, a.room_id, a.datetime);
    }
    fclose(f);
}

/* ---------- Invoices ---------- */

void generate_invoice() {
    int pid;
    printf("Enter patient ID for invoice: "); scanf("%d", &pid); clear_input_buffer();
    Patient *p = find_patient_by_id(pid);
    if (!p) { printf("Patient not found.\n"); return; }

    double total = 0.0;
    printf("Generating invoice for %s (ID %d)\n", p->name, p->id);
    printf("Enter line items. To finish, enter empty description.\n");

    while (1) {
        char desc[128];
        printf("Service description: "); read_line(desc, sizeof(desc));
        if (strlen(desc) == 0) break;
        double price;
        printf("Price: "); scanf("%lf", &price); clear_input_buffer();
        printf("Quantity: "); int qty; scanf("%d", &qty); clear_input_buffer();
        double line = price * qty;
        total += line;
        printf("Added: %s x%d = %.2f\n", desc, qty, line);
    }

    /* Simple invoice display */
    time_t now = time(NULL);
    printf("\n------ Invoice ------\n");
    printf("Date: %s", ctime(&now));
    printf("Patient: %s (ID %d)\n", p->name, p->id);
    printf("Total amount due: %.2f\n", total);
    printf("---------------------\n");

    free(p);
}

/* ---------- Simple menus ---------- */

void patient_menu() {
    int choice;
    do {
        printf("\n--- Patients Menu ---\n");
        printf("1) Add patient\n2) List patients\n3) Search patient\n4) Delete patient\n0) Back\nChoice: ");
        scanf("%d", &choice); clear_input_buffer();
        switch(choice) {
            case 1: add_patient(); break;
            case 2: list_patients(); break;
            case 3: search_patient(); break;
            case 4: delete_patient(); break;
            case 0: break;
            default: printf("Invalid.\n");
        }
    } while (choice != 0);
}

void staff_menu() {
    int choice;
    do {
        printf("\n--- Staff Menu ---\n");
        printf("1) Add staff\n2) List staff\n0) Back\nChoice: ");
        scanf("%d", &choice); clear_input_buffer();
        switch(choice) {
            case 1: add_staff(); break;
            case 2: list_staff(); break;
            case 0: break;
            default: printf("Invalid.\n");
        }
    } while (choice != 0);
}

void room_menu() {
    int choice;
    do {
        printf("\n--- Rooms Menu ---\n");
        printf("1) Add room\n2) List rooms\n0) Back\nChoice: ");
        scanf("%d", &choice); clear_input_buffer();
        switch(choice) {
            case 1: add_room(); break;
            case 2: list_rooms(); break;
            case 0: break;
            default: printf("Invalid.\n");
        }
    } while (choice != 0);
}

void appointment_menu() {
    int choice;
    do {
        printf("\n--- Appointments Menu ---\n");
        printf("1) Schedule appointment\n2) List appointments\n0) Back\nChoice: ");
        scanf("%d", &choice); clear_input_buffer();
        switch(choice) {
            case 1: schedule_appointment(); break;
            case 2: list_appointments(); break;
            case 0: break;
            default: printf("Invalid.\n");
        }
    } while (choice != 0);
}

void main_menu() {
    int choice;
    do {
        printf("\n=== Hospital Management System ===\n");
        printf("1) Patients\n2) Staff\n3) Rooms\n4) Appointments\n5) Generate Invoice\n0) Exit\nChoice: ");
        scanf("%d", &choice); clear_input_buffer();
        switch(choice) {
            case 1: patient_menu(); break;
            case 2: staff_menu(); break;
            case 3: room_menu(); break;
            case 4: appointment_menu(); break;
            case 5: generate_invoice(); break;
            case 0: printf("Exiting. Goodbye.\n"); break;
            default: printf("Invalid.\n");
        }
    } while (choice != 0);
}

/* ---------- Entry ---------- */

int main() {
    printf("Simple Hospital Management System (console)\n");
    main_menu();
    return 0;
}