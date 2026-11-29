// Tests nativos de la lógica de actualización remota (fw_update_logic.h y fw_env_marker.h).
#include <unity.h>
#include <stdio.h>
#include <string.h>
#include "fw_update_logic.h"
#include "fw_env_marker.h"

void setUp(void) {}
void tearDown(void) {}

static const char *ENV = "esp32-8048S070C";

// ── versiones ─────────────────────────────────────────────────────────────
void test_version_parse() {
  FwVersion v = fw_parse_version("v1.2.3");
  TEST_ASSERT_TRUE(v.valid);
  TEST_ASSERT_EQUAL(1, v.major); TEST_ASSERT_EQUAL(2, v.minor); TEST_ASSERT_EQUAL(3, v.patch);
  TEST_ASSERT_TRUE(fw_parse_version("1.10.12").valid);
  TEST_ASSERT_TRUE(fw_parse_version("v2.0.0-beta.1").prerelease);
  TEST_ASSERT_TRUE(fw_parse_version("1.1").valid);
  TEST_ASSERT_TRUE(fw_parse_version("1.1.0+3.gabc1234.dirty").valid);   // build de desarrollo
  TEST_ASSERT_FALSE(fw_parse_version("").valid);
  TEST_ASSERT_FALSE(fw_parse_version(nullptr).valid);
  TEST_ASSERT_FALSE(fw_parse_version("latest").valid);
  TEST_ASSERT_FALSE(fw_parse_version("1.x.0").valid);
  TEST_ASSERT_FALSE(fw_parse_version("1.0.0abc").valid);
}

void test_is_newer() {
  TEST_ASSERT_TRUE(fw_is_newer("1.0.0", "v1.0.1"));
  TEST_ASSERT_TRUE(fw_is_newer("1.9.9", "v1.10.0"));          // comparación numérica, no de texto
  TEST_ASSERT_FALSE(fw_is_newer("1.1.0", "v1.1.0"));
  TEST_ASSERT_FALSE(fw_is_newer("1.2.0", "v1.1.0"));
  TEST_ASSERT_FALSE(fw_is_newer("1.1.0+5.gabc1234", "v1.1.0")); // una build de desarrollo no «se actualiza» a su base
  TEST_ASSERT_TRUE(fw_is_newer("1.1.0-beta", "v1.1.0"));      // una prerelease es menor que la final
  TEST_ASSERT_FALSE(fw_is_newer("1.0.0", "latest"));          // ante la duda, no se ofrece
}

// ── selección del binario ─────────────────────────────────────────────────
void test_asset_matches() {
  TEST_ASSERT_TRUE(fw_asset_matches("edubell_esp32-8048S070C_v1.1.0.bin", ENV));
  TEST_ASSERT_FALSE(fw_asset_matches("edubell_esp32-8048S070C_v1.1.0.bin", "otra_placa"));
  TEST_ASSERT_FALSE(fw_asset_matches("edubell_esp32-8048S070C_v1.1.0.bin", "esp32"));        // prefijo parcial
  TEST_ASSERT_FALSE(fw_asset_matches("edubell_esp32-8048S070C_v1.1.0.elf", ENV));
  TEST_ASSERT_FALSE(fw_asset_matches("edubell-completo_esp32-8048S070C_v1.1.0.bin", ENV));  // imagen para esptool: no es OTA
  TEST_ASSERT_FALSE(fw_asset_matches("SHA256SUMS.txt", ENV));
  TEST_ASSERT_FALSE(fw_asset_matches("edubell_esp32-8048S070C_v1.1.0.bin", ""));
  TEST_ASSERT_FALSE(fw_asset_matches(nullptr, ENV));
}

static const char *RELEASE_JSON = R"JSON({
 "html_url":"https://github.com/reasol-edu/edubell/releases/tag/v1.1.0",
 "author":{"login":"github-actions[bot]"},
 "tag_name":"v1.1.0","draft":false,"prerelease":false,
 "assets":[
  {"name":"edubell-completo_esp32-8048S070C_v1.1.0.bin","size":2215824,
   "browser_download_url":"https://github.com/reasol-edu/edubell/releases/download/v1.1.0/edubell-completo_esp32-8048S070C_v1.1.0.bin"},
  {"name":"edubell_esp32-8048S070C_v1.1.0.bin","size":2150288,
   "digest":"sha256:BF33E87B512AB112004667143326256D627EF24DA25B483106E03D6CD46787C9",
   "browser_download_url":"https://github.com/reasol-edu/edubell/releases/download/v1.1.0/edubell_esp32-8048S070C_v1.1.0.bin"}
 ],
 "body":"## notas"
})JSON";

void test_parse_release() {
  FwRelease r;
  TEST_ASSERT_TRUE(fw_parse_release(RELEASE_JSON, ENV, r));
  TEST_ASSERT_EQUAL_STRING("v1.1.0", r.tag);
  TEST_ASSERT_EQUAL_STRING("edubell_esp32-8048S070C_v1.1.0.bin", r.asset_name);
  TEST_ASSERT_EQUAL_UINT32(2150288, r.asset_size);
  TEST_ASSERT_TRUE(r.has_digest);
  TEST_ASSERT_EQUAL_STRING("bf33e87b512ab112004667143326256d627ef24da25b483106e03d6cd46787c9", r.sha256);  // minúsculas
  TEST_ASSERT_FALSE(fw_parse_release(RELEASE_JSON, "otra_placa", r));
  TEST_ASSERT_FALSE(fw_parse_release("no es json", ENV, r));
}

void test_parse_release_rejects_http_and_empty() {
  FwRelease r;
  TEST_ASSERT_FALSE(fw_parse_release(
      R"({"tag_name":"v1.0.0","assets":[{"name":"edubell_esp32-8048S070C_v1.0.0.bin","size":10,"browser_download_url":"http://x/a.bin"}]})", ENV, r));
  TEST_ASSERT_FALSE(fw_parse_release(
      R"({"tag_name":"v1.0.0","assets":[{"name":"edubell_esp32-8048S070C_v1.0.0.bin","size":0,"browser_download_url":"https://x/a.bin"}]})", ENV, r));
  TEST_ASSERT_FALSE(fw_parse_release(R"({"tag_name":"v1.0.0","draft":true,"assets":[]})", ENV, r));
}

static const char *LIST_JSON = R"JSON([
 {"tag_name":"v1.0.0","assets":[{"name":"edubell_esp32-8048S070C_v1.0.0.bin","size":900,"browser_download_url":"https://x/100.bin"}]},
 {"tag_name":"v1.2.0-beta","prerelease":true,"assets":[{"name":"edubell_esp32-8048S070C_v1.2.0-beta.bin","size":1100,"browser_download_url":"https://x/120b.bin"}]},
 {"tag_name":"v1.1.0","assets":[{"name":"edubell_esp32-8048S070C_v1.1.0.bin","size":1000,"browser_download_url":"https://x/110.bin"}]},
 {"tag_name":"v9.9.9","assets":[{"name":"edubell_otra_v9.9.9.bin","size":1,"browser_download_url":"https://x/z.bin"}]},
 {"tag_name":"borrador","draft":true,"assets":[]}
])JSON";

void test_release_list_sorted_and_latest_stable() {
  FwReleaseList l;
  TEST_ASSERT_TRUE(fw_parse_release_list(LIST_JSON, ENV, l));
  TEST_ASSERT_EQUAL(3, l.n);                                   // sin la de otra placa ni el borrador
  TEST_ASSERT_EQUAL_STRING("v1.2.0-beta", l.rel[0].tag);       // de la más nueva a la más antigua
  TEST_ASSERT_EQUAL_STRING("v1.1.0", l.rel[1].tag);
  TEST_ASSERT_EQUAL_STRING("v1.0.0", l.rel[2].tag);
  TEST_ASSERT_EQUAL(1, fw_list_latest(l));                     // la estable más nueva, no la beta
  TEST_ASSERT_EQUAL(2, fw_list_find(l, "v1.0.0"));
  TEST_ASSERT_EQUAL(-1, fw_list_find(l, "v7.0.0"));
}

void test_release_list_errors() {
  FwReleaseList l;
  TEST_ASSERT_FALSE(fw_parse_release_list("no es json", ENV, l));
  TEST_ASSERT_FALSE(fw_parse_release_list("{}", ENV, l));      // no es un array
  TEST_ASSERT_FALSE(fw_parse_release_list("[]", ENV, l));
}

void test_release_list_limit() {
  char js[4096] = "[";
  for (int i = 0; i < FW_MAX_RELEASES + 4; i++) {
    char one[256];
    snprintf(one, sizeof one,
             "%s{\"tag_name\":\"v1.%d.0\",\"assets\":[{\"name\":\"edubell_esp32-8048S070C_v1.%d.0.bin\",\"size\":5,\"browser_download_url\":\"https://x/%d.bin\"}]}",
             i ? "," : "", i, i, i);
    strcat(js, one);
  }
  strcat(js, "]");
  FwReleaseList l;
  TEST_ASSERT_TRUE(fw_parse_release_list(js, ENV, l));
  TEST_ASSERT_EQUAL(FW_MAX_RELEASES, l.n);
  TEST_ASSERT_EQUAL_STRING("v1.9.0", l.rel[0].tag);            // se conservan las más nuevas
}

// ── marca de placa y modelo de datos dentro del binario ───────────────────
static size_t make_image(uint8_t *buf, const char *env, int model) {
  size_t n = 0;
  buf[n++] = 0xE9;
  for (int i = 0; i < 40; i++) buf[n++] = (uint8_t)(i * 7);
  n += snprintf((char *)buf + n, 100, "%s%s", FW_ENV_MARK_PREFIX, env) + 1;
  for (int i = 0; i < 20; i++) buf[n++] = 0x11;
  if (model > 0) n += snprintf((char *)buf + n, 100, "%s%d", FW_MODEL_MARK_PREFIX, model) + 1;
  return n;
}

static FwEnvCheck scan_env(const char *expected, const uint8_t *b, size_t n, size_t chunk) {
  FwEnvScanner s(expected);
  for (size_t i = 0; i < n; i += chunk) s.feed(b + i, (n - i < chunk) ? n - i : chunk);
  return s.result();
}

void test_env_marker() {
  uint8_t img[512];
  size_t n = make_image(img, ENV, 0);
  for (size_t chunk : {n, (size_t)7, (size_t)1})              // también si la marca queda partida entre trozos
    TEST_ASSERT_EQUAL(FwEnvCheck::MATCH, scan_env(ENV, img, n, chunk));
  TEST_ASSERT_EQUAL(FwEnvCheck::MISMATCH, scan_env("otra_placa", img, n, n));
  n = make_image(img, "otra_placa", 0);
  FwEnvScanner s(ENV);
  s.feed(img, n);
  TEST_ASSERT_EQUAL(FwEnvCheck::MISMATCH, s.result());
  TEST_ASSERT_EQUAL_STRING("otra_placa", s.foreign());
  const uint8_t sin[] = {0xE9, 1, 2, 3};
  TEST_ASSERT_EQUAL(FwEnvCheck::NOT_FOUND, scan_env(ENV, sin, sizeof sin, 2));   // sin marca: se acepta
}

void test_env_marker_resync_after_false_start() {
  uint8_t buf[256];
  size_t n = 0;
  const char junk[] = "EDUBELLEDUBELL_FWEDUBELL_FW_ENVEDUBELL_FW_ENV:";   // acaba en prefijo completo, sin valor aún
  memcpy(buf + n, junk, sizeof junk - 1); n += sizeof junk - 1;
  memcpy(buf + n, ENV, strlen(ENV) + 1); n += strlen(ENV) + 1;
  TEST_ASSERT_EQUAL(FwEnvCheck::MATCH, scan_env(ENV, buf, n, 5));
}

void test_model_marker_and_rule() {
  uint8_t img[512];
  size_t n = make_image(img, ENV, 3);
  FwModelScanner m;
  for (size_t i = 0; i < n; i += 5) m.feed(img + i, (n - i < 5) ? n - i : 5);
  TEST_ASSERT_EQUAL(3, m.found());
  TEST_ASSERT_EQUAL(3, m.effective());
  FwModelScanner none;
  n = make_image(img, ENV, 0);
  none.feed(img, n);
  TEST_ASSERT_EQUAL(0, none.found());
  TEST_ASSERT_EQUAL(FW_MODEL_BASELINE, none.effective());        // sin marca = modelo de referencia
  TEST_ASSERT_TRUE(fw_model_allows(2, 2));
  TEST_ASSERT_TRUE(fw_model_allows(3, 2));                       // subir de modelo: se migra
  TEST_ASSERT_FALSE(fw_model_allows(1, 2));                      // bajar: no sabría leer lo guardado
}

// ── hash e imagen ─────────────────────────────────────────────────────────
void test_sha256_and_magic() {
  uint8_t d[32];
  for (int i = 0; i < 32; i++) d[i] = (uint8_t)i;
  const char *hex = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
  TEST_ASSERT_TRUE(fw_sha256_equals_hex(d, hex));
  TEST_ASSERT_TRUE(fw_sha256_equals_hex(d, "000102030405060708090A0B0C0D0E0F101112131415161718191A1B1C1D1E1F"));
  d[31] ^= 1;
  TEST_ASSERT_FALSE(fw_sha256_equals_hex(d, hex));
  TEST_ASSERT_FALSE(fw_sha256_equals_hex(d, "0001"));
  const uint8_t ok[] = {0xE9, 0}, bad[] = {0x7F, 'E', 'L', 'F'};
  TEST_ASSERT_TRUE(fw_looks_like_esp_image(ok, 2));
  TEST_ASSERT_FALSE(fw_looks_like_esp_image(bad, 4));
  TEST_ASSERT_FALSE(fw_looks_like_esp_image(ok, 0));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_version_parse);
  RUN_TEST(test_is_newer);
  RUN_TEST(test_asset_matches);
  RUN_TEST(test_parse_release);
  RUN_TEST(test_parse_release_rejects_http_and_empty);
  RUN_TEST(test_release_list_sorted_and_latest_stable);
  RUN_TEST(test_release_list_errors);
  RUN_TEST(test_release_list_limit);
  RUN_TEST(test_env_marker);
  RUN_TEST(test_env_marker_resync_after_false_start);
  RUN_TEST(test_model_marker_and_rule);
  RUN_TEST(test_sha256_and_magic);
  return UNITY_END();
}
