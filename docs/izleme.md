# Olay kaydı, kilitlenme ve ölçümler

## Kısa doğrulama

Proje kökünde çalıştırın.

```bash
make test
```

`make test` yapılandırma ve tampon testlerinden sonra `tests/izleme_birim_test.sh` ile dört birim testi çalıştırır. Son olarak `tests/izleme_test.sh` iki ek birim testi ile beş kısa senaryo çalıştırır. Önce üç çalışanlı bir döngüyü ve döngü dışından gelen bir isteği ayırt eder. İkinci test, bilinen sayılarla ölçüm formüllerini doğrular. Sonraki testler yapılandırmaları okuyup gerçek tampon ve iş parçacıklarını 300 veya 500 ms çalıştırır. Süre bitince koşullarda bekleyen çalışanlar dahil herkesin kapanması, sayaçlar, günlük ve kilit sahipliği denetlenir.

Deney 3 sırasında **KİLİTLENME** yazması beklenir. Döngü C1 veya C2 ile başlayabilir. Testin sonunda **7 izleme testi geçti.** yazmalıdır. Bu testlerin kısa süreleri performans raporunda kullanılmaz. Teslim deneyleri ayrı ayrı 60 saniye sürer.

## Durum nasıl izlenir?

Her Worker kendi BufferObserver nesnesinden olay gönderir. monitor.c her çalışan için bekleme nedenini, başlangıç zamanını ve toplam bloke süresini saklar. Her tamponun en fazla bir kilit sahibi bulunur. Olay kaydını ve grafiği aynı izleyici mutex'i korur. İzleyici bu kilidi tutarken bir tampon mutex'i istemez.

- Kilit meşgulse çalışan için bir bekleme kaydı açılır. Kilit alındığında veya istek zaman aşımına uğradığında kayıt kapanır.
- Tampon boşsa tüketici, doluysa üretici koşul değişkeninde bekler. Bu sırada tampon kilidini serbest bırakır. Yeniden kilit alıp koşul beklemesinden dönünce süre ölçümü biter. Her yeni bekleme ayrı bir olaydır.
- logger.c geçen süreyi ms cinsinden, çalışanı, tamponu, olay türünü ve varsa öğe değerini yazar. Tüketim kaydı öğenin kuyruktan çıktığı anı gösterir. İşlemi tamamlamak bunun ardından zaman alabilir.

## Bekleme grafiği

Bir çalışan kilit istediğinde istenen kaynağın sahibine gidilir. Sahip de başka bir kilit bekliyorsa yol boyunca devam edilir. Başlangıçtaki çalışana geri dönülmesi döngü kanıtıdır. Her çalışanın yalnız bir etkin isteği olabildiğinden en fazla çalışan sayısı kadar adım yeterlidir. Yeni bir kenarla döngüyü kapatan olay bir kez sayılır. Zaten kilitlenmiş bir grubu dışarıdan bekleyen bir çalışan sayıyı artırmaz.

Örneğin C1 A'yı, C2 B'yi tutarken C1 B'yi, C2 A'yı isterse günlükte C1 → B → C2 → A → C1 görülebilir. Deney 3'te iki tüketici başlangıçta kendi giriş tamponunun gerçek kilidini alıp diğerini bekler. İkinci kilit için 250 ms sınırı vardır. Zaman aşımına uğrayan taraf ilk kilidi bırakır. Böylece diğer çalışan da serbest kalır. İki tüketici normal işine döner. Tespiti yapan grafiktir. Zaman aşımı yalnızca kurtarma içindir.

Bu yöntem mutex döngülerini tespit eder. Koşul beklemeleri ayrı raporlanır. Örneğin kaynağı olmayan bir veri hattının ilerleyemediğini tek başına kanıtlamaz. Deney 5'te akış döngüsüne rağmen çalışanlar normal aktarım sırasında aynı anda iki kilit tutmaz.

## Deney ayarları

Tüm dosyalar configs/ altında ve t:60 ile tanımlıdır. Üçüncü deneyde bağlantılar, yönergede serbest bırakılan yönler için seçilmiş bir örnektir.

| Dosya | Üreticiler | Tüketiciler | Tampon ve akış |
|---|---|---|---|
| experiment1.txt | 2 × 10 ms | 2 × 10 ms | A[6] |
| experiment2.txt | 10 × 10 ms | 10 × 10 ms | A[20] |
| experiment3.txt | 4 × 10 ms | 5 × 10 ms | A[5], B[5]. İkişer üretici, iki yönlü aktarım ve üç son tüketici. Kontrollü döngü etkinleştirilir. |
| experiment4.txt | 4 × 50 ms | 10 × 10 ms | A[5] |
| experiment5.txt | 2 × 100 ms | 10 × 10 ms | A[5], B[5]. Üreticiler A'ya yazar. C1–C2 A'dan B'ye, C3–C8 B'den A'ya aktarır. C9–C10 A'dan tüketir. |

## Uygulamaya bağlama

1. Kalıcı bir Config, her çalışan için sıfırlanmış bir Worker ve ortak bir Monitor oluşturun. Günlük dosyasını açıp monitor_init çağrısının sonucunu denetleyin. Günlük için NULL verilirse yalnız kilitlenmeler standart hata akışında gösterilir.
2. Yapılandırmadaki i sırasını koruyarak her Worker için observer alanına monitor_observer(&monitor, i) atayın. Çalışanlar başladıktan sonra bu nesneleri taşımayın.
3. Kontrollü deney seçeneği yalnız üçüncü deney içindir. C1 ve C2'nin giriş ve çıkışlarının ters yönlü olduğunu denetleyin. Ortak LockDemo nesnesinin arrived sayacını atomic_init ile sıfırlayın. Bu iki tüketicinin her biri kendi iş parçacığında consumer_run öncesinde aynı nesne ile deadlock_probe çağırır. Ek iş parçacığı oluşturulmaz. Başlatma hatasında durma bayrağını ayarlayın. Bekleyen eş sınırlı sürede çıkar.
4. Ölçüm için başlangıç ve bitiş zamanlarını CLOCK_MONOTONIC, süreç CPU süresini CLOCK_PROCESS_CPUTIME_ID ile alın. Kapanış ve join sonrasında metrics_report'a Worker dizisini ve saniye cinsinden süre farklarını verin. Üçüncü deneyde döngü sayısı bir olmalıdır. Beklenen olay oluşmamışsa sonucu geçerli kabul etmeyin.
5. monitor_destroy çağrısından sonra günlüğü fclose ile kapatıp sonucu denetleyin. Config ve diğer kaynakları serbest bırakın.

## Sonuçların yorumu

Verim, tamamlanan aktarım ve nihai tüketim toplamının geçen saniyeye bölümüdür. Nihai tüketim hızı ayrıca verilir. Süre dolduğunda kuyruktan alınmış ancak henüz işlenmemiş öğeler verime dahil edilmez.

Bir çalışanın bloke süresi, kilit ve koşul beklemelerinin toplamıdır. Planlı üretim ve işlem uykuları bu toplama girmez. Eşzamanlı beklemeler nedeniyle tüm çalışanların toplamı deney süresini aşabilir. Ortalama, toplam bloke süresinin toplam bekleme sayısına bölümüdür. Bekleme gözlenmediyse sonuç bunu belirtir. Kilitlenme sıklığı olay sayısının 60 ile çarpılıp geçen saniyeye bölünmesiyle hesaplanır. CPU yüzdesi süreç CPU süresinin geçen süreye oranının yüz katıdır. Birden çok çekirdekte yüzde yüzü aşabilir.

Günlük yazmanın ve olay kilidinin ölçüme maliyeti vardır. Karşılaştırılabilir sonuçlar için beş deneyde de aynı kayıt ayarını kullanın.
