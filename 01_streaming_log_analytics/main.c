#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define QUEUE_SIZE 10000
#define NUM_PRODUCERS 4
#define RUN_SECONDS 10

typedef struct {
    long timestamp;
    int latency_ms;
    int status;
} LogEntry;

LogEntry queue[QUEUE_SIZE];
int head = 0;
int tail = 0;
int count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

int running = 1;

void enqueue(LogEntry entry) {
    pthread_mutex_lock(&mutex);

    while (count == QUEUE_SIZE)
        pthread_cond_wait(&not_full, &mutex);

    queue[tail] = entry;
    tail = (tail + 1) % QUEUE_SIZE;
    count++;

    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

LogEntry dequeue() {
    pthread_mutex_lock(&mutex);

    while (count == 0 && running)
        pthread_cond_wait(&not_empty, &mutex);

    LogEntry entry = queue[head];
    head = (head + 1) % QUEUE_SIZE;
    count--;

    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);

    return entry;
}

void* producer(void* arg) {
    while (running) {
        LogEntry entry;
        entry.timestamp = time(NULL);
        entry.latency_ms = rand() % 500;
        entry.status = (rand() % 100 < 95) ? 200 : 500;

        enqueue(entry);
    }
    return NULL;
}

void* consumer(void* arg) {

    long total_requests = 0;
    long error_count = 0;
    long total_latency = 0;

    time_t start_time = time(NULL);

    while (running || count > 0) {

        LogEntry entry = dequeue();

        total_requests++;
        total_latency += entry.latency_ms;

        if (entry.status != 200)
            error_count++;

        if (time(NULL) - start_time >= 1) {
            double avg_latency = (double)total_latency / total_requests;
            double error_rate = (double)error_count / total_requests * 100.0;

            printf("Throughput: %ld req | Avg Latency: %.2f ms | Error Rate: %.2f%%\n",
                   total_requests, avg_latency, error_rate);

            total_requests = 0;
            error_count = 0;
            total_latency = 0;
            start_time = time(NULL);
        }
    }

    return NULL;
}

int main() {

    srand(time(NULL));

    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumer_thread;

    pthread_create(&consumer_thread, NULL, consumer, NULL);

    for (int i = 0; i < NUM_PRODUCERS; i++)
        pthread_create(&producers[i], NULL, producer, NULL);

    sleep(RUN_SECONDS);
    running = 0;

    for (int i = 0; i < NUM_PRODUCERS; i++)
        pthread_join(producers[i], NULL);

    pthread_cond_broadcast(&not_empty);
    pthread_join(consumer_thread, NULL);

    printf("Finished.\n");
    return 0;
}
