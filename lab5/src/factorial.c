#include <getopt.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct FactorialArgs {
    uint64_t begin; //нач. число диапазона
    uint64_t end;   //кон. число диапазона
    uint64_t mod;   //модуль
};


uint64_t total_result = 1;
//мьютекс для синх. доступа потоков
pthread_mutex_t mut = PTHREAD_MUTEX_INITIALIZER;


void *ThreadFactorial(void *arg) {
    struct FactorialArgs *f_arg = (struct FactorialArgs *)arg;
    //лок. переменная для потока
    uint64_t local_res = 1;

    for (uint64_t i = f_arg->begin; i <= f_arg->end; i++) {
        local_res = (local_res * (i % f_arg->mod)) % f_arg->mod;
    }

    //блокируем мьютекс перед изменением общей переменной
    pthread_mutex_lock(&mut);
    total_result = (total_result * local_res) % f_arg->mod;
    //освобождаем мьютекс
    pthread_mutex_unlock(&mut);

    return NULL;
}

int main(int argc, char **argv) {
    int k = -1;          
    int pnum = -1;       
    uint64_t mod = 0;    
    //принимаем аргументы ком. строки
    while (true) {
        static struct option options[] = {
            {"k", required_argument, 0, 'k'},
            {"pnum", required_argument, 0, 'p'},
            {"mod", required_argument, 0, 'm'},
            {0, 0, 0, 0}
        };

        int option_index = 0;
        int c = getopt_long(argc, argv, "k:", options, &option_index);

        if (c == -1) break;

        switch (c) {
            case 'k':
                k = atoi(optarg);
                break;
            case 'p':
                pnum = atoi(optarg);
                break;
            case 'm':
                mod = strtoull(optarg, NULL, 10);
                break;
            case '?':
                break;
            default:
                printf("getopt returned character code 0%o?\n", c);
        }
    }

    if (k < 0 || pnum <= 0 || mod == 0) {
        printf("Usage: %s -k <num> --pnum=<num> --mod=<num>\n", argv[0]);
        return 1;
    }

    if (mod == 1) {
        printf("%d! mod 1 = 0\n", k);
        return 0;
    }

    if (k == 0) {
        printf("0! mod %lu = 1\n", mod);
        return 0;
    }

    if (pnum > k) {
        pnum = k;
    }

    pthread_t *threads = malloc(sizeof(pthread_t) * pnum);
    struct FactorialArgs *args = malloc(sizeof(struct FactorialArgs) * pnum);

    //размер базового блока множителей на один поток
    uint64_t chunk_size = k / pnum;
    //остаток от деления равномерно распределим по +1 элементу
    uint64_t remainder = k % pnum;
    uint64_t current = 1; //множитель с которого начнётся следующий диапазон

    //создаём и запускаем потоки
    for (int i = 0; i < pnum; i++) {
        uint64_t step = chunk_size + (i < (int)remainder ? 1 : 0);
        args[i].begin = current;
        args[i].end = current + step - 1;
        args[i].mod = mod;
        current += step;

        //запускаем поток передаем ему ThreadFactorial и адрес его структуры args[i]
        if (pthread_create(&threads[i], NULL, ThreadFactorial, (void *)&args[i]) != 0) {
            perror("pthread_create failed");
            return 1;
        }
    }

    //главный поток дожидается завершения работы каждого дочернего
    for (int i = 0; i < pnum; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            perror("pthread_join failed");
            return 1;
        }
    }

    printf("%d! mod %lu = %lu\n", k, mod, total_result);

    free(threads);
    free(args);
    pthread_mutex_destroy(&mut);

    return 0;
}