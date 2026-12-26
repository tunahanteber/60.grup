#define _POSIX_C_SOURCE 200809L
#include "buffer.h"
#include "config.h"
#include "consumer.h"
#include "deadlock.h"
#include "metrics.h"
#include "monitor.h"
#include "producer.h"
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Deney 3 dışındaki testlerde aynı iki kilidi birlikte istemeyiz.
typedef struct { Worker *worker; LockDemo *demo; } ThreadTask;

static void *start_worker(void *arg)
{
    ThreadTask *task = arg;
    Worker *w = task->worker;
    if (task->demo) {
        w->error = deadlock_probe(task->demo, w);
        if (w->error) return NULL;
    }
    return w->config->kind == 'P' ? producer_run(w) : consumer_run(w);
}

static double difference(struct timespec a, struct timespec b)
{
    return (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
}

static void usage(const char *exe)
{
    fprintf(stderr, "Kullanım:\n  %s --check configs/experiment1.txt\n"
                    "  %s --run configs/experiment1.txt [--log logs/deney1.log] [--seconds 2] [--deadlock-demo]\n",
                    exe, exe);
}

int main(int argc, char **argv)
{
    if (argc < 3 || (strcmp(argv[1], "--run") && strcmp(argv[1], "--check")) ||
        (!strcmp(argv[1], "--check") && argc != 3)) {
        usage(argv[0]); return 2;
    }
    Config cfg = {0};
    if (!config_load(argv[2], &cfg)) return 1;
    if (!strcmp(argv[1], "--check")) {
        config_print(&cfg);
        config_free(&cfg);
        puts("Yapılandırma geçerli.");
        return 0;
    }

    const char *log_name = NULL;
    double seconds = (double)cfg.duration_s;
    bool demo_enabled = false;
    for (int i = 3; i < argc; ++i) {
        if (!strcmp(argv[i], "--log") && i + 1 < argc) log_name = argv[++i];
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) {
            char *end;
            seconds = strtod(argv[++i], &end);
            if (*end || !(seconds > 0) || seconds > cfg.duration_s) {
                fprintf(stderr, "Hatalı test süresi.\n"); config_free(&cfg); return 2;
            }
        } else if (!strcmp(argv[i], "--deadlock-demo")) demo_enabled = true;
        else { usage(argv[0]); config_free(&cfg); return 2; }
    }
    if (demo_enabled) {
        WorkerConfig *one = NULL, *two = NULL;
        for (size_t i = 0; i < cfg.worker_count; ++i) {
            WorkerConfig *w = &cfg.workers[i];
            if (w->kind == 'C' && w->id == 1) one = w;
            if (w->kind == 'C' && w->id == 2) two = w;
        }
        if (!one || !two || !one->input || !two->input || !one->output || !two->output ||
            one->input != two->output || two->input != one->output ||
            one->input == two->input) {
            fprintf(stderr, "Deadlock testi için C1/C2 kilitleri ters sırada istemeli.\n");
            config_free(&cfg); return 2;
        }
    }
    FILE *log = NULL;
    if (log_name) {
        log = fopen(log_name, "w");
        if (!log) { perror(log_name); config_free(&cfg); return 1; }
        // Yoğun olay yazımını her satırda disk beklemeden tamponla.
        setvbuf(log, NULL, _IOFBF, 256 * 1024);
    }
    Buffer buffers[BUFFER_COUNT] = {0};
    for (size_t i = 0; i < BUFFER_COUNT; ++i) {
        if (!cfg.capacity[i]) continue;
        int err = buffer_init(&buffers[i], 'A' + (char)i, (size_t)cfg.capacity[i]);
        if (err) { fprintf(stderr, "Tampon açılamadı: %d\n", err); goto buffers_cleanup; }
    }
    Monitor monitor;
    int err = monitor_init(&monitor, &cfg, log);
    if (err) { fprintf(stderr, "İzleyici açılamadı: %d\n", err); goto buffers_cleanup; }
    Worker *workers = calloc(cfg.worker_count, sizeof *workers);
    ThreadTask *tasks = calloc(cfg.worker_count, sizeof *tasks);
    pthread_t *threads = calloc(cfg.worker_count, sizeof *threads);
    if (!workers || !tasks || !threads) {
        fprintf(stderr, "Çalışan belleği yetersiz.\n"); goto workers_cleanup;
    }
    atomic_bool stop = false;
    LockDemo demo;
    atomic_init(&demo.arrived, 0);
    for (size_t i = 0; i < cfg.worker_count; ++i) {
        WorkerConfig *c = &cfg.workers[i];
        workers[i] = (Worker){
            .config = c, .stop = &stop, .observer = monitor_observer(&monitor, i),
            .input = c->input ? &buffers[c->input - 'A'] : NULL,
            .output = c->output ? &buffers[c->output - 'A'] : NULL
        };
        tasks[i].worker = &workers[i];
        if (demo_enabled && c->kind == 'C' && (c->id == 1 || c->id == 2))
            tasks[i].demo = &demo;
    }
    struct timespec wall_begin, wall_end, cpu_begin, cpu_end;
    clock_gettime(CLOCK_MONOTONIC, &wall_begin);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_begin);
    size_t started = 0;
    for (; started < cfg.worker_count; ++started) {
        err = pthread_create(&threads[started], NULL, start_worker, &tasks[started]);
        if (err) { fprintf(stderr, "Çalışan başlatılamadı: %d\n", err); break; }
    }
    if (started == cfg.worker_count) {
        struct timespec t = {.tv_sec = (time_t)seconds,
                             .tv_nsec = (long)((seconds - (time_t)seconds) * 1e9)};
        while (nanosleep(&t, &t) == -1 && errno == EINTR) {}
    }
    atomic_store(&stop, true);
    for (size_t j = 0; j < BUFFER_COUNT; ++j)
        if (cfg.capacity[j]) buffer_close(&buffers[j]);
    for (size_t j = 0; j < started; ++j)
        pthread_join(threads[j], NULL);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_end);
    clock_gettime(CLOCK_MONOTONIC, &wall_end);
    int result = started == cfg.worker_count ? 0 : 1;
    for (size_t j = 0; j < started; ++j)
        if (workers[j].error) { fprintf(stderr, "Çalışan hatası %zu: %d\n", j, workers[j].error); result = 1; }
    printf("\n== %s ==\n", argv[2]);
    if (seconds != cfg.duration_s) printf("NOT: Kısa test (%.2f sn), rapor deneyi değil.\n", seconds);
    if (metrics_report(stdout, &monitor, workers, difference(wall_begin, wall_end),
                       difference(cpu_begin, cpu_end))) result = 1;
    if (demo_enabled && monitor.cycles != 1) { fputs("KİLİTLENME deneyi beklenen tek döngüyü bulamadı.\n", stderr); result = 1; }
    if (!demo_enabled && monitor.cycles) { fputs("Beklenmeyen kilitlenme!\n", stderr); result = 1; }
    for (size_t j = 0; j < BUFFER_COUNT; ++j) {
        if (!cfg.capacity[j]) continue;
        Buffer *b = &buffers[j];
        if (b->puts - b->takes != b->count || b->count > b->capacity) result = 1;
    }
    if (log && fflush(log)) { perror("Günlük yazımı"); result = 1; }
    free(threads); free(tasks); free(workers);
    monitor_destroy(&monitor);
    goto buffers_cleanup_with_result;

workers_cleanup:
    free(threads); free(tasks); free(workers);
    monitor_destroy(&monitor);
buffers_cleanup:
    ;
    // Tamponların yalnız başarıyla açılanlarını kapatıyoruz.
    int status = 1;
    for (size_t i = 0; i < BUFFER_COUNT; ++i)
        if (buffers[i].items) buffer_destroy(&buffers[i]);
    if (log) fclose(log);
    config_free(&cfg);
    return status;
buffers_cleanup_with_result:
    for (size_t i = 0; i < BUFFER_COUNT; ++i)
        if (buffers[i].items) buffer_destroy(&buffers[i]);
    if (log && fclose(log)) { perror("Günlük kapatma"); result = 1; }
    config_free(&cfg);
    return result;
}
