# GitHub'a ekleme - kısa uygulama sırası

1. GitHub davetini kabul et. Kendi hesabından katkı yapman gerekiyor.
2. Ubuntu/WSL terminalinde `git clone https://github.com/tunahanteber/60.grup.git` ile projeyi indir. Zaten indirdiysen tekrar klonlama; `git status` kontrol et.
3. `cd 60.grup && git switch -c feat/izleme` komutuyla dalını oluştur. Dal mevcutsa `git switch feat/izleme` kullan.
4. **Yalnız izleme modülünden gelen** `src/monitor.*`, `src/logger.*`, `src/deadlock.*`, `src/metrics.*`, `configs/experiment*.txt`, `tests/izleme*` ve `docs/izleme.md` dosyalarını repoda karşılık gelen klasörlere kopyala. Diğer üyelerin `src/main.c`, `config.c`, `buffer.c`, `producer.c`, `consumer.c` dosyalarını üzerine yazma.
5. `make clean && make && make test` çalıştır. Sonra `bash tests/izleme_test.sh` çalıştır. Hata varsa önce derleyici çıktısını ekipte paylaş, commit'e hazır deme.
6. Ekip main.c üzerinde izleme arayüzünü bağlamalı: `monitor_init`, her worker için `monitor_observer`, deney 3 için `deadlock_probe`, süre sonunda `metrics_report` ve temiz kapanış. Örnek görmek için ayrı çalışan proje kopyasındaki `src/main.c`'yi inceleyebilirsiniz; ana repo üzerine otomatik geçirmeyin.
7. Entegrasyon başarılı ve Tunahan onayladıktan sonra **kendi hesabınla** `git add src/monitor.* src/logger.* src/deadlock.* src/metrics.* configs/experiment*.txt tests/izleme* docs/izleme.md` ardından `git commit -m "İzleme, kilitlenme tespiti ve deney ayarları"` ve `git push -u origin feat/izleme` çalıştır.
8. GitHub'da pull request açıp Tunahan'a inceleme için gönder. `git log --format='%h %an %s' -n 10` çıktısında adının bulunması gerektiğini kontrol et.

**Not:** Ahmet'in kurulum rehberi ilk aşamada commit etmeden durum bildirilmesini söylüyor. Ancak teslimde yönerge üç üyenin de commit'ini zorunlu tutuyor. Bu yüzden ekip onayı ve test sonrasında commit/push gerekli.
