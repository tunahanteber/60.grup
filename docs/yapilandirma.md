# 60. Grup | Yapılandırma denetimi

Projenin kök dizininde, Ubuntu terminalinde çalıştırın.

```bash
make
./simulator --check configs/example.txt
make test
```

`--check` yalnızca dosyayı doğrular ve okunan değerleri gösterir. Süre dolana kadar beklemez ve iş parçacığı başlatmaz. Hatalı ayarlarda başarısız çıkış kodu verir. `make clean` derleme çıktılarını kaldırır.

## Dosya biçimi

| Satır | Etkisi |
|---|---|
| A[22] | A tamponunun kapasitesi 22 öğedir. |
| t:20 | Çalışma süresi 20 saniyedir. Deneylerde t:60 kullanılır. |
| P1>A | P1, A'ya yazar. |
| A>C1 | C1, A'dan okur. |
| B>C3>A | C3, B'den alır ve işledikten sonra A'ya yazar. |
| P1:2 | P1'in üretim aralığı 2 ms'dir. |
| C3:2 | C3'ün işlem süresi 2 ms'dir. |

Boş satırlar ve // ile başlayan yorum kısımları atlanır. Dosya sırası serbesttir. Her çalışanın tek bağlantısı ve tek süresi olmalıdır. Toplam en az üç çalışan gerekir. İzleyici bu sayıya dahil edilmez.

Bu sürümde tampon adları A–Z arası tek büyük harftir. P ve C harflerinden sonraki kimlik numarası, kapasite ve süre için pozitif tamsayı kullanılır. Bunlar ayrıştırıcının tasarım tercihleridir.

## Modüller ayarları nasıl kullanacak?

1. Ana program sıfırlanmış bir Config yapısını config_load ile doldurur. Okuma başarısızsa çalışan başlatmaz.
2. Tampon kodu bir harfin kapasitesini capacity[harf - 'A'] ile bulur. Kapasite sıfırsa o tampon tanımlı değildir.
3. WorkerConfig içinde input sıfırsa üretici, output sıfırsa son tüketici, ikisi de doluysa aktarma yapan tüketici söz konusudur. Boş alanlar tampon dizisine indeks olarak verilmez.
4. İzleme kodu çalışan kimliği için kind ile id alanlarını birlikte kullanır. P1 ve C1 farklıdır.
5. Ayarların belleği config_free ile bırakılır. İş parçacıkları eklendiğinde bu işlem tüm çalışanlar sonlandıktan sonra yapılacaktır.

## Elle kontrol

Örnek dosyanın bir kopyasında B>C3>A satırını B>C3>Z olarak değiştirin. Z tanımlanmadığı için denetim C3'ün satırını bildirmelidir. Z için bir kapasite eklerseniz hata kalkar. Bu kontrol, akışın çalışma zamanında ilerleyeceğini garanti etmez.

## Veri akışı uyarıları

Tamponlar boş başlar. P1 yalnızca A'ya yazıyor ve bütün tüketiciler B'den
okuyorsa dosyanın biçimi geçerlidir. Ancak B'ye veri ulaşmaz ve A dolduğunda
P1 bekler. Program bu iki durumu standart hata akışına ayrı ayrı yazar.
Uyarılar, özellikle beklemeyi sınamak için kurulan senaryoları durdurmaz.

Denetim aktarım yollarını da izler. Örneğin P1>A, A>C1>B ve B>C2 bağlantıları
varsa B'ye veri ulaşabilir. Kaynaksız bir aktarım döngüsü ise ilk öğeyi kendi
kendine üretemez. Bu denetim çalışma sırasında hız, zamanlama veya karşılıklı
kilit bekleme sorunları yaşanıp yaşanmayacağını belirlemez.
