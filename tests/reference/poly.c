// Host-only deterministic dependency injection for tevador/polyseed.
#include <polyseed.h>
#include <polyseed/src/lang.h>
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

enum language_result { UNIQUE, FRENCH_BAD_CHECKSUM, FRENCH_VALID };

static int check_languages(const char *phrase, const polyseed_lang *english,
                           enum language_result result) {
    polyseed_data *seed = NULL;
    const polyseed_lang *detected = NULL;
    polyseed_status status = polyseed_decode(phrase, POLYSEED_MONERO, &detected, &seed);
    if (status == POLYSEED_OK) polyseed_free(seed);
    if (status != (result == UNIQUE ? POLYSEED_OK : POLYSEED_ERR_MULT_LANG)
        || (result == UNIQUE && detected != english)) return 0;

    // Check the explicit result for every dictionary. A French candidate may
    // fail the checksum (two tracked rows) or pass (one supplemental witness).
    int saw_french = 0;
    for (int i = 0; i < polyseed_get_num_langs(); ++i) {
        const polyseed_lang *language = polyseed_get_lang(i);
        int french = strcmp(polyseed_get_lang_name_en(language), "French") == 0;
        saw_french |= french;
        polyseed_status expected = POLYSEED_ERR_LANG;
        if (language == english) expected = POLYSEED_OK;
        else if (french && result == FRENCH_BAD_CHECKSUM) expected = POLYSEED_ERR_CHECKSUM;
        else if (french && result == FRENCH_VALID) expected = POLYSEED_OK;
        seed = NULL;
        status = polyseed_decode_explicit(phrase, POLYSEED_MONERO, language, &seed);
        int matches = 1;
        if (status == POLYSEED_OK && french && result == FRENCH_VALID) {
            polyseed_storage bytes;
            polyseed_store(seed, bytes);
            // The supplemental witness has birthday 60, zero features and
            // distinct secret material under the French interpretation.
            matches = bytes[8] == 60 && bytes[9] == 0
                && memcmp(bytes + 10, fixture, sizeof(fixture)) != 0;
        }
        if (status == POLYSEED_OK) polyseed_free(seed);
        if (!matches) return 0;
        if (status != expected) {
            fprintf(stderr, "%s: expected status %d, got %d\n",
                    polyseed_get_lang_name_en(language), (int)expected, (int)status);
            return 0;
        }
    }
    return saw_french;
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
    polyseed_dependency deps = {dummy_bytes, kdf, wipe, nfc, nfkd, dummy_time, NULL, NULL};
    polyseed_inject(&deps);
    const polyseed_lang *english = NULL;
    for (int i = 0; i < polyseed_get_num_langs(); ++i) {
        const polyseed_lang *lang = polyseed_get_lang(i);
        if (strcmp(polyseed_get_lang_name_en(lang), "English") == 0) english = lang;
    }
    if (english == NULL) return 1;
    if (argc == 2 && !strcmp(argv[1], "--word-maps")) {
        for (int i = 0; i < polyseed_get_num_langs(); ++i) {
            const polyseed_lang *other = polyseed_get_lang(i);
            if (other == english) continue;
            printf("%s", polyseed_get_lang_name_en(other));
            for (int j = 0; j < POLYSEED_LANG_SIZE; ++j) {
                printf(" %d", polyseed_lang_find_word(other, english->words[j]));
            }
            putchar('\n');
        }
        return 0;
    }
    if (scanf("%" SCNu64, &fixture_time) != 1) return 1;
    for (size_t i = 0; i < sizeof(fixture); ++i) {
        if (scanf("%2hhx", &fixture[i]) != 1) return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--scan")) return scan_birthdays(english);
    enum language_result result = UNIQUE;
    if (argc == 2 && !strcmp(argv[1], "--expect-ambiguous")) result = FRENCH_BAD_CHECKSUM;
    else if (argc == 2 && !strcmp(argv[1], "--check-dual")) result = FRENCH_VALID;
    else if (argc != 1) return 1;

    polyseed_data *seed = NULL;
    if (polyseed_create(0, &seed) != POLYSEED_OK) return 1;
    polyseed_str phrase;
    if (polyseed_encode(seed, english, POLYSEED_MONERO, phrase) == 0) return 1;
    polyseed_free(seed);
    if (!check_languages(phrase, english, result)) return 1;

    polyseed_data *restored = NULL;
    if (polyseed_decode_explicit(phrase, POLYSEED_MONERO, english, &restored) != POLYSEED_OK)
        return 1;
    polyseed_storage bytes;
    polyseed_store(restored, bytes);
    fixture[18] &= 63;
    if (memcmp(bytes + 10, fixture, sizeof(fixture)) || (bytes[9] & ~3)
        || polyseed_is_encrypted(restored)) return 1;
    if (result == FRENCH_VALID) {
        polyseed_free(restored);
        return bytes[8] == 60 && bytes[9] == 0 ? 0 : 1;
    }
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
