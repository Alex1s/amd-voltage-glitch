#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
#include <immintrin.h>

int parse_limit_arg(int argc, char *argv[], uint32_t *limit_out)
{
    if (argc != 2)
    {
        fprintf(stderr, "Error: exactly one argument (limit) is required.\n");
        fprintf(stderr, "Usage: %s [limit]\n", argv[0]);
        return 1;
    }

    char *endptr = NULL;
    uint64_t arg = strtoull(argv[1], &endptr, 0);  // base 0 allows decimal and hex

    if (*endptr != '\0')
    {
        fprintf(stderr, "Error: invalid number format: '%s'\n", argv[1]);
        return 2;
    }

    if (arg > 0xFFFFFFFFu)
    {
        fprintf(stderr, "Error: value exceeds 32-bit unsigned integer max: %" PRIu64 "\n", arg);
        return 3;
    }

    if (arg == 0)
    {
        fprintf(stderr, "Error: value is zero\n");
        return 4;
    }

    *limit_out = (uint32_t)arg;
    return 0;  // Success
}

__attribute__((naked, noinline))
int action_asm_naked
(
    const __m512i *expected __attribute__((unused)),  // -> rdi (zmm1)
    const __m512i *one __attribute__((unused)),  // -> rsi (zmm2)
    uint64_t limit __attribute__((unused))  // -> rdx
)
{
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"

        // Load zmm0 = *counter, zmm1 = *one, zmm2 = *expected
        "vmovdqu32 zmm1, ZMMWORD PTR [rdi]\n\t"
        "vmovdqu32 zmm2, ZMMWORD PTR [rsi]\n\t"


        // Loop: counter += one, limit--
        "loop:\n\t"

        // zero zmm0 so we see if a error happens
        "vpxord zmm0, zmm0, zmm0\n\t"

        // 512 bits is 64 bytes is one cachline
        // flush so we load from DRAM
        "clflush BYTE PTR [rdi]\n\t"

        // load from DRAM
        "vmovdqu32 zmm0, ZMMWORD PTR [rdi]\n\t"

        // simulate failt for debugging by adding one to the just loaded value
        // "vpaddd    zmm0, zmm0, zmm2\n\t"

        // check if we load correctly
        "vpcmpeqd  k1, zmm0, zmm1\n\t"
        "kmovw     eax, k1\n\t"
        "cmp       eax, 0xFFFF\n\t"
        "je        loop_continue\n\t"

        // if error return error
        "mov rax, 1\n\t"
        "ret\n\t"

        // else continue
        "loop_continue:\n\t"
        "dec       rdx\n\t"
        "jnz       loop\n\t"

        "mov rax, 0\n\t"
        "ret\n\t"

        ".att_syntax prefix\n\t"
    );
}

int main(int argc, char *argv[])
{
    uint32_t limit = 0;
    int status = parse_limit_arg(argc, argv, &limit);

    if (status != 0)
    {
        return status;
    }

    printf("Loading %" PRIu32 " many times\n", limit);

    __m512i one = _mm512_set1_epi32(1);
    __m512i expected = _mm512_set1_epi32(0X55555555);

    if (action_asm_naked(&expected, &one, limit))
    {
        printf("Mismatch!\n");
        return -1;
    }
    printf("Counter test completed successfully!\n");

    return 0;
}
