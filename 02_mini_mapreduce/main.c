#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define TEXT_SIZE 5000000
#define NUM_THREADS 4
#define WORD_BUCKETS 1024

typedef struct {
    char word[32];
    long count;
} WordCount;

typedef struct {
    char* text;
    long start;
    long end;
    WordCount local_map[WORD_BUCKETS];
} ThreadData;

unsigned int hash(const char* str) {
    unsigned int h = 5381;
    while (*str)
        h = ((h << 5) + h) + *str++;
    return h % WORD_BUCKETS;
}

void local_insert(WordCount* map, const char* word) {
    unsigned int h = hash(word);

    if (map[h].count == 0) {
        strcpy(map[h].word, word);
        map[h].count = 1;
    } else if (strcmp(map[h].word, word) == 0) {
        map[h].count++;
    }
}

void* map_phase(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    char word[32];
    int idx = 0;

    for (long i = data->start; i < data->end; i++) {
        char c = data->text[i];

        if (c == ' ') {
            if (idx > 0) {
                word[idx] = '\0';
                local_insert(data->local_map, word);
                idx = 0;
            }
        } else {
            if (idx < 31)
                word[idx++] = c;
        }
    }

    return NULL;
}

int main() {

    char* text = malloc(TEXT_SIZE);

    // Generate synthetic text
    const char* sample_words[] = {"cloud", "data", "system", "thread", "map"};
    int word_count = 5;

    long pos = 0;
    while (pos < TEXT_SIZE - 10) {
        const char* w = sample_words[rand() % word_count];
        int len = strlen(w);
        memcpy(&text[pos], w, len);
        pos += len;
        text[pos++] = ' ';
    }

    pthread_t threads[NUM_THREADS];
    ThreadData thread_data[NUM_THREADS];

    long chunk = TEXT_SIZE / NUM_THREADS;

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_data[i].text = text;
        thread_data[i].start = i * chunk;
        thread_data[i].end = (i == NUM_THREADS - 1) ? TEXT_SIZE : (i + 1) * chunk;

        memset(thread_data[i].local_map, 0, sizeof(thread_data[i].local_map));
        pthread_create(&threads[i], NULL, map_phase, &thread_data[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    // Reduce phase
    WordCount global_map[WORD_BUCKETS] = {0};

    for (int t = 0; t < NUM_THREADS; t++) {
        for (int i = 0; i < WORD_BUCKETS; i++) {
            if (thread_data[t].local_map[i].count > 0) {
                local_insert(global_map,
                             thread_data[t].local_map[i].word);
                global_map[hash(thread_data[t].local_map[i].word)].count +=
                    thread_data[t].local_map[i].count - 1;
            }
        }
    }

    printf("Final Word Counts:\n");
    for (int i = 0; i < WORD_BUCKETS; i++) {
        if (global_map[i].count > 0)
            printf("%s: %ld\n",
                   global_map[i].word,
                   global_map[i].count);
    }

    free(text);
    return 0;
}
