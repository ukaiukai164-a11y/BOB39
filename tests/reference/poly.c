// Host-only deterministic dependency injection for tevador/polyseed.
#include <polyseed.h>
#include <openssl/evp.h>
#include <utf8proc.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t fixture[19];
static uint64_t fixture_time;

static void dummy_bytes(void *out, size_t size) {
    if (size != sizeof(fixture)) abort();
    memcpy(out, fixture, size);
}

static uint64_t dummy_time(void) { return fixture_time; }
static void wipe(void *ptr, size_t len) { OPENSSL_cleanse(ptr, len); }

static void kdf(const uint8_t *password, size_t password_size, const uint8_t *salt,
                size_t salt_size, uint64_t rounds, uint8_t *key, size_t size) {
    if (PKCS5_PBKDF2_HMAC((const char *)password, password_size, salt, salt_size,
                          rounds, EVP_sha256(), size, key) != 1) abort();
}

static size_t copy_normalized(uint8_t *text, polyseed_str out) {
    if (text == NULL) abort();
    size_t len = strlen((char *)text);
    if (len >= POLYSEED_STR_SIZE) abort();
    memcpy(out, text, len + 1);
    free(text);
    return len;
}

static size_t nfc(const char *s, polyseed_str out) {
    return copy_normalized(utf8proc_NFC((const uint8_t *)s), out);
}
static size_t nfkd(const char *s, polyseed_str out) {
    return copy_normalized(utf8proc_NFKD((const uint8_t *)s), out);
}

// Enumerate all birthday codes for a public fixture, reporting only ambiguous ones.
static int scan_birthdays(const polyseed_lang *english) {
    for (unsigned b = 0; b < 1024; ++b) {
        fixture_time = UINT64_C(1635768000) + UINT64_C(2629746) * b;
        polyseed_data *seed = NULL;
        if (polyseed_create(0, &seed) != POLYSEED_OK) return 1;
        polyseed_str phrase;
        if (!polyseed_encode(seed, english, POLYSEED_MONERO, phrase)) return 1;
        polyseed_free(seed);
        polyseed_data *decoded = NULL;
        const polyseed_lang *language = NULL;
        polyseed_status status = polyseed_decode(phrase, POLYSEED_MONERO, &language, &decoded);
        if (status == POLYSEED_ERR_MULT_LANG) printf("%u\n", b);
        else if (status == POLYSEED_OK && language == english) polyseed_free(decoded);
        else return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (scanf("%" SCNu64, &fixture_time) != 1) return 1;
    for (size_t i = 0; i < sizeof(fixture); ++i) {
        if (scanf("%2hhx", &fixture[i]) != 1) return 1;
    }

    polyseed_dependency deps = {dummy_bytes, kdf, wipe, nfc, nfkd, dummy_time, NULL, NULL};
    polyseed_inject(&deps);
    const polyseed_lang *english = NULL;
    for (int i = 0; i < polyseed_get_num_langs(); ++i) {
        const polyseed_lang *lang = polyseed_get_lang(i);
        if (strcmp(polyseed_get_lang_name_en(lang), "English") == 0) english = lang;
    }
    if (english == NULL) return 1;
    if (argc == 2 && !strcmp(argv[1], "--scan")) return scan_birthdays(english);
    if (argc != 1) return 1;

    polyseed_data *seed = NULL;
    if (polyseed_create(0, &seed) != POLYSEED_OK) return 1;
    polyseed_str phrase;
    if (polyseed_encode(seed, english, POLYSEED_MONERO, phrase) == 0) return 1;
    polyseed_free(seed);

    polyseed_data *restored = NULL;
    if (polyseed_decode_explicit(phrase, POLYSEED_MONERO, english, &restored) != POLYSEED_OK)
        return 1;
    polyseed_storage bytes;
    polyseed_store(restored, bytes);
    fixture[18] &= 63;
    if (memcmp(bytes + 10, fixture, sizeof(fixture)) || (bytes[9] & ~3)
        || polyseed_is_encrypted(restored)) return 1;
    uint8_t key[32];
    polyseed_keygen(restored, POLYSEED_MONERO, sizeof(key), key);
    uint64_t birthday = polyseed_get_birthday(restored);
    polyseed_free(restored);

    if (polyseed_decode_explicit(phrase, POLYSEED_AEON, english, &restored) != POLYSEED_ERR_CHECKSUM)
        return 1;
    polyseed_str altered;
    const char *rest = strchr(phrase, ' ');
    if (rest == NULL) return 1;
    snprintf(altered, sizeof(altered), "%s%s", strncmp(phrase, "abandon ", 8) ? "abandon" : "zoo", rest);
    if (polyseed_decode_explicit(altered, POLYSEED_MONERO, english, &restored) != POLYSEED_ERR_CHECKSUM)
        return 1;

    // Encode a valid but unsupported user-feature bit, then restore with default features.
    if (polyseed_enable_features(1) != 1 || polyseed_create(1, &seed) != POLYSEED_OK) return 1;
    polyseed_encode(seed, english, POLYSEED_MONERO, altered);
    polyseed_free(seed);
    polyseed_enable_features(0);
    if (polyseed_decode_explicit(altered, POLYSEED_MONERO, english, &restored) != POLYSEED_ERR_UNSUPPORTED)
        return 1;

    printf("%s\n%" PRIu64 " ", phrase, birthday);
    for (size_t i = 0; i < sizeof(key); ++i) printf("%02x", key[i]);
    putchar('\n');
    return 0;
}
