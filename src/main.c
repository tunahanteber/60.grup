#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "--check") != 0) {
        fprintf(stderr, "Kullanım: %s --check configs/example.txt\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Ayarları iş parçacığı başlatmadan doğrula ve kontrol için listele.
    Config config = {0};
    if (!config_load(argv[2], &config))
        return EXIT_FAILURE;
    config_print(&config);
    config_free(&config);
    puts("Yapılandırma geçerli.");
    return EXIT_SUCCESS;
}
