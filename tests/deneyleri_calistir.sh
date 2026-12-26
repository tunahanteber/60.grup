#!/usr/bin/env bash
set -euo pipefail

# Varsayılan: ödevdeki 60 saniyelik deneyler.
# --quick: yalnızca kodun çalıştığını görmek için kısa kontrol.
cd "$(dirname "$0")/.."
if [[ "${1:-}" != "" && "${1:-}" != "--quick" ]]; then
    echo "Kullanım: bash tests/deneyleri_calistir.sh [--quick]" >&2
    exit 2
fi

if [[ ! -x ./simulator ]]; then
    make
fi
mkdir -p logs

for n in 1 2 3 4 5; do
    args=(--run "configs/experiment${n}.txt" --log "logs/deney${n}.log")
    if [[ "${1:-}" == "--quick" ]]; then
        args+=(--seconds 0.7)
    fi
    if [[ "$n" -eq 3 ]]; then
        args+=(--deadlock-demo)
        expected=1
    else
        expected=0
    fi

    # Bir program kilitli kalırsa testin süresiz sürmesini engelle.
    if ! timeout 80s ./simulator "${args[@]}" >"logs/deney${n}_ozet.txt" 2>&1; then
        echo "Deney $n çalıştırılamadı. logs/deney${n}_ozet.txt dosyasına bak." >&2
        exit 1
    fi
    if ! grep -Fq "Kilitlenme sayısı: $expected" "logs/deney${n}_ozet.txt"; then
        echo "Deney $n: beklenmeyen kilitlenme sonucu." >&2
        exit 1
    fi
    if ! grep -Fq "Verim (iş/sn):" "logs/deney${n}_ozet.txt"; then
        echo "Deney $n: performans özeti oluşmamış." >&2
        exit 1
    fi
    echo "Deney $n tamamlandı (kilitlenme: $expected)."
done

if [[ "${1:-}" == "--quick" ]]; then
    echo "Kısa çalışma kontrolü başarılı. Bu çıktılar 60 saniyelik deneylerin yerine geçmez."
else
    echo "Beş deneyin günlükleri ve özetleri logs/ klasöründe."
fi
