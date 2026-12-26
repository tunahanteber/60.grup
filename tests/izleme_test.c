#include "consumer.h"
#include "deadlock.h"
#include "metrics.h"
#include "producer.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static bool contains(FILE *f, const char *part)
{
    char line[512];
    rewind(f);
    while (fgets(line, sizeof line, f))
        if (strstr(line, part))
            return true;
    return false;
}

// Üçlü döngü, döngüye dışarıdan bağlanan çalışan ve koşul beklemesi.
static void graph_test(void)
{
    Activity a[4] = {0};
    Monitor m = {.activity = a, .count = 4};
    for (int i = 0; i < 4; ++i) {
        a[i].monitor = &m;
        a[i].waiting = WAIT_MUTEX;
        a[i].resource = "BCAA"[i];
        m.owner[i] = &a[i];
    }
    assert(deadlock_cycle(&a[0]));
    assert(!deadlock_cycle(&a[3]));
    a[1].waiting = WAIT_EMPTY;
    assert(!deadlock_cycle(&a[0]));
    a[1].waiting = WAIT_MUTEX;
    m.owner[2] = NULL;
    assert(!deadlock_cycle(&a[0]));
    puts("OK 1  Üçlü döngü, dış bekleyen ve eksik kenar");
}

static void report_test(void)
{
    WorkerConfig cfg[] = {{.kind='P', .id=1}, {.kind='C', .id=1, .output='B'},
                          {.kind='C', .id=2}};
    Worker w[] = {{.produced=8}, {.consumed=5, .completed=5}, {.consumed=4, .completed=3}};
    Activity a[] = {{.config=cfg, .waits=1, .blocked_ms=10},
                    {.config=cfg+1, .waits=3, .blocked_ms=6}, {.config=cfg+2}};
    Monitor m = {.activity=a, .count=3, .cycles=1};
    FILE *f = tmpfile();
    assert(f && !metrics_report(f, &m, w, 2, 0.5));
    assert(contains(f, "Verim (iş/sn): 4.000"));
    assert(contains(f, "Nihai tüketim (öğe/sn): 1.500"));
    assert(contains(f, "Ortalama bekleme (ms): 4.000000"));
    assert(contains(f, "Kilitlenme (olay/dk): 30.000"));
    assert(contains(f, "CPU (%, bir çekirdek 100): 25.000"));
    fclose(f);
    f = tmpfile();
    a[0].waits = a[1].waits = 0;
    a[0].blocked_ms = a[1].blocked_ms = 0;
    assert(f && !metrics_report(f, &m, w, 1, -1));
    assert(contains(f, "bekleme yok"));
    fclose(f);
    puts("OK 2  Verim, bekleme ortalaması, sıklık, CPU ve sıfır bekleme");
}

typedef struct {
    Worker worker;
    LockDemo *demo;
} Task;

static void *run(void *arg)
{
    Task *t = arg;
    Worker *w = &t->worker;
    if (t->demo) {
        w->error = deadlock_probe(t->demo, w);
        if (w->error)
            return NULL;
    }
    return w->config->kind == 'P' ? producer_run(w) : consumer_run(w);
}

// Gerçek çalışanları kısa süre çalıştır. Deney dosyalarını değiştirme.
// Bu yürütme yalnız işlev kontrolüdür, rapor için performans ölçümü sayılmaz.
static void scenario(int number, size_t producers, size_t consumers, int delay, int cap)
{
    char path[64];
    snprintf(path, sizeof path, "configs/experiment%d.txt", number);
    Config cfg = {0};
    assert(config_load(path, &cfg));
    assert(cfg.duration_s == 60 && cfg.worker_count == producers + consumers);
    assert(cfg.capacity[0] == cap);
    assert(cfg.capacity[1] == ((number == 3 || number == 5) ? 5 : 0));
    Buffer buffers[BUFFER_COUNT] = {0};
    for (int j = 0; j < BUFFER_COUNT; ++j)
        if (cfg.capacity[j])
            assert(!buffer_init(&buffers[j], 'A' + j, cfg.capacity[j]));
    Monitor m;
    FILE *log = tmpfile();
    assert(log && !monitor_init(&m, &cfg, log));
    LockDemo demo;
    atomic_init(&demo.arrived, 0);
    atomic_bool stop = false;
    Task *tasks = calloc(cfg.worker_count, sizeof *tasks);
    pthread_t *ids = calloc(cfg.worker_count, sizeof *ids);
    assert(tasks && ids);
    size_t p = 0;
    for (size_t i = 0; i < cfg.worker_count; ++i) {
        const WorkerConfig *c = &cfg.workers[i];
        if (c->kind == 'P')
            ++p;
        assert(c->delay_ms == (c->kind == 'P' ? delay : 10));
        if (number == 5) {
            if (c->kind == 'P')
                assert(c->output == 'A');
            else {
                assert(c->input == (c->id >= 3 && c->id <= 8 ? 'B' : 'A'));
                assert(c->output == (c->id <= 2 ? 'B' : c->id <= 8 ? 'A' : 0));
            }
        }
        tasks[i].worker = (Worker){
            .config = c, .stop = &stop, .observer = monitor_observer(&m, i),
            .input = c->input ? &buffers[c->input - 'A'] : NULL,
            .output = c->output ? &buffers[c->output - 'A'] : NULL
        };
        if (number == 3 && c->kind == 'C' && (c->id == 1 || c->id == 2))
            tasks[i].demo = &demo;
        assert(!pthread_create(&ids[i], NULL, run, &tasks[i]));
    }
    assert(p == producers);
    nanosleep(&(struct timespec){.tv_nsec = number == 3 ? 500000000L : 300000000L}, NULL);
    atomic_store(&stop, true);
    for (int j = 0; j < BUFFER_COUNT; ++j)
        if (cfg.capacity[j])
            assert(!buffer_close(&buffers[j]));
    for (size_t i = 0; i < cfg.worker_count; ++i)
        assert(!pthread_join(ids[i], NULL));
    uint64_t blocked = 0, completed = 0, produced = 0, taken = 0;
    for (size_t i = 0; i < cfg.worker_count; ++i) {
        Worker *w = &tasks[i].worker;
        Activity *a = &m.activity[i];
        assert(!w->error && a->waiting == FREE_TO_RUN);
        assert(a->waits == a->contentions + a->empty + a->full);
        assert(a->blocked_ms >= a->mutex_ms && a->mutex_ms >= 0);
        if (tasks[i].demo)
            assert(a->contentions && a->mutex_ms > 0);
        blocked += a->empty + a->full;
        completed += w->completed;
        produced += w->produced;
        taken += w->consumed;
    }
    assert(completed && produced && taken);
    if (number == 4)
        assert(blocked > 0);
    assert(m.cycles == (number == 3 ? 1u : 0u));
    assert(contains(log, "üretti ") && contains(log, "tüketti "));
    assert(contains(log, "kilidini aldı") && contains(log, "kilidini bıraktı"));
    assert(contains(log, "KİLİTLENME") == (number == 3));
    if (number == 3) {
        assert(contains(log, "C1 -> B -> C2 -> A -> C1") ||
               contains(log, "C2 -> A -> C1 -> B -> C2"));
        assert(contains(log, "zaman aşımına"));
    }
    uint64_t puts_total = 0, takes_total = 0;
    for (int j = 0; j < BUFFER_COUNT; ++j) {
        if (!cfg.capacity[j])
            continue;
        Buffer *b = &buffers[j];
        assert(!m.owner[j] && b->puts - b->takes == b->count && b->count <= b->capacity);
        puts_total += b->puts;
        takes_total += b->takes;
        buffer_destroy(b);
    }
    assert(produced == puts_total && taken == takes_total);
    printf("OK %d  Deney %d kısa testi, %zu çalışan, %llu kilitlenme\n",
           number + 2, number, cfg.worker_count, (unsigned long long)m.cycles);
    monitor_destroy(&m);
    fclose(log);
    config_free(&cfg);
    free(tasks);
    free(ids);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    graph_test();
    report_test();
    scenario(1, 2, 2, 10, 6);
    scenario(2, 10, 10, 10, 20);
    scenario(3, 4, 5, 10, 5);
    scenario(4, 4, 10, 50, 5);
    scenario(5, 2, 10, 100, 5);
    puts("7 izleme testi geçti.");
    return 0;
}
