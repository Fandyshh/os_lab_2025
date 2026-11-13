#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

void *Thread1Func(void *arg) {
    (void)arg;

    printf("[Поток 1] Пытается захватить mutex1\n");
    pthread_mutex_lock(&mutex1);
    printf("[Поток 1] Захватил mutex1. Выполняет работу\n");

    //пауза чтобы Поток 2 успел захватить mutex2
    sleep(1);

    printf("[Поток 1] Пытается захватить mutex2\n");
    pthread_mutex_lock(&mutex2);

    //сюда код никогда не дойдёт
    printf("[Поток 1] Захватил mutex2\n");
    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);

    return NULL;
}

void *Thread2Func(void *arg) {
    (void)arg;

    printf("[Поток 2] Пытается захватить mutex2\n");
    pthread_mutex_lock(&mutex2);
    printf("[Поток 2] Захватил mutex2. Выполняет работу\n");

    //пауза чтобы Поток 1 успел захватить mutex1
    sleep(1);

    printf("[Поток 2] Пытается захватить mutex1\n");
    pthread_mutex_lock(&mutex1);

    //сюда код никогда не дойдёт
    printf("[Поток 2] Захватил mutex1\n");
    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);

    return NULL;
}

int main(void) {
    pthread_t thread1, thread2;

    if (pthread_create(&thread1, NULL, Thread1Func, NULL) != 0) {
        perror("pthread_create thread1");
        return 1;
    }

    if (pthread_create(&thread2, NULL, Thread2Func, NULL) != 0) {
        perror("pthread_create thread2");
        return 1;
    }

    //главный поток будет бесконечно ждать завершения обоих потоков
    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    printf("Программа завершена\n");

    pthread_mutex_destroy(&mutex1);
    pthread_mutex_destroy(&mutex2);

    return 0;
}