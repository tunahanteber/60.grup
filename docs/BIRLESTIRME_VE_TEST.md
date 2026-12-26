# İzleme bölümünün ana projeye eklenmesi - ekip notu

## Paketin kapsamı

Bu paket **ana projenin tamamı değil**, grup planındaki üçüncü üyenin izleme
bölümüdür. `src/worker.h`, `src/config.h`, `src/buffer.h`, tampon/üretici/tüketici
kodları, çalıştırıcı `src/main.c` ve Makefile diğer ekip üyelerinden gelecektir.

Paketin içeriğini repo köküne ekleyin: `src/` içeriği `src/` ile,
`tests/` içeriği `tests/` ile, `configs/` içeriği `configs/` ile
birleşmelidir. İç içe yeni `src/src` veya `configs/configs` klasörü oluşturmayın.

## İlgili kaynaklar

- `src/monitor.c/.h`: iş parçacığı durumları, tampon sahipliği ve bekleme sayacı.
- `src/deadlock.c/.h`: bekleme döngüsünün tespiti ve deney 3 için kontrollü kilit çakışması.
- `src/logger.c/.h`: zaman damgalı olay kaydı.
- `src/metrics.c/.h`: deney özeti ve performans formülleri.
- `configs/experiment1.txt` ... `experiment5.txt`: beş adet `t:60` ayar dosyası.
- `tests/izleme_test.c/.sh`: diğer ekip kodlarıyla 7 bütünleşik kısa test.
- `tests/izleme_birim_test.c/.sh`: yalnız izleme modülünün 4 bağımsız denetimi.

## Tunahan'ın çalıştırıcısında gerekli entegrasyon

1. Yapılandırmayı `config_load` ile oku; `Config` nesnesini bütün test boyunca geçerli tut.
2. Çalışanların `Worker` yapılarını **bitişik bir Worker dizisinde** tut. `metrics_report`
   bu diziyi `Worker *` olarak bekler (araya farklı alanların girdiği `Task[]`
   dizisini `Worker*` diye dönüştürüp gönderme).
3. `monitor_init` başarılı olduktan sonra her çalışanın `observer` alanına
   `monitor_observer(&monitor, i)` ata. `i` sıra olarak `Config.workers[i]` ile aynı olmalı.
4. Deney 3 için ters yönlü C1/C2 tüketicilerinin her birinin kendi iş parçacığında
   **bir kez** `deadlock_probe` çağırması ve ortak `LockDemo.arrived` sayacını kullanması gerekir.
   Çalışan ancak bu aşamadan sonra normal `consumer_run` işlemine geçsin.
   Bu mekanizmayı deney 1,2,4,5'te çalıştırma.
5. Gerçek süreyi `CLOCK_MONOTONIC` ile, CPU zamanını istenirse
   `CLOCK_PROCESS_CPUTIME_ID` ile ölç. Süre `t` dolunca stop bayrağını ayarla,
   tüm tamponları `buffer_close` ile uyandır ve bütün iş parçacıklarına `pthread_join` uygula.
6. **Join bittikten sonra** `metrics_report` çağır. Deney 3'te döngü sayısı 1,
   diğerlerinde 0 olmasını doğrula; aksi durumda test başarılı sayılmamalı.
7. `monitor_destroy`, `fclose`, `buffer_destroy`, `config_free` ve bellek temizliğini
   ancak bütün çalışanlar durduktan sonra yap.
8. Günlükte üretim, tüketim, kilit alma/bırakma, bekleme başlangıcı/sonu ve
   kilitlenme olayları bulunmalı. `make` komutunun `src/*.c` dosyalarını kapsadığını
   doğrula.

ÖNEMLİ: Bu pakette **main.c bulunmaz**. Ana program yalnız `--check` destekliyorsa
beş gerçek deney başlatılamaz. `--run` gibi bir çalıştırma kipinin Tunahan tarafından
eklenmesi gerekir. Bu dosyadaki maddeler, entegrasyon görevlerinin kontrol listesidir.

## Test sırası

Proje kök dizininde, gerçek repo dosyalarıyla:

```bash
make clean && make && make test
bash tests/tampon_test.sh
bash tests/izleme_birim_test.sh
bash tests/izleme_test.sh
```

Beklenen mevcut paket rehberi sonuçları: 20 yapılandırma, 6 tampon, 7 izleme.
Yeni eklenen bağımsız test 4 ek doğrulamadır. Bu beklentiler sonuç olarak
raporlanmamalı; komutlar gerçek ortamda çalıştırılmalıdır.

## Gerçek 60 saniyelik deneyler

Testler başarılı olduktan sonra beş config dosyasını **ayrı ayrı 60 saniye**
çalıştırın. Her senaryonun terminal çıktılarını ve olay günlüklerini saklayın.
`docs/RAPOR_ICIN_IZLEME_VE_DENEYLER.md` içindeki boş sonuç hücrelerini gerçek
ölçümlerle doldurun. Tek bir test koşusuyla beş deneyin raporu tamamlanmış olmaz.

## GitHub katkısı

Bu modülü kendi `feat/izleme` dalında ekleyin. Önce Tunahan'a test ve
`git status` çıktılarını iletin. Birleştirme kararı alındıktan sonra **gerçek
katkı sahibinin kendi GitHub hesabı** ile commit ve push işlemlerini yapın.
Gönderilen eski rehber, ilk kontrolde commit yapılmamasını özellikle istiyor.
Hocanın yönergesi ise teslimden önce her üyenin en az bir commit yapmasını şart
koşuyor; bu nedenle son aşamada herkesin katkısının kayıtta olduğundan emin olun.
