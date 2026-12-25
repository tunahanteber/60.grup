#include "worker.h"
#include "producer.h"
#include "consumer.h"

#include <errno.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Bir denetim başarısızsa hata satırını yaz ve testi durdur.
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "Hata (satır %d): %s\n", __LINE__, #expr); \
    exit(EXIT_FAILURE); } } while (0)

static void fifo_test(void)
{
    Buffer b;
    int item;
    CHECK(buffer_init(&b, 'A', 0) == EINVAL);
    CHECK(!buffer_init(&b, 'A', 2));
    CHECK(!buffer_put(&b, 10, NULL));
    CHECK(!buffer_put(&b, 20, NULL));
    CHECK(!buffer_take(&b, &item, NULL) && item == 10);
    CHECK(!buffer_put(&b, 30, NULL)); // Kuyruğun başındaki boş yer tekrar kullanılır.
    CHECK(!buffer_take(&b, &item, NULL) && item == 20);
    CHECK(!buffer_take(&b, &item, NULL) && item == 30);
    CHECK(b.count == 0 && b.puts == 3 && b.takes == 3);
    CHECK(!buffer_close(&b));
    CHECK(buffer_take(&b, &item, NULL) == ECANCELED);
    CHECK(buffer_put(&b, 8, NULL) == ECANCELED);
    buffer_destroy(&b);
    puts("OK 1  Kapasite, FIFO sırası, indislerin sarılması ve kapatma");
}

// Test iş parçacığı tahmini bir süre uyumaz. Çalışan gerçekten beklemeye
// girdiğinde veya aktarımı bitirdiğinde semaforla haber alır.
typedef struct {
    sem_t ready;
    BufferEvent target;
} Notice;

static void event(void *context, BufferEvent kind, char name, int value)
{
    (void)name;
    (void)value;
    Notice *notice = context;
    if (notice->target == kind)
        CHECK(!sem_post(&notice->ready));
}

static void wait_notice(Notice *notice)
{
    while (sem_wait(&notice->ready) != 0)
        CHECK(errno == EINTR);
}

static void close_test(bool full)
{
    Buffer b;
    CHECK(!buffer_init(&b, 'A', 1));
    if (full)
        CHECK(!buffer_put(&b, 99, NULL));
    atomic_bool stop = false;
    WorkerConfig cfg = {.kind = full ? 'P' : 'C', .id = 1, .delay_ms = 1};
    Worker workers[3];
    Notice notices[3];
    pthread_t threads[3];

    for (int i = 0; i < 3; ++i) {
        notices[i].target = full ? BUF_WAIT_FULL : BUF_WAIT_EMPTY;
        CHECK(!sem_init(&notices[i].ready, 0, 0));
        workers[i] = (Worker){
            .config = &cfg, .stop = &stop, .input = full ? NULL : &b,
            .output = full ? &b : NULL, .observer = {event, &notices[i]}
        };
        CHECK(!pthread_create(&threads[i], NULL, full ? producer_run : consumer_run,
                              &workers[i]));
    }
    for (int i = 0; i < 3; ++i)
        wait_notice(&notices[i]);

    atomic_store(&stop, true);
    CHECK(!buffer_close(&b));
    for (int i = 0; i < 3; ++i) {
        CHECK(!pthread_join(threads[i], NULL));
        CHECK(!workers[i].error && !workers[i].produced && !workers[i].consumed);
        CHECK(!sem_destroy(&notices[i].ready));
    }
    CHECK(b.count == (size_t)full);
    buffer_destroy(&b);
    puts(full ? "OK 2  Dolu tamponda bekleyen üç üretici kapandı"
              : "OK 3  Boş tamponda bekleyen üç tüketici kapandı");
}

static void route_test(void)
{
    Config cfg = {0};
    CHECK(config_load("configs/example.txt", &cfg));
    const WorkerConfig *c3 = NULL;
    for (size_t i = 0; i < cfg.worker_count; ++i)
        if (cfg.workers[i].kind == 'C' && cfg.workers[i].id == 3)
            c3 = &cfg.workers[i];
    CHECK(c3 && c3->input == 'B' && c3->output == 'A');
    Buffer a, b;
    CHECK(!buffer_init(&a, 'A', 1));
    CHECK(!buffer_init(&b, 'B', 1));
    CHECK(!buffer_put(&a, 7, NULL));
    CHECK(!buffer_put(&b, 41, NULL));
    Notice notice = {.target = BUF_WAIT_FULL};
    CHECK(!sem_init(&notice.ready, 0, 0));
    atomic_bool stop = false;
    Worker w = {.config = c3, .input = &b, .output = &a,
                .stop = &stop, .observer = {event, &notice}};
    pthread_t tid;
    CHECK(!pthread_create(&tid, NULL, consumer_run, &w));
    wait_notice(&notice);

    // C3 dolu A'yı beklerken giriş tamponu B'nin mutex'i serbest olmalıdır.
    CHECK(!pthread_mutex_trylock(&b.mutex));
    CHECK(!pthread_mutex_unlock(&b.mutex));
    int value;
    CHECK(!buffer_take(&a, &value, NULL) && value == 7);
    CHECK(!buffer_take(&a, &value, NULL) && value == 42);
    atomic_store(&stop, true);
    CHECK(!buffer_close(&b));
    CHECK(!buffer_close(&a));
    CHECK(!pthread_join(tid, NULL));
    CHECK(!w.error && w.consumed == 1 && w.produced == 1 && w.completed == 1);
    CHECK(!sem_destroy(&notice.ready));
    buffer_destroy(&b);
    buffer_destroy(&a);
    config_free(&cfg);
    puts("OK 4  B>C3>A aktarımı, 41 -> 42 ve giriş kilidinin bırakılması");
}

static void pipeline_test(void)
{
    Buffer b;
    CHECK(!buffer_init(&b, 'A', 1));
    atomic_bool stop = false;
    WorkerConfig p = {.kind = 'P', .id = 1, .delay_ms = 1};
    WorkerConfig c = {.kind = 'C', .id = 1, .delay_ms = 1};
    Notice notice = {.target = BUF_TAKE};
    CHECK(!sem_init(&notice.ready, 0, 0));
    Worker prod = {.config = &p, .stop = &stop, .output = &b};
    Worker cons = {.config = &c, .stop = &stop, .input = &b,
                   .observer = {event, &notice}};
    pthread_t pt, ct;
    CHECK(!pthread_create(&ct, NULL, consumer_run, &cons));
    CHECK(!pthread_create(&pt, NULL, producer_run, &prod));
    for (int i = 0; i < 20; ++i)
        wait_notice(&notice);
    atomic_store(&stop, true);
    CHECK(!buffer_close(&b));
    CHECK(!pthread_join(pt, NULL));
    CHECK(!pthread_join(ct, NULL));
    CHECK(!prod.error && !cons.error && cons.completed >= 19);
    CHECK(prod.produced == b.puts && cons.consumed == b.takes);
    CHECK(b.puts - b.takes == b.count && b.count <= 1);
    CHECK(!sem_destroy(&notice.ready));
    buffer_destroy(&b);
    puts("OK 5  P1>A ve A>C1 akışı, üretim ve tüketim sayaçları");
}

enum { PAIRS = 4, N = 3000 };
typedef struct {
    Buffer *buffer;
    int index;
    int received[N];
} Batch;

static void *write_batch(void *arg)
{
    Batch *job = arg;
    for (int i = 0; i < N; ++i)
        CHECK(!buffer_put(job->buffer, job->index * N + i, NULL));
    return NULL;
}

static void *read_batch(void *arg)
{
    Batch *job = arg;
    for (int i = 0; i < N; ++i)
        CHECK(!buffer_take(job->buffer, &job->received[i], NULL));
    return NULL;
}

static void stress_test(void)
{
    Buffer b;
    CHECK(!buffer_init(&b, 'A', 5));
    Batch job[PAIRS];
    pthread_t writers[PAIRS], readers[PAIRS];
    for (int i = 0; i < PAIRS; ++i) {
        job[i].buffer = &b;
        job[i].index = i;
        CHECK(!pthread_create(&readers[i], NULL, read_batch, &job[i]));
        CHECK(!pthread_create(&writers[i], NULL, write_batch, &job[i]));
    }
    // Her tüketici kendi dizisine yazar. Kimlikler birleştirmeden sonra sayılır.
    bool seen[PAIRS * N] = {false};
    for (int i = 0; i < PAIRS; ++i) {
        CHECK(!pthread_join(writers[i], NULL));
        CHECK(!pthread_join(readers[i], NULL));
        for (int j = 0; j < N; ++j) {
            int x = job[i].received[j];
            CHECK(x >= 0 && x < PAIRS * N && !seen[x]);
            seen[x] = true;
        }
    }
    CHECK(b.count == 0 && b.puts == PAIRS * N && b.takes == b.puts);
    CHECK(!buffer_close(&b));
    buffer_destroy(&b);
    printf("OK 6  %d üretici + %d tüketici, %d benzersiz öğe, kayıp ve tekrar yok\n",
           PAIRS, PAIRS, PAIRS * N);
}

int main(void)
{
    fifo_test();
    close_test(true);
    close_test(false);
    route_test();
    pipeline_test();
    stress_test();
    puts("6 tampon testi geçti.");
    return 0;
}
