#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME_LEN 50
#define MAX_DEPT_LEN 30


typedef struct {
    int ward_id;
    int capacity;
    int occupied_beds;
    char department[MAX_DEPT_LEN];
} Ward;

typedef struct {
    char name[MAX_NAME_LEN];
    int age;
    int severity;  
    int ward_assigned;  
} Patient;

typedef struct {
    Ward *wards;
    int ward_count;
    Patient *patients;
    int patient_count;
    int patient_capacity;
} HospitalSystem;



HospitalSystem* init_system(int initial_ward_count);
void add_ward(HospitalSystem *sys, int id, int capacity, const char *dept);
void admit_patient(HospitalSystem *sys, const char *name, int age, int severity, const char *dept);
void discharge_patient(HospitalSystem *sys, const char *name);
void display_occupancy_report(const HospitalSystem *sys);
void display_department_stats(const HospitalSystem *sys);
void free_system(HospitalSystem *sys);


int main() {
   
    HospitalSystem *hospital = init_system(4);

    
    add_ward(hospital, 101, 2, "Cardiology");
    add_ward(hospital, 102, 3, "General");
    add_ward(hospital, 103, 1, "ICU");

    
    printf("--- Admissions ---\n");
    admit_patient(hospital, "Alice", 45, 3, "Cardiology");
    admit_patient(hospital, "Bob", 62, 5, "Cardiology");
    
    
    admit_patient(hospital, "Charlie", 70, 8, "Cardiology"); 

    
    admit_patient(hospital, "David", 30, 2, "General");
    admit_patient(hospital, "Emma", 22, 1, "General");

   
    display_occupancy_report(hospital);
    display_department_stats(hospital);

    
    printf("\n--- Discharges ---\n");
    discharge_patient(hospital, "Bob");

   
    display_occupancy_report(hospital);

   
    free_system(hospital);
    return 0;
}



HospitalSystem* init_system(int initial_ward_count) {
    HospitalSystem *sys = (HospitalSystem*)malloc(sizeof(HospitalSystem));
    if (!sys) {
        perror("Allocation failed");
        exit(EXIT_FAILURE);
    }
    sys->ward_count = 0;
    sys->wards = (Ward*)malloc(sizeof(Ward) * initial_ward_count);

    sys->patient_count = 0;
    sys->patient_capacity = 5;
    sys->patients = (Patient*)malloc(sizeof(Patient) * sys->patient_capacity);

    return sys;
}

void add_ward(HospitalSystem *sys, int id, int capacity, const char *dept) {
    Ward *w = &sys->wards[sys->ward_count++];
    w->ward_id = id;
    w->capacity = capacity;
    w->occupied_beds = 0;
    strncpy(w->department, dept, MAX_DEPT_LEN - 1);
    w->department[MAX_DEPT_LEN - 1] = '\0';
}

void admit_patient(HospitalSystem *sys, const char *name, int age, int severity, const char *dept) {
    // Expand patient list dynamically if needed
    if (sys->patient_count == sys->patient_capacity) {
        sys->patient_capacity *= 2;
        sys->patients = (Patient*)realloc(sys->patients, sizeof(Patient) * sys->patient_capacity);
    }

    
    Ward *target_ward = NULL;
    for (int i = 0; i < sys->ward_count; i++) {
        if (strcmp(sys->wards[i].department, dept) == 0 &&
            sys->wards[i].occupied_beds < sys->wards[i].capacity) {
            target_ward = &sys->wards[i];
            break;
        }
    }

    if (target_ward != NULL) {
        
        Patient *p = &sys->patients[sys->patient_count++];
        strncpy(p->name, name, MAX_NAME_LEN - 1);
        p->name[MAX_NAME_LEN - 1] = '\0';
        p->age = age;
        p->severity = severity;
        p->ward_assigned = target_ward->ward_id;
        target_ward->occupied_beds++;

        printf("[SUCCESS] Admitted %s (Severity %d) to Ward %d [%s]\n",
               name, severity, target_ward->ward_id, dept);
        return;
    }

   
    int lowest_idx = -1;
    int min_severity = severity;

    for (int i = 0; i < sys->patient_count; i++) {
        if (sys->patients[i].ward_assigned != -1) {
            // Find which ward they are in
            for (int w = 0; w < sys->ward_count; w++) {
                if (sys->wards[w].ward_id == sys->patients[i].ward_assigned &&
                    strcmp(sys->wards[w].department, dept) == 0) {
                    if (sys->patients[i].severity < min_severity) {
                        min_severity = sys->patients[i].severity;
                        lowest_idx = i;
                    }
                }
            }
        }
    }

    if (lowest_idx != -1) {
        
        int reallocated_ward = sys->patients[lowest_idx].ward_assigned;
        printf("[PREEMPTION] %s (Severity %d) replaces %s (Severity %d) in Ward %d\n",
               name, severity, sys->patients[lowest_idx].name, sys->patients[lowest_idx].severity, reallocated_ward);

        sys->patients[lowest_idx].ward_assigned = -1; // Unassigned / waitlisted

        Patient *p = &sys->patients[sys->patient_count++];
        strncpy(p->name, name, MAX_NAME_LEN - 1);
        p->name[MAX_NAME_LEN - 1] = '\0';
        p->age = age;
        p->severity = severity;
        p->ward_assigned = reallocated_ward;
    } else {
        printf("[DENIED] No beds in %s. Patient %s has lower/equal priority than current occupants.\n",
               dept, name);
    }
}

void discharge_patient(HospitalSystem *sys, const char *name) {
    int found = 0;
    for (int i = 0; i < sys->patient_count; i++) {
        if (strcmp(sys->patients[i].name, name) == 0 && sys->patients[i].ward_assigned != -1) {
            int wid = sys->patients[i].ward_assigned;
            sys->patients[i].ward_assigned = -1;

            
            for (int w = 0; w < sys->ward_count; w++) {
                if (sys->wards[w].ward_id == wid) {
                    sys->wards[w].occupied_beds--;
                    break;
                }
            }
            printf("[DISCHARGED] Patient %s discharged from Ward %d.\n", name, wid);
            found = 1;
            break;
        }
    }
    if (!found) {
        printf("[NOT FOUND] Active patient %s not found in any ward.\n", name);
    }
}

void display_occupancy_report(const HospitalSystem *sys) {
    printf("\n================ WARD OCCUPANCY REPORT ================\n");
    printf("%-8s | %-15s | %-8s | %-8s | %-8s\n", "Ward ID", "Department", "Capacity", "Occupied", "Vacant");
    printf("-------------------------------------------------------\n");
    for (int i = 0; i < sys->ward_count; i++) {
        int vacant = sys->wards[i].capacity - sys->wards[i].occupied_beds;
        printf("%-8d | %-15s | %-8d | %-8d | %-8d\n",
               sys->wards[i].ward_id,
               sys->wards[i].department,
               sys->wards[i].capacity,
               sys->wards[i].occupied_beds,
               vacant);
    }
    printf("=======================================================\n");
}

void display_department_stats(const HospitalSystem *sys) {
    printf("\n============== DEPARTMENT STATISTICS ==============\n");
    printf("%-15s | %-12s | %-12s | %-10s\n", "Department", "Total Beds", "Occupied", "Occupancy %%");
    printf("---------------------------------------------------\n");

    
    char visited[10][MAX_DEPT_LEN];
    int v_count = 0;

    for (int i = 0; i < sys->ward_count; i++) {
        int seen = 0;
        for (int v = 0; v < v_count; v++) {
            if (strcmp(visited[v], sys->wards[i].department) == 0) {
                seen = 1;
                break;
            }
        }
        if (seen) continue;

        strncpy(visited[v_count++], sys->wards[i].department, MAX_DEPT_LEN);

        int total_beds = 0;
        int occupied = 0;

        for (int j = 0; j < sys->ward_count; j++) {
            if (strcmp(sys->wards[j].department, sys->wards[i].department) == 0) {
                total_beds += sys->wards[j].capacity;
                occupied += sys->wards[j].occupied_beds;
            }
        }

        double rate = (total_beds > 0) ? ((double)occupied / total_beds) * 100.0 : 0.0;
        printf("%-15s | %-12d | %-12d | %-9.1f%%\n",
               sys->wards[i].department, total_beds, occupied, rate);
    }
    printf("===================================================\n");
}

void free_system(HospitalSystem *sys) {
    if (sys) {
        free(sys->wards);
        free(sys->patients);
        free(sys);
    }
}
