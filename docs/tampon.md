# Sınırlı tampon, üretici ve tüketici

## Derleme ve test

Ubuntu veya WSL içinde, depo kökünde çalıştırın.

```bash
make clean && make && make test
bash tests/tampon_test.sh
```

İlk komut yapılandırma denetimlerini, ikinci komut altı tampon testini çalıştırır. Test programı build/tampon_test altında oluşur. Betik, asılı kalan bir testi 20 saniye sonra durdurur. Bu süre deney süresi değildir. Beş performans deneyi ayrı ayrı 60 saniye çalıştırılacaktır.

## Bir öğenin yolu

Tampon, dizinin sonuna geldiğinde başına dönen bir FIFO kuyruğudur. head okunacak öğeyi, tail sıradaki yazma yerini, count mevcut öğe sayısını gösterir. Doluluk kontrolü, indisin ilerlemesi ve sayaçların güncellenmesi tek mutex ile korunur.

- Üretici önce kendi aralığı kadar bekler. Kuyruk doluysa not_full koşulunda uyur. Başarılı ekleme not_empty ile bir tüketiciyi uyandırır.
- Tüketici boş kuyrukta not_empty koşulunda uyur. Çıkarma işleminden sonra not_full ile bir üreticiyi uyandırır. İşlem süresi boyunca tampon kilidi serbesttir.
- Koşul değişkeninde beklemek mutex'i bırakır. Uyanan iş parçacığı mutex'i yeniden alır. Örneğin iki tüketiciden biri son öğeyi bu arada almış olabilir. Bu nedenle her çalışan koşulu while içinde tekrar sınar.
- B>C3>A bağlantısında C3, B'den 41 alırsa işlem süresinin sonunda A'ya 42 yazar. Sayıyı bir artırmak bu projede seçilen örnek işlemdir. INT_MAX değerinden sonra 1 gelir. C3, A'da boş yer beklerken B'yi kilitli tutmaz.

Her tampon başlangıçta boştur. Dolayısıyla eklenenler eksi çıkarılanlar mevcut öğe sayısına eşit olmalıdır. Bu değer sıfır ile kapasite arasında kalır.

## Ana programa bağlama

1. Yapılandırmadaki pozitif kapasiteler için birer Buffer oluşturun. Örneğin A'nın indisi 0'dır. buffer_init sonucunu denetleyin.
2. Ortak bir atomic_bool durma bayrağını false ile başlatın. Her çalışan için ayrı, sıfırlanmış Worker ayırın. config, stop ve geçerli tampon adreslerini bağlayın. Girişi veya çıkışı olmayan tarafta NULL bırakın.
3. Her Worker adresini pthread_create çağrısına verin. P için producer_run, C için consumer_run kullanın. Tüm kayıtların ömrü ilgili pthread_join sonuna dek sürmelidir.
4. Süre dolunca önce bayrağı atomic_store ile true yapın. Ardından tüm etkin tamponları buffer_close ile kapatın. Kuyruğun boşalmasını beklemeden koşul değişkenlerinde bekleyenlerin tamamını uyandırın. İşlem uykusu en çok 20 ms'lik parçalarla durma isteğini kontrol eder.
5. Başlatılan her çalışanı pthread_join ile bekleyin. Hata kodlarını ve sayaçları okuyun. Sonra buffer_destroy ile kurulu tamponları ve config_free ile ayarları serbest bırakın. Kısmi başlatma hatasında da aynı sırayı uygulayın.

## İzleme ve ölçüm

Worker.observer henüz bağlanmamışsa sıfır bırakılabilir. Bağlandığında context alanı çalışan kimliğini içermelidir. Olay işlevi tampon kilidi altında çağrılabilir. Olay işlevinin yeniden tampon kilidi alması veya başka bir çalışanı beklemesi kilitlenmeye yol açabilir. İzleyici kayıtlarını kısa bir işlemle güncelleyin.

| Olay | Anlamı |
|---|---|
| BUF_CONTENDED | İlk mutex denemesi başarısız oldu. Kilit için bekleme başlar. |
| BUF_LOCKED | Mutex alındı. Varsa kilit beklemesi biter. |
| BUF_WAIT_FULL, BUF_WAIT_EMPTY | Yer veya veri için koşul beklemesi başlar. |
| BUF_RELEASE | Mantıksal kilit bırakma kaydıdır. Koşul beklemesinden veya mutex açılmadan hemen önce oluşur. |
| BUF_RESUMED | Koşul beklemesi bitti ve kilit yeniden alındı. |
| BUF_PUT, BUF_TAKE | Öğe eklendi veya çıkarıldı. value alanı öğe değeridir. |

Koşul beklemesini ve mutex çekişmesini ayrı ölçün. Çalışanın planlı uykusunu bekleme olaylarına katmayın. Tek bir dolu veya boş tampon olayı kilitlenme kanıtı değildir.

produced başarılı eklemeleri, consumed başarılı çıkarmaları, completed işlemi biten tüketimleri sayar. Bir tüketici süre dolduğunda hâlâ işlem yapıyor olabilir. Aktarmalı tüketicilerde tamamlanma, hedefe başarılı yazma anıdır.

## Testlerin kapsamı

1. Kapasite denetimi, FIFO sırası, dairesel dizinin başa dönmesi ve kapalı tampon.
2. Kapasitesi bir olan dolu tamponda bekleyen üç üreticinin kapanışı.
3. Boş tamponda bekleyen üç tüketicinin kapanışı.
4. Örnek ayar dosyasından C3 bağlantısı, değer dönüşümü ve kilitlerin bağımsızlığı.
5. Üretici ile tüketicinin aynı anda çalışması ve sayaçların tutarlılığı.
6. Dört üreticinin 12.000 benzersiz değeri dört tüketiciye aktarması. Her değer aralık ve tekrar açısından kontrol edilir. İşler bittiğinde tampon boş olmalıdır.
