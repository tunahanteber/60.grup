#include "deadlock.h"
#include "metrics.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>

typedef struct {Worker w; LockDemo *demo; int result;} ProbeTask;
static void *thread_probe(void *ctx) {ProbeTask *t=ctx; t->result=deadlock_probe(t->demo,&t->w); return NULL;}
static int has(FILE *f, const char *term) {char row[400]; rewind(f); while(fgets(row,sizeof row,f)) if(strstr(row,term)) return 1; return 0;}

static void exercise_graph(void) {
 WorkerConfig wc[3] = {{.kind='C',.id=1,.input='A',.output='B'}, {.kind='C',.id=2,.input='B',.output='A'}, {.kind='C',.id=3,.input='A'}};
 Config cfg={.worker_count=3,.workers=wc};
 FILE *log=tmpfile(); assert(log);
 Monitor monitor; assert(!monitor_init(&monitor,&cfg,log));
 BufferObserver x=monitor_observer(&monitor,0), y=monitor_observer(&monitor,1), z=monitor_observer(&monitor,2);
 x.emit(x.context,BUF_LOCKED,'A',0); y.emit(y.context,BUF_LOCKED,'B',0);
 x.emit(x.context,BUF_CONTENDED,'B',0); assert(monitor.cycles==0);
 y.emit(y.context,BUF_CONTENDED,'A',0); assert(monitor.cycles==1);
 z.emit(z.context,BUF_CONTENDED,'A',0); assert(monitor.cycles==1);
 assert(has(log,"KİLİTLENME"));
 monitor_timeout(x,'B'); monitor_timeout(y,'A'); monitor_timeout(z,'A');
 x.emit(x.context,BUF_RELEASE,'A',0); y.emit(y.context,BUF_RELEASE,'B',0);
 assert(monitor.activity[0].waiting==FREE_TO_RUN && monitor.activity[1].waiting==FREE_TO_RUN);
 assert(monitor.activity[0].waits==1 && monitor.activity[1].waits==1 && monitor.activity[2].waits==1);
 monitor_destroy(&monitor); fclose(log);
 puts("OK grafik: 1 gerçek döngü, dış bekleyen yanlış alarm üretmedi");
}

static void exercise_real_mutexes(void) {
 Buffer a={.name='A'},b={.name='B'};
 assert(!pthread_mutex_init(&a.mutex,NULL)); assert(!pthread_mutex_init(&b.mutex,NULL));
 WorkerConfig wc[2]={{.kind='C',.id=1,.input='A',.output='B'}, {.kind='C',.id=2,.input='B',.output='A'}};
 Config cfg={.worker_count=2,.workers=wc};
 FILE *log=tmpfile(); assert(log);
 Monitor m; assert(!monitor_init(&m,&cfg,log));
 LockDemo demo; atomic_init(&demo.arrived,0); atomic_bool stop=false;
 ProbeTask tasks[2]={0};
 tasks[0].demo=tasks[1].demo=&demo;
 tasks[0].w=(Worker){.config=&wc[0],.input=&a,.output=&b,.stop=&stop,.observer=monitor_observer(&m,0)};
 tasks[1].w=(Worker){.config=&wc[1],.input=&b,.output=&a,.stop=&stop,.observer=monitor_observer(&m,1)};
 pthread_t p[2]; assert(!pthread_create(&p[0],NULL,thread_probe,&tasks[0])); assert(!pthread_create(&p[1],NULL,thread_probe,&tasks[1]));
 pthread_join(p[0],NULL); pthread_join(p[1],NULL);
 assert(!tasks[0].result && !tasks[1].result);
 assert(m.cycles==1); assert(m.activity[0].waiting==FREE_TO_RUN && m.activity[1].waiting==FREE_TO_RUN);
 assert(!m.owner[0] && !m.owner[1]); assert(has(log,"KİLİTLENME") && has(log,"zaman aşımına"));
 monitor_destroy(&m); fclose(log); pthread_mutex_destroy(&a.mutex); pthread_mutex_destroy(&b.mutex);
 puts("OK gerçek mutex: ters kilit sırası tespit edildi ve süreli kurtarıldı");
}

static void exercise_condition(void) {
 WorkerConfig wc={.kind='P',.id=7}; Config cfg={.worker_count=1,.workers=&wc};
 Monitor m; assert(!monitor_init(&m,&cfg,NULL)); BufferObserver obs=monitor_observer(&m,0);
 assert(!monitor_observer(&m,1).emit);
 obs.emit(obs.context,BUF_LOCKED,'A',0);
 obs.emit(obs.context,BUF_WAIT_FULL,'A',0);
 obs.emit(obs.context,BUF_RELEASE,'A',0);
 nanosleep(&(struct timespec){.tv_nsec=2000000L},NULL);
 obs.emit(obs.context,BUF_LOCKED,'A',0);
 obs.emit(obs.context,BUF_RESUMED,'A',0);
 obs.emit(obs.context,BUF_RELEASE,'A',0);
 assert(m.activity[0].waits==1 && m.activity[0].full==1 && m.activity[0].blocked_ms>=1.0);
 assert(m.activity[0].waiting==FREE_TO_RUN && !m.cycles && !m.owner[0]);
 monitor_destroy(&m); puts("OK koşul beklemesi: bloke zamanı kaydedildi, yanlış döngü yok");
}
static void exercise_metrics(void) {
 WorkerConfig cfg[]={{.kind='P',.id=1}, {.kind='C',.id=1,.output='B'}, {.kind='C',.id=2}};
 Worker w[]={{.produced=8}, {.consumed=5,.produced=5,.completed=5}, {.consumed=4,.completed=3}};
 Activity a[]={{.config=&cfg[0],.waits=1,.blocked_ms=10}, {.config=&cfg[1],.waits=3,.blocked_ms=6}, {.config=&cfg[2]}};
 Monitor monitor={.activity=a,.count=3,.cycles=1}; FILE *f=tmpfile(); assert(f);
 assert(!metrics_report(f,&monitor,w,2.,0.5));
 assert(has(f,"Verim (iş/sn): 4.000"));assert(has(f,"Ortalama bekleme (ms): 4.000000"));
 assert(has(f,"Kilitlenme (olay/dk): 30.000")); assert(has(f,"CPU (%, bir çekirdek 100): 25.000"));
 fclose(f); puts("OK ölçümler: verim, ortalama, sıklık, CPU");
}
int main(void) {exercise_graph(); exercise_real_mutexes(); exercise_condition(); exercise_metrics(); puts("4 bağımsız izleme doğrulaması geçti.");return 0;}
