#!/usr/bin/env bash
# Her testin geçici dosyaları ayrı tutulur. Asıl yapılandırma değişmez.
set -eu
program=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
count=0

passed() {
    count=$((count + 1))
    printf 'OK %02d  %s\n' "$count" "$1"
}

reject() {
    local label=$1 message=$2
    cat > "$tmp/input"
    if "$program" --check "$tmp/input" > "$tmp/out" 2>&1; then
        echo "Hata: $label kabul edildi." >&2
        exit 1
    fi
    if ! grep -Fq "$message" "$tmp/out"; then
        echo "Beklenen hata bulunamadı: $label" >&2
        cat "$tmp/out" >&2
        exit 1
    fi
    passed "$label"
}

sample=configs/example.txt
"$program" --check "$sample" > "$tmp/out"
grep -Fxq 'Çalışma süresi: 20 saniye' "$tmp/out"
grep -Fxq 'Tampon A: 22' "$tmp/out"
grep -Fxq 'Tampon B: 12' "$tmp/out"
grep -Fxq 'İş parçacığı sayısı: 6' "$tmp/out"
grep -Fxq 'B>C3>A  (2 ms)' "$tmp/out"
passed 'Yönerge örneği, yorumlar ve aktarma'

{ printf '\357\273\277'; sed 's/$/\r/' "$sample"; } > "$tmp/input"
"$program" --check "$tmp/input" > "$tmp/windows"
cmp "$tmp/windows" "$tmp/out"
passed 'Windows satır sonları ve UTF-8 BOM'

# Zamanlar önce gelebilir. P10 ve C10 ayrı çalışanlardır.
cat > "$tmp/input" <<'CFG'
C10 : 10
P10 : 10
P1:10
A > C10
P10 > A
P1>A
t : 60
A [ 6 ]
CFG
"$program" --check "$tmp/input" > "$tmp/out"
grep -Fxq 'İş parçacığı sayısı: 3' "$tmp/out"
grep -Fxq 'A>C10  (10 ms)' "$tmp/out"
grep -Fxq 'P10>A  (10 ms)' "$tmp/out"
passed 'Değişik sıra, boşluklar ve çok basamaklı kimlikler'

reject 'İki çalışan' 'En az 3' < <(printf 'A[1]\nt:2\nP1>A\nA>C1\nP1:1\nC1:1\n')
reject 'Tanımsız hedef' 'tanımsız tampon' < <(sed 's/B>C3>A/B>C3>Z/' "$sample")
reject 'Eksik süre' 'C3 için süre eksik' < <(sed '/^C3:/d' "$sample")
reject 'Eksik bağlantı' 'P3 için bağlantı eksik' < <(sed '/^P3>/d' "$sample")
reject 'Yinelenen bağlantı' 'iki bağlantı' < <(cat "$sample"; echo 'P1>B')
reject 'Yinelenen süre' 'iki süre' < <(cat "$sample"; echo 'P1:10')
reject 'Yinelenen tampon' 'iki kez' < <(cat "$sample"; echo 'A[30]')
reject 'Sıfır kapasite' 'Satır 2:' < <(sed 's/A\[22\]/A[0]/' "$sample")
reject 'Negatif süre' 'pozitif' < <(sed 's/t:20/t:-1/' "$sample")
reject 'Tamsayı taşması' 'pozitif' < <(sed 's/C3:2/C3:99999999999999999999/' "$sample")
reject 'Eksik toplam süre' 'Toplam süre eksik' < <(sed '/^t:/d' "$sample")
reject 'Bozuk bağlantı' 'hedefi geçersiz' < <(sed 's/B>C3>A/B>C3>A>B/' "$sample")
reject 'Bilinmeyen satır' 'Bilinmeyen' < <(cat "$sample"; echo 'hatalı')
printf '%d test geçti.\n' "$count"
