60. Grup | Üretici–Tüketici Sistemi ve Kilitlenme Tespiti
Sakarya Üniversitesi – Bilgisayar Mühendisliği  
İşletim Sistemleri Dönem Projesi | 2026–2027 Güz
Grup üyeleri
Tunahan Teber — B241210026
Akif Emre Özçelik — B241210372
Ahmet Yunus Çil — Y260512037
Proje hakkında
Bu projede C11 ve POSIX iş parçacıklarını kullanarak üretici–tüketici sistemi geliştirdik. Üreticiler belirlenen aralıklarla tamsayı üretip sınırlı tamponlara ekliyor. Tüketiciler bu verileri tampondan alıp işliyor; bazı tüketiciler ise aldıkları veriyi başka bir tampona aktarabiliyor. Tampon boyutları, çalışanların bağlantıları ve çalışma süreleri `configs/` altındaki dosyalardan okunuyor.
Birden fazla iş parçacığı aynı tamponu kullanabildiği için her tamponda bir mutex ve iki koşul değişkeni bulunuyor. Tampon doluysa üretici, boşsa tüketici bekliyor. İzleme bölümü de üretim, tüketim, kilit alma/bırakma ve bekleme olaylarını kaydediyor. Kilitlenme tespitinde, hangi çalışanın hangi kilidi tuttuğu ve hangisini beklediği takip ediliyor.
Derleme ve çalıştırma
Linux ya da WSL Ubuntu üzerinde GCC, GNU Make, Bash ve GNU coreutils yeterli. Aşağıdaki komutlar `Makefile` dosyasının bulunduğu klasörde çalıştırılmalı.
```bash
make
make calistir
```
`make` (veya `make derle`) programı derleyip `simulator` adlı çalıştırılabilir dosyayı oluşturur. `make calistir`, ilk deneyin ayarlarıyla 2 saniyelik kısa bir deneme yapar ve ölçüm özetini terminalde gösterir. `make clean` ise derleme çıktılarını siler; deney kayıtlarını silmez.
Bir yapılandırma dosyasını iş parçacıklarını başlatmadan kontrol etmek için:
```bash
./simulator --check configs/example.txt
```
Birinci deneyi iki saniye çalıştırıp olayları dosyaya kaydetmek için:
```bash
mkdir -p logs
./simulator --run configs/experiment1.txt --seconds 2 --log logs/ornek.log
```
Buradaki `--seconds 2` yalnızca hızlı kontrol için kullanılıyor. Asıl deneylerde yapılandırma dosyalarında belirtilen 60 saniyelik süre geçerli.
Testler
```bash
make test
```
Bu komut yapılandırma, tampon ve izleme testlerini çalıştırıyor. Toplam 37 test var: 20 yapılandırma testi, 6 tampon testi, 4 izleme birim testi ve 7 izleme entegrasyon testi. Testlerin sonuçları terminalde ayrı ayrı görünüyor. Kontrollü kilitlenme testinde `KİLİTLENME` mesajının çıkması bekleniyor.
Beş deney
Beş deneyin ayar dosyaları `configs/experiment1.txt` ile `configs/experiment5.txt` arasında. Tam deneyleri sırayla çalıştırmak için:
```bash
make deney
```
Her deney 60 saniye sürüyor; beşinin tamamı yaklaşık 5 dakika alıyor. Her biri için `logs/deneyN.log` (olaylar) ve `logs/deneyN_ozet.txt` (ölçüm özeti) dosyaları oluşturuluyor.
Deney	Üreticiler	Tüketiciler	Tamponlar	Kaydedilen kilitlenme
1 – Düşük yük	2 × 10 ms	2 × 10 ms	A[6]	0
2 – Yüksek yük	10 × 10 ms	10 × 10 ms	A[20]	0
3 – Kontrollü kilitlenme	4 × 10 ms	5 × 10 ms	A[5], B[5]	1
4 – Darboğaz	4 × 50 ms	10 × 10 ms	A[5]	0
5 – Döngüsel bağımlılık	2 × 100 ms	10 × 10 ms	A[5], B[5]	0
Üçüncü deneyde C1 ve C2, A ve B tamponlarının kilitlerini ters sırayla almaya çalışıyor. İzleyici oluşan bekleme döngüsünü tespit ediyor. İkinci kilidi zamanında alamayan çalışan ilk kilidi bırakarak geri çekiliyor; böylece uygulama süresiz kilitli kalmıyor. Beşinci deneyde ise tüketiciler veriyi A ve B arasında aktarabiliyor, ancak bir tampondan diğerine geçerken ilk tamponun kilidini tutmuyor.
Üçüncü deneyi tek başına çalıştırmak için:
```bash
mkdir -p logs
./simulator --run configs/experiment3.txt --deadlock-demo --log logs/kilit.log
```
Hızlı kontrol yapmak için de şu komut kullanılabilir:
```bash
bash tests/deneyleri_calistir.sh --quick
```
Dikkat: `make deney` ve `--quick` seçeneği, `logs/` klasöründe aynı isimle bulunan önceki dosyaların üzerine yazar. Teslimde kullandığımız 60 saniyelik kayıtlar bu nedenle ayrıca `deney_kayitlari/logs/` klasöründe saklanıyor.
Ölçümlerin anlamı
Verim (iş/sn): Tamamlanan aktarım ve nihai tüketim işlemlerinin toplamının geçen süreye oranı. Yalnızca sistemden çıkan öğeler ayrıca nihai tüketim hızı olarak gösteriliyor.
Ortalama bekleme: Toplam bloke süresinin kaydedilen bekleme sayısına bölünmesiyle hesaplanıyor. İşlem yapmak için planlı bekleme süreleri bu hesaba dahil değil.
Bloke olma ve kilit çekişmesi: Çalışanların ne kadar beklediği, tamponun dolu/boş olması nedeniyle beklemeler ve mutex çekişmeleri ayrı ayrı kaydediliyor.
Kilitlenme sıklığı: Tespit edilen farklı kilitlenmelerin dakika başına sayısı.
CPU kullanımı: İşlemci süresinin geçen süreye oranı; tek çekirdeğin tam kullanımı %100 kabul ediliyor.
İş parçacıklarının zamanlaması her çalıştırmada birebir aynı olmayabileceği için verim ve bekleme sonuçlarında küçük farklar oluşabilir.
Dosya ve sonuçların yeri
`src/` ve `src/common/`: C kaynak kodları ve başlık dosyaları.
`configs/`: Örnek yapılandırma ve beş deneyin ayar dosyaları.
`tests/`: Yapılandırma, tampon ve izleme testleri ile deney çalıştırma betiği.
`docs/REPORT.pdf`: Teknik rapor.
`deney_kayitlari/logs/`: Beş deneyin tam olay kayıtları ve özet çıktıları.
`deney_kayitlari/deney_sonuclari/`: Deney özetleri ve çalışanların bekleme sürelerini içeren CSV tabloları.
`terminal_ciktisi.txt`: Derleme ve test sırasında alınan terminal çıktısı.
Rapordaki sayılar, 26 Aralık 2026'da GitHub Actions üzerinde çalıştırılan beş adet 60 saniyelik deneyden alındı. Kayıtlar teslim paketinde de bulunuyor.
Proje deposu: https://github.com/tunahanteber/60.grup  
GitHub Actions deney çalışması
