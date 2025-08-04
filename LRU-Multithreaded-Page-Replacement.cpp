#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>

#define FRAME_COUNT 3  

pthread_mutex_t lock;

typedef struct {
    int *pages;
    int *times;
    int size;
    int capacity;
    int page_faults;
} LRUCache;

LRUCache* init_cache(int capacity) {
    LRUCache *cache = (LRUCache *)malloc(sizeof(LRUCache));
    cache->pages = (int *)malloc(capacity * sizeof(int));
    cache->times = (int *)malloc(capacity * sizeof(int));
    cache->size = 0;
    cache->capacity = capacity;
    cache->page_faults = 0;
    return cache;
}

void access_page(LRUCache *cache, int page, int time) {
    pthread_mutex_lock(&lock);
    
    printf("Accessing page %d\n", page);
    
    int found_index = -1;
    for (int i = 0; i < cache->size; i++) {
        if (cache->pages[i] == page) {
            found_index = i;
            break;
        }
    }

    if (found_index == -1) {
        cache->page_faults++;
        if (cache->size < cache->capacity) {
            cache->pages[cache->size] = page;
            cache->times[cache->size] = time;
            cache->size++;
        } else {
            int lru_index = 0;
            for (int i = 1; i < cache->size; i++) {
                if (cache->times[i] < cache->times[lru_index]) {
                    lru_index = i;
                }
            }
            cache->pages[lru_index] = page;
            cache->times[lru_index] = time;
        }
        printf("Page fault occurred! Adding page %d to cache.\n", page);
    } else {
        cache->times[found_index] = time;
        printf("Page %d found in cache.\n", page);
    }

    printf("Current cache state: ");
    for (int i = 0; i < cache->size; i++) {
        printf("Page %d ", cache->pages[i]);
    }
    printf("\n");

    pthread_mutex_unlock(&lock);
}

void* simulate_access(void *arg) {
    LRUCache *cache = (LRUCache *)arg;
    int pages[] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    int time = 0;

    for (int i = 0; i < sizeof(pages)/sizeof(pages[0]); i++) {
        access_page(cache, pages[i], time);
        time++;
        sleep(1);
    }
    return NULL;
}

void print_cache(LRUCache *cache) {
    printf("Final cache state:\n");
    for (int i = 0; i < cache->size; i++) {
        printf("Page: %d\n", cache->pages[i]);
    }
    printf("Total page faults: %d\n", cache->page_faults);
}

int main() {
    pthread_mutex_init(&lock, NULL);

    LRUCache *cache = init_cache(FRAME_COUNT);

    pthread_t threads[3];
    for (int i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL, simulate_access, (void *)cache);
    }

    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    print_cache(cache);

    pthread_mutex_destroy(&lock);
    free(cache->pages);
    free(cache->times);
    free(cache);
    return 0;
}