# 60. Grup | Üretici–tüketici sistemi ve kilitlenme tespiti

Sakarya Üniversitesi · Bilgisayar Mühendisliği · İşletim Sistemleri · 2026–2027 Güz

**Grup üyeleri**

- Tunahan Teber — B241210026
- Akif Emre Özçelik — B241210372
- Ahmet Yunus Çil — Y260512037

Simülatör, C11 ve POSIX iş parçacıklarıyla sınırlı FIFO tamponlarını, üretimi, tüketimi ve tamponlar arası aktarımı modeller. Her tamponun ayrı bir mutex’i ve iki koşul değişkeni vardır. İzleyici, kilit sahipliği ve bekleme ilişkilerini takip eder.

## Derleme ve ilk çalıştırma

Linux veya WSL Ubuntu üzerinde GCC, GNU Make, Bash ve GNU coreutils gerekir. Komutları Makefile’ın bulunduğu dizinde çalıştırın.

```bash
make derle
make calistir
```

`make` ve `make derle` aynı işlemi yapar. `make calistir` gerekirse programı derler, ilk deneyin ayarlarıyla iki saniye çalıştırır ve ölçüm özetini terminale yazar. `make clean` derleme çıktılarını siler ve deney kayıtlarını korur.

Örnek yapılandırmayı doğrulamak ve kısa bir çalışmanın olaylarını dosyaya yazmak için derlemeden sonra şu komutları kullanın.

```bash
./simulator --check configs/example.txt
mkdir -p logs
./simulator --run configs/experiment1.txt --seconds 2 --log logs/ornek.log
```

## Testler

```bash
make test
```

`make test` sırayla 20 yapılandırma, 6 tampon, 4 izleme birim ve 7 izleme entegrasyon testi çalıştırır. Toplam 37 test vardır. Her grup kendi sonucunu yazar. Kontrollü kilitlenme denemesinde KİLİTLENME mesajı beklenir.

## Beş deney

```bash
make deney
```

Beş deney sırayla 60’ar saniye sürer ve toplamda yaklaşık 5 dakika alır. Her deney için `logs/deneyN.log` ve `logs/deneyN_ozet.txt` oluşturulur. **Betik bu adlardaki eski dosyaları yeniden yazar.** Hızlı kontrol için `bash tests/deneyleri_calistir.sh --quick` komutu da aynı adları kullanır. Teslim paketindeki ölçümler ayrı `deney_kayitlari/logs/` dizininde korunur.

| Deney | Üreticiler | Tüketiciler | Tampon | Kilit döngüsü |
|---|---|---|---|---|
| 1 · Düşük yük | 2 × 10 ms | 2 × 10 ms | A (6) | 0 |
| 2 · Yüksek yük | 10 × 10 ms | 10 × 10 ms | A (20) | 0 |
| 3 · Kontrollü kilitlenme | 4 × 10 ms | 5 × 10 ms | A (5), B (5) | 1 |
| 4 · Darboğaz | 4 × 50 ms | 10 × 10 ms | A (5) | 0 |
| 5 · Döngüsel bağımlılık | 2 × 100 ms | 10 × 10 ms | A (5), B (5) | 0 |

Üçüncü deneyi tek başına çalıştırmak için aşağıdaki komutu kullanın.

```bash
mkdir -p logs
./simulator --run configs/experiment3.txt --deadlock-demo --log logs/kilit.log
```

Deney 3’te C1 ile C2 ikinci kilidi zıt sırada ister. İzleyici bekleme döngüsünü saptar. İkinci kilidi zamanında alamayan çalışan ilk kilidini bırakır. Deney 5’te ise giriş kilidi aktarım öncesinde bırakılır.

## Ölçümleri okuma

- Verim, tamamlanan aktarımlar ile nihai tüketim toplamının geçen saniyeye bölümüdür. Nihai tüketim hızı yalnızca sistemden çıkan öğeleri sayar.
- Ortalama bekleme, toplam bloke süresinin kaydedilen bekleme sayısına bölümüdür. Planlı uyku süreleri bu hesaba katılmaz.
- Kilitlenme sıklığı dakika başına olay sayısıdır. CPU yüzdesinde bir çekirdeğin tam kullanımı %100’e karşılık gelir.
- Zamanlama ve kilit çekişmesi her çalıştırmada değişebilir.

## Dosyalar

- `src/` ve `src/common/` altında kaynaklar ve başlıklar, `configs/` altında deney ayarları, `tests/` altında testler bulunur.
- [Linux derlemesi ve deneyler](https://github.com/tunahanteber/60.grup/actions/runs/51904542228) 26 Aralık 2026 tarihli ölçümlere karşılık gelir.
- SABİS paketinde teknik rapor `docs/REPORT.pdf`, son derleme ve test çıktısı `terminal_ciktisi.txt`, tam günlükler ve iki CSV tablosu `deney_kayitlari/` altındadır.
