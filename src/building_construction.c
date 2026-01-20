#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <sys/file.h>
#include <time.h>
#include <string.h>

#define FLOORS 10
#define APARTMENTS_PER_FLOOR 4
#define ENGINEERS_COUNT 2
#define STRIKE_PROBABILITY 10

pthread_mutex_t crane_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t plumbing_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t strike_mutex = PTHREAD_MUTEX_INITIALIZER;

sem_t engineer_approval;
sem_t material_supply;

int foundation_laid = 0;
int strike_status = 0;
int total_strikes = 0;

typedef struct {
    int floor_no;
    int apartment_no_global;
    int apartment_no_floor;
    pthread_mutex_t* electrical_mutex;
} ApartmentInfo;

void log_write(const char* message, int floor_no, int apartment_no) {
    pthread_mutex_lock(&log_mutex);
    
    FILE* logfile = fopen("logs/construction_log.txt", "a");
    if (logfile) {
        time_t now = time(NULL);
        char* timestr = ctime(&now);
        timestr[strlen(timestr)-1] = '\0';

        flock(fileno(logfile), LOCK_EX);
        if (apartment_no > 0) {
            fprintf(logfile, "[%s] Floor %d, Apartment %d: %s\n", timestr, floor_no, apartment_no, message);
        } else {
            fprintf(logfile, "[%s] Floor %d: %s\n", timestr, floor_no, message);
        }
        flock(fileno(logfile), LOCK_UN);
        fclose(logfile);
    }
    
    pthread_mutex_unlock(&log_mutex);
}

void strike_check(const char* work_type, int floor_no, int apartment_no) {
    pthread_mutex_lock(&strike_mutex);
    
    if (rand() % 100 < STRIKE_PROBABILITY && strike_status == 0) {
        strike_status = 1;
        total_strikes++;
        int strike_duration = 2 + rand() % 4;

        printf("WORKER STRIKE STARTED! (During %s work)\n", work_type);
        printf("Strike Reason: %s\n", 
               (rand() % 3 == 0) ? "Wage increase demand" : 
               (rand() % 3 == 1) ? "Working conditions improvement" : "Overtime regulations");
        printf("Strike duration: %d seconds\n", strike_duration);

        char strike_msg[200];
        snprintf(strike_msg, sizeof(strike_msg), "Worker strike started - %s work stopped", work_type);
        log_write(strike_msg, floor_no, apartment_no);

        pthread_mutex_unlock(&strike_mutex);

        sleep(strike_duration);

        pthread_mutex_lock(&strike_mutex);
        strike_status = 0;
        printf("Strike ended, %s work continues\n", work_type);
        log_write("Strike ended, work continues", floor_no, apartment_no);
    }

    pthread_mutex_unlock(&strike_mutex);
}

void wait_for_strike() {
    while (strike_status == 1) {
        printf("Work stopped due to strike, waiting...\n");
        sleep(1);
    }
}

void lay_foundation() {
    if (foundation_laid == 0) {
        printf("Laying foundation...\n");
        
        strike_check("Foundation laying", 0, 0);
        wait_for_strike();

        sleep(2);
        foundation_laid = 1;

        printf("Foundation laid. Construction can begin.\n");
        log_write("Foundation laying completed", 0, 0);
    }
}

void* structural_construction(void* arg) {
    ApartmentInfo* info = (ApartmentInfo*)arg;

    strike_check("Structural construction", info->floor_no, info->apartment_no_global);
    wait_for_strike();

    pthread_mutex_lock(&crane_mutex);

    printf("Apartment %d (Floor %d) structural construction started\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Structural construction started", info->floor_no, info->apartment_no_global);

    sleep(2);

    wait_for_strike();

    printf("Apartment %d (Floor %d) structural construction completed\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Structural construction completed", info->floor_no, info->apartment_no_global);

    pthread_mutex_unlock(&crane_mutex);

    return NULL;
}

void* plumbing_work(void* arg) {
    ApartmentInfo* info = (ApartmentInfo*)arg;

    strike_check("Plumbing", info->floor_no, info->apartment_no_global);
    wait_for_strike();

    pthread_mutex_lock(&plumbing_mutex);

    printf("Apartment %d (Floor %d) plumbing work started\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Plumbing work started", info->floor_no, info->apartment_no_global);

    sleep(1);

    wait_for_strike();

    printf("Apartment %d (Floor %d) plumbing work completed\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Plumbing work completed", info->floor_no, info->apartment_no_global);

    pthread_mutex_unlock(&plumbing_mutex);

    return NULL;
}

void* electrical_work(void* arg) {
    ApartmentInfo* info = (ApartmentInfo*)arg;

    strike_check("Electrical work", info->floor_no, info->apartment_no_global);
    wait_for_strike();

    sem_wait(&engineer_approval);

    printf("Apartment %d (Floor %d) engineer approval obtained\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Engineer approval obtained", info->floor_no, info->apartment_no_global);

    pthread_mutex_lock(info->electrical_mutex);

    printf("Apartment %d (Floor %d) electrical work started\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Electrical work started", info->floor_no, info->apartment_no_global);

    sleep(1);

    wait_for_strike();

    printf("Apartment %d (Floor %d) electrical work completed\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Electrical work completed", info->floor_no, info->apartment_no_global);

    pthread_mutex_unlock(info->electrical_mutex);
    sem_post(&engineer_approval);

    return NULL;
}

void* plastering_work(void* arg) {
    ApartmentInfo* info = (ApartmentInfo*)arg;

    strike_check("Plastering", info->floor_no, info->apartment_no_global);
    wait_for_strike();

    sem_wait(&material_supply);

    printf("Apartment %d (Floor %d) plastering work started\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Plastering work started", info->floor_no, info->apartment_no_global);

    sleep(1);

    wait_for_strike();

    printf("Apartment %d (Floor %d) plastering work completed\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Plastering work completed", info->floor_no, info->apartment_no_global);

    sem_post(&material_supply);

    return NULL;
}

void* painting_work(void* arg) {
    ApartmentInfo* info = (ApartmentInfo*)arg;

    strike_check("Painting", info->floor_no, info->apartment_no_global);
    wait_for_strike();

    printf("Apartment %d (Floor %d) painting work started\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Painting work started", info->floor_no, info->apartment_no_global);

    sleep(1);

    wait_for_strike();

    printf("Apartment %d (Floor %d) painting work completed - Apartment ready!\n", 
           info->apartment_no_global, info->floor_no);
    log_write("Painting work completed - Apartment delivered", info->floor_no, info->apartment_no_global);

    return NULL;
}

void floor_work(int floor_no) {
    printf("\n=== FLOOR %d CONSTRUCTION STARTED ===\n", floor_no);
    log_write("Floor construction started", floor_no, 0);

    pthread_mutex_t electrical_mutex = PTHREAD_MUTEX_INITIALIZER;

    pthread_t structural_threads[APARTMENTS_PER_FLOOR];
    pthread_t plumbing_threads[APARTMENTS_PER_FLOOR];
    pthread_t electrical_threads[APARTMENTS_PER_FLOOR];
    pthread_t plastering_threads[APARTMENTS_PER_FLOOR];
    pthread_t painting_threads[APARTMENTS_PER_FLOOR];

    ApartmentInfo info[APARTMENTS_PER_FLOOR * 5];
    int info_index = 0;

    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        info[info_index].floor_no = floor_no;
        info[info_index].apartment_no_global = 1 + (floor_no - 1) * APARTMENTS_PER_FLOOR + i;
        info[info_index].apartment_no_floor = i + 1;
        info[info_index].electrical_mutex = &electrical_mutex;
        pthread_create(&structural_threads[i], NULL, structural_construction, &info[info_index]);
        info_index++;
    }
    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        pthread_join(structural_threads[i], NULL);
    }
    printf("Floor %d structural construction completed\n", floor_no);

    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        info[info_index].floor_no = floor_no;
        info[info_index].apartment_no_global = 1 + (floor_no - 1) * APARTMENTS_PER_FLOOR + i;
        info[info_index].apartment_no_floor = i + 1;
        pthread_create(&plumbing_threads[i], NULL, plumbing_work, &info[info_index]);
        info_index++;
    }
    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        pthread_join(plumbing_threads[i], NULL);
    }
    printf("Floor %d plumbing work completed\n", floor_no);

    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        info[info_index].floor_no = floor_no;
        info[info_index].apartment_no_global = 1 + (floor_no - 1) * APARTMENTS_PER_FLOOR + i;
        info[info_index].apartment_no_floor = i + 1;
        info[info_index].electrical_mutex = &electrical_mutex;
        pthread_create(&electrical_threads[i], NULL, electrical_work, &info[info_index]);
        info_index++;
    }
    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        pthread_join(electrical_threads[i], NULL);
    }
    printf("Floor %d electrical work completed\n", floor_no);

    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        info[info_index].floor_no = floor_no;
        info[info_index].apartment_no_global = 1 + (floor_no - 1) * APARTMENTS_PER_FLOOR + i;
        info[info_index].apartment_no_floor = i + 1;
        pthread_create(&plastering_threads[i], NULL, plastering_work, &info[info_index]);
        info_index++;
    }
    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        pthread_join(plastering_threads[i], NULL);
    }
    printf("Floor %d plastering work completed\n", floor_no);

    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        info[info_index].floor_no = floor_no;
        info[info_index].apartment_no_global = 1 + (floor_no - 1) * APARTMENTS_PER_FLOOR + i;
        info[info_index].apartment_no_floor = i + 1;
        pthread_create(&painting_threads[i], NULL, painting_work, &info[info_index]);
        info_index++;
    }
    for (int i = 0; i < APARTMENTS_PER_FLOOR; i++) {
        pthread_join(painting_threads[i], NULL);
    }

    printf("=== FLOOR %d FULLY COMPLETED ===\n\n", floor_no);
    log_write("Floor completed - All apartments delivered", floor_no, 0);

    pthread_mutex_destroy(&electrical_mutex);
}

int main() {
    srand(time(NULL));

    printf("10-FLOOR APARTMENT BUILDING CONSTRUCTION SIMULATION STARTING\n");
    printf("============================================================\n");

    FILE* logfile = fopen("logs/construction_log.txt", "w");
    if (logfile) {
        fprintf(logfile, "=== CONSTRUCTION START LOG ===\n");
        fprintf(logfile, "Strike system active - Probability: %d%%\n\n", STRIKE_PROBABILITY);
        fclose(logfile);
    }

    sem_t* floor_semaphores = mmap(NULL, sizeof(sem_t) * FLOORS,
                                PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    for (int i = 0; i < FLOORS; i++) {
        sem_init(&floor_semaphores[i], 1, (i == 0 ? 1 : 0));
    }

    sem_init(&engineer_approval, 1, ENGINEERS_COUNT);
    sem_init(&material_supply, 1, 3);

    lay_foundation();

    printf("\nFloor constructions starting...\n\n");

    for (int i = 0; i < FLOORS; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("Fork error");
            exit(1);
        } else if (pid == 0) {
            sem_wait(&floor_semaphores[i]);
            floor_work(i + 1);
            if (i + 1 < FLOORS) {
                sem_post(&floor_semaphores[i + 1]);
            }
            exit(0);
        }
    }

    for (int i = 0; i < FLOORS; i++) {
        wait(NULL);
    }

    printf("\nBUILDING CONSTRUCTION FULLY COMPLETED!\n");
    printf("Total: %d Floors, %d Apartments constructed.\n", FLOORS, FLOORS * APARTMENTS_PER_FLOOR);

    char final_msg[100];
    snprintf(final_msg, sizeof(final_msg), "BUILDING CONSTRUCTION COMPLETED!");
    log_write(final_msg, 0, 0);

    for (int i = 0; i < FLOORS; i++) {
        sem_destroy(&floor_semaphores[i]);
    }
    munmap(floor_semaphores, sizeof(sem_t) * FLOORS);

    sem_destroy(&engineer_approval);
    sem_destroy(&material_supply);

    pthread_mutex_destroy(&crane_mutex);
    pthread_mutex_destroy(&plumbing_mutex);
    pthread_mutex_destroy(&log_mutex);
    pthread_mutex_destroy(&strike_mutex);

    return 0;
}
