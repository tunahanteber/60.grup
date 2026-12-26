# Teknik rapor için: Kilitlenme tespiti ve deneyler

> Bu metin, ekip raporuna uyarlanmak üzere hazırlanmıştır. Gerçek deney çıktıları henüz
> çalıştırılmadan sayısal sonuç yazılmamıştır. Teknik raporun 6–10 sayfa şartına göre
> diğer üyelerin bölümleriyle birleştirin. Rapora kaynak kodu koymayın.

## Kilitlenme tespit yöntemi

Uygulamada kilitlenme tespiti için çalışanların kilit bekleme durumlarını izleyen bir
modül kullanılmıştır. Tampon işlemleri sırasında kilit alma, kilit bırakma, dolu/boş
tampon beklemesi ve beklemeden çıkma olayları izleyiciye bildirilir. İzleyici her iş
parçacığının hangi kaynağı beklediğini, tampon kilidinin o anda hangi iş parçacığında
olduğunu ve beklemeye harcanan süreyi tutar. İzleme verileri ayrı bir mutex ile
korunur; izleme sırasında tampon kilidi alınmaz.

Kilitlenme kararı bekleme grafiğindeki döngüye dayanır. Bir çalışan, başka bir
çalışanın tuttuğu kilidi istiyorsa aralarında bir bekleme bağı oluşur. Kilidi tutan
çalışan da başka bir kilit bekliyorsa aynı bağlantı takip edilir. Bağlantılar ilk
çalışana geri dönüyorsa kilitlenme döngüsü vardır. Böylece yalnızca tampon dolu veya
boş diye bekleyen çalışanlar kilitlenme olarak sayılmaz. Var olan bir döngüye
dışarıdan bağlanan çalışan da aynı kilitlenmenin ikinci bir olay olarak sayılmasına
neden olmaz.

Üçüncü deneyde iki tüketici gerçek A ve B tampon kilitlerini ters sırada almayı
dener. C1 önce A'yı, C2 önce B'yi tutar; ardından karşı kilidi ister. İzleyici
oluşan döngüyü kayıt altına alır ve kullanıcıya gösterir. Süreli kilit denemesi
yaklaşık 250 ms sonra başarısız olan tarafın kendi kilidini bırakmasını sağlar.
Böylece deney durmadan devam eder. Burada kilitlenme tespiti bekleme grafiği ile,
kilitlenmeden kurtulma ise zaman aşımıyla yapılmaktadır. İkisi farklı işlemlerdir.

Bu mekanizma mutex kaynaklı döngüsel beklemeleri tespit eder. Koşul değişkeninde
beklemek tek başına kilitlenme sayılmaz. Beşinci deneydeki veri akışı döngüsü de
kendiliğinden mutex kilitlenmesine işaret etmez: normal aktarımda iki tampon kilidi
aynı anda tutulmaz.

## Deneylerin hazırlanması

Proje yönergesindeki beş iş yükü için ayrı yapılandırma dosyası hazırlanmıştır.
Hepsinde çalışma süresi 60 saniyedir. Üretici/tüketici sayıları, çalışma aralıkları
ve tampon kapasitesi aşağıdaki gibidir.

| Deney | Üretici | Tüketici | Tampon | Ölçülmek istenen durum |
|---|---|---|---|---|
| 1 - Düşük yük | 2 × 10 ms | 2 × 10 ms | A[6] | Temel verim ve bekleme |
| 2 - Yüksek yük | 10 × 10 ms | 10 × 10 ms | A[20] | Artan çalışan sayısının etkisi |
| 3 - Kilitlenme | 4 × 10 ms | 5 × 10 ms | A[5], B[5] | Ters kilit sırası ile gerçek kilitlenme döngüsü |
| 4 - Darboğaz | 4 × 50 ms | 10 × 10 ms | A[5] | Tüketicilerin boş tamponu beklemesi |
| 5 - Döngüsel bağımlılık | 2 × 100 ms | 10 × 10 ms | A[5], B[5] | A ve B arasında veri aktarımı |

Beşinci deneyde iki üretici A'ya veri yazar. C1–C2, A'dan aldığı veriyi işleyip
B'ye aktarır. C3–C8, B'den aldığı veriyi A'ya aktarır. C9–C10 ise A'dan aldığı
veriyi nihai olarak tüketir. Bu ayrım, aktarım sayısının nihai tüketim sayısından
farklı olduğunu göstermesi bakımından önemlidir.

## Performans ölçümü ve değerlendirme

Her çalışanın ürettiği, aldığı ve tamamladığı öğeler; kilit için bekleme sayıları,
dolu/boş beklemeleri ve bloke kaldığı toplam süre ayrı ayrı izlenir. Planlı
üretim/işlem beklemeleri bloke süresine dahil edilmez. Ölçümler çalışanlar
sonlandırılıp birleştirildikten sonra hesaplanır.

- **Verim (iş/sn):** Tamamlanan aktarım ve nihai tüketim sayısının ölçülen süreye bölümü.
- **Nihai tüketim hızı (öğe/sn):** Nihai tüketim sayısının ölçülen süreye bölümü.
- **Ortalama bekleme (ms):** Toplam bloke kalınan sürenin toplam bekleme olayı sayısına bölümü. Hiç bekleme olmadıysa sonuç «bekleme yok» diye gösterilir.
- **Kilitlenme sıklığı (olay/dk):** Farklı kilitlenme sayısı × 60 / ölçülen saniye.
- **CPU kullanımı (isteğe bağlı):** Süreç CPU zamanı / geçen gerçek süre × 100.

| Deney | Verim (iş/sn) | Ortalama bekleme (ms) | Toplam bloke (ms) | Kilitlenme (olay/dk) |
|---|---:|---:|---:|---:|
| 1 | [ölçülecek] | [ölçülecek] | [ölçülecek] | [ölçülecek] |
| 2 | [ölçülecek] | [ölçülecek] | [ölçülecek] | [ölçülecek] |
| 3 | [ölçülecek] | [ölçülecek] | [ölçülecek] | [ölçülecek] |
| 4 | [ölçülecek] | [ölçülecek] | [ölçülecek] | [ölçülecek] |
| 5 | [ölçülecek] | [ölçülecek] | [ölçülecek] | [ölçülecek] |

**Ölçüm öncesi beklentiler:** İkinci deneyde toplam iş hacminin artması beklenebilir;
ancak kilit çekişmesi ve günlük yazma maliyeti nedeniyle artış doğrusal olmayabilir.
Dördüncü deneyde üretim hızı tüketim kapasitesinin altında kalacağından özellikle
boş tampon beklemelerinin görünmesi beklenir. Üçüncü deneyde döngü kaydı,
beşinci deneyde ise aynı anda iki kilit tutulmadığı için sıfır mutex kilitlenmesi
beklenmektedir. Bu cümleler deney sonucu değildir; gerçek bulgularla karşılaştırılıp
güncellenmelidir.

**Sınırlılıklar:** İzleme ve dosyaya olay yazma işlemleri de çalışma maliyeti
oluşturur. Beş deneyin aynı bilgisayarda, aynı derleme ve kayıt ayarlarıyla
çalıştırılması karşılaştırmanın güvenilirliğini artırır. Kısa otomatik testlerde
elde edilen sayılar, 60 saniyelik deney sonuçları yerine kullanılmaz.
