#include "fw_update.h"
#include "fw_update_logic.h"
#include "fw_update_ca.h"
#include "fw_env_marker.h"
#include "version.h"
#include "display.h"
#include "bell.h"
#include "timeutil.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <mbedtls/sha256.h>
#include <esp_heap_caps.h>
#include <time.h>
#include <memory>

#define FW_LOG(fmt, ...) Serial.printf("[FwUpdate] " fmt "\n", ##__VA_ARGS__)

// Marca del entorno dentro del binario: la buscan las imágenes recibidas para rechazar la de otra placa.
static const char kFwEnvMarker[] __attribute__((used)) = FW_ENV_MARK_PREFIX FW_ENV_NAME;
const char *fw_env_marker() { return kFwEnvMarker; }

// Marca del modelo de datos: la buscan las imágenes recibidas para impedir bajar de modelo.
#define FW_STR2(x) #x
#define FW_STR(x) FW_STR2(x)
static const char kFwModelMarker[] __attribute__((used)) = FW_MODEL_MARK_PREFIX FW_STR(DATA_MODEL_VERSION);
const char *fw_model_marker() { return kFwModelMarker; }
int fw_data_model() { return DATA_MODEL_VERSION; }

// RAM INTERNA necesaria para un handshake TLS (mbedtls reserva ahí sus búferes: dos de ~16 KB más el
// estado y los certificados): total libre y bloque contiguo mayor.
static const uint32_t MIN_FREE_INTERNAL = 45000;
static const uint32_t MIN_LARGEST_INTERNAL = 20000;
static const uint32_t TIME_VALID_EPOCH = 1700000000UL;

static String url_host(const String &url);
static String select_cas(const String &host);

static uint32_t internal_largest() { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL); }
static uint32_t internal_free() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }
static bool tls_ram_ok() { return internal_free() >= MIN_FREE_INTERNAL && internal_largest() >= MIN_LARGEST_INTERNAL; }

// ── Estado compartido ─────────────────────────────────────────────────────
namespace {
struct Shared {
  SemaphoreHandle_t mtx;
  FwStatus st;
  FwReleaseList list;   // resultado de la última consulta (de la más nueva a la más antigua)
  FwRelease rel;        // la que se va a instalar
  bool rel_ok = false;
  volatile bool busy = false;
  Shared() : mtx(xSemaphoreCreateMutex()) {
    memset(&st, 0, sizeof(st));
    st.state = FwState::IDLE;
    fw_copy(st.env, sizeof(st.env), FW_ENV_NAME);
    fw_copy(st.current, sizeof(st.current), EDUBELL_VERSION);
    st.data_model = DATA_MODEL_VERSION;
  }
};
Shared &S() { static Shared s; return s; }

struct Lock {
  Lock() { xSemaphoreTake(S().mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(S().mtx); }
};
}  // namespace

const char *fw_state_name(FwState s) {
  switch (s) {
    case FwState::IDLE: return "idle";
    case FwState::CHECKING: return "checking";
    case FwState::UP_TO_DATE: return "uptodate";
    case FwState::AVAILABLE: return "available";
    case FwState::DOWNLOADING: return "downloading";
    case FwState::INSTALLED: return "installed";
    case FwState::ERROR: return "error";
  }
  return "idle";
}

void fw_update_status(FwStatus &out) {
  Lock l;
  out = S().st;
}

static void set_state(FwState s) {
  Lock l;
  S().st.state = s;
  if (s != FwState::ERROR) S().st.error[0] = '\0';
}

static void fail(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void fail(const char *fmt, ...) {
  char msg[96];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);
  FW_LOG("%s", msg);
  Lock l;
  S().st.state = FwState::ERROR;
  fw_copy(S().st.error, sizeof(S().st.error), msg);
}

// ── Panel RGB y flash ─────────────────────────────────────────────────────
// La tarea pide al hilo principal (fw_update_service) que apague o encienda el panel.
static volatile int g_disp_req = 0;      // 0 nada, 1 apagar, 2 encender
static volatile bool g_disp_off = false;
static bool g_disp_was_susp = false;

void fw_update_service() {
  if (g_disp_req == 1) {
    g_disp_was_susp = display_suspend();
    g_disp_off = true;
    g_disp_req = 0;
  } else if (g_disp_req == 2) {
    display_resume(g_disp_was_susp);
    g_disp_was_susp = false;
    g_disp_off = false;
    g_disp_req = 0;
  }
}

static void panel_off() {
  g_disp_req = 1;
  uint32_t t0 = millis();
  while (!g_disp_off && millis() - t0 < 3000) vTaskDelay(pdMS_TO_TICKS(10));
}
static void panel_on() {
  if (!g_disp_off) return;
  g_disp_req = 2;
  uint32_t t0 = millis();
  while (g_disp_off && millis() - t0 < 3000) vTaskDelay(pdMS_TO_TICKS(10));
}

// ── Consulta ──────────────────────────────────────────────────────────────
namespace {
// Cuerpo de la respuesta de GitHub en PSRAM, terminado en NUL. A diferencia de String (que descarta en
// silencio lo que no consigue reservar), anota el fallo de memoria y cuenta lo recibido.
class BodySink : public Stream {
 public:
  static constexpr size_t LIMIT = 400000;
  BodySink() = default;
  BodySink(const BodySink &) = delete;
  BodySink &operator=(const BodySink &) = delete;
  ~BodySink() { if (_b) heap_caps_free(_b); }

  size_t write(const uint8_t *d, size_t n) override {
    if (_failed || n == 0) return _failed ? 0 : n;
    if (_len + n > LIMIT) { _failed = true; return 0; }
    if (_len + n + 1 > _cap) {
      size_t cap = _cap ? _cap : 32768;
      while (cap < _len + n + 1) cap *= 2;
      uint8_t *nb = (uint8_t *)heap_caps_realloc(_b, cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (!nb) { _failed = true; _nomem = true; return 0; }
      _b = nb; _cap = cap;
    }
    memcpy(_b + _len, d, n);
    _len += n;
    _b[_len] = '\0';
    return n;
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }

  const char *c_str() const { return _b ? (const char *)_b : ""; }
  size_t size() const { return _len; }
  bool memoryFailed() const { return _nomem; }

 private:
  uint8_t *_b = nullptr;
  size_t _len = 0, _cap = 0;
  bool _failed = false, _nomem = false;
};
}  // namespace

static void do_check() {
  {
    Lock l;
    FwStatus &st = S().st;
    st.state = FwState::CHECKING;
    st.error[0] = '\0'; st.latest[0] = '\0'; st.notes_url[0] = '\0'; st.asset[0] = '\0';
    st.size = 0; st.done = 0; st.has_digest = false;
    st.target[0] = '\0'; st.n_releases = 0;
    S().rel_ok = false;
    S().list = FwReleaseList();
  }

  if (!FW_ENV_NAME[0]) { fail("Este firmware no sabe qué binario le corresponde"); return; }
  if (WiFi.status() != WL_CONNECTED) { fail("Sin conexión WiFi"); return; }
  if (time(nullptr) < (time_t)TIME_VALID_EPOCH) {
    fail("Reloj sin sincronizar: hace falta para validar el certificado TLS");
    return;
  }
  if (!tls_ram_ok()) {
    fail("RAM insuficiente para TLS (libre %u B, bloque %u B; mín. %u / %u B)", (unsigned)internal_free(),
         (unsigned)internal_largest(), (unsigned)MIN_FREE_INTERNAL, (unsigned)MIN_LARGEST_INTERNAL);
    return;
  }

  // Las últimas releases (no solo la última): se elige versión. El cuerpo va a PSRAM y se filtra al interpretarlo.
  static const char kUrl[] = "https://api.github.com/repos/" FW_UPDATE_REPO "/releases?per_page=6";
  std::unique_ptr<FwReleaseList> list(new FwReleaseList());
  bool parsed = false;
  for (int attempt = 1; !parsed; attempt++) {
    BodySink body;
    int code = 0, expected = 0, got = 0;
    {
      const String cas = select_cas(url_host(kUrl));   // solo las raíces de este servidor (cada una cuesta RAM)
      WiFiClientSecure client;
      client.setCACert(cas.c_str());
      client.setTimeout(15);
      FW_LOG("Consultando GitHub, intento %d (RAM interna libre %u, mayor bloque %u)", attempt,
             (unsigned)internal_free(), (unsigned)internal_largest());
      HTTPClient http;
      http.setTimeout(15000);
      http.setUserAgent("EduBell/" EDUBELL_VERSION);
      if (!http.begin(client, kUrl)) { fail("No se pudo iniciar la conexión"); return; }
      http.addHeader("Accept", "application/vnd.github+json");
      code = http.GET();
      if (code == 200) {
        expected = http.getSize();   // -1 si va por trozos (chunked)
        if (expected > (int)BodySink::LIMIT) { http.end(); fail("Respuesta de GitHub demasiado grande"); return; }
        got = http.writeToStream(&body);
      } else if (code < 0) {
        char tls[80] = {0};
        client.lastError(tls, sizeof(tls));
        http.end();
        fail("Conexión con GitHub fallida: %s%s%s (RAM interna libre %u KB)", HTTPClient::errorToString(code).c_str(),
             tls[0] ? " / " : "", tls, (unsigned)(internal_free() / 1024));
        return;
      }
      http.end();
    }
    if (code == 403 || code == 429) { fail("GitHub limita las consultas; reinténtalo más tarde"); return; }
    if (code == 404) { fail("No hay ninguna release publicada"); return; }
    if (code != 200) { fail("GitHub respondió HTTP %d", code); return; }

    parsed = fw_parse_release_list(body.c_str(), FW_ENV_NAME, *list);
    if (!parsed) {
      FW_LOG("Intento %d: %s; recibidos %u B de %d, writeToStream=%d%s", attempt, list->error, (unsigned)body.size(),
             expected, got, body.memoryFailed() ? ", SIN MEMORIA para el cuerpo" : "");
      if (attempt >= 2) {
        fail("%s (recibidos %u de %d B%s)", list->error, (unsigned)body.size(), expected,
             body.memoryFailed() ? ", sin memoria" : "");
        return;
      }
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }

  const int li = fw_list_latest(*list);
  const FwRelease rel = list->rel[li];
  const bool newer = fw_is_newer(EDUBELL_VERSION, rel.tag);
  FW_LOG("%d releases; última %s (instalada %s) -> %s", list->n, rel.tag, EDUBELL_VERSION,
         newer ? "hay actualización" : "al día");
  Lock l;
  S().list = *list;
  S().rel = rel;
  S().rel_ok = true;
  FwStatus &st = S().st;
  st.n_releases = list->n;
  fw_copy(st.latest, sizeof(st.latest), rel.tag);
  fw_copy(st.notes_url, sizeof(st.notes_url), rel.html_url);
  fw_copy(st.asset, sizeof(st.asset), rel.asset_name);
  st.size = rel.asset_size;
  st.has_digest = rel.has_digest;
  st.state = newer ? FwState::AVAILABLE : FwState::UP_TO_DATE;
}

// ── Descarga a PSRAM ──────────────────────────────────────────────────────
// Sumidero para HTTPClient::writeToStream(): recibe el cuerpo ya descodificado, comprueba la cabecera del
// primer bloque, lo guarda en un búfer de PSRAM del tamaño exacto, calcula el SHA-256 y busca las marcas de
// placa y de modelo de datos. Nada toca la flash hasta que la imagen esté completa y verificada.
namespace {
class ImageSink : public Stream {
 public:
  explicit ImageSink(uint32_t size)
      : _env(fw_env_marker() + FW_ENV_MARK_PREFIX_LEN), _cap(size) {
    _buf = (uint8_t *)heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    mbedtls_sha256_init(&_ctx);
    mbedtls_sha256_starts(&_ctx, 0);
  }
  ~ImageSink() {
    mbedtls_sha256_free(&_ctx);
    if (_buf) heap_caps_free(_buf);
  }
  bool ok() const { return _buf != nullptr; }

  size_t write(const uint8_t *b, size_t n) override {
    if (_failed || n == 0) return _failed ? 0 : n;
    if (_written + n > _cap) { _failed = true; _why = "La descarga supera el tamaño publicado"; return 0; }
    if (_written == 0 && !fw_looks_like_esp_image(b, n)) {
      _failed = true; _why = "El fichero descargado no es una imagen de firmware";
      return 0;
    }
    memcpy(_buf + _written, b, n);
    mbedtls_sha256_update(&_ctx, b, n);
    _env.feed(b, n);
    _model.feed(b, n);
    if (_model.found() > 0 && !fw_model_allows(_model.found(), DATA_MODEL_VERSION)) {
      // Se corta en cuanto aparece la marca: no hace falta descargar el resto de una imagen que no se instalará
      snprintf(_msg, sizeof(_msg), "Modelo de datos %d < %d instalado: no se puede bajar a esa versión",
               _model.found(), DATA_MODEL_VERSION);
      _failed = true; _why = _msg;
      return 0;
    }
    _written += n;
    S().st.done = _written;   // escritura de 32 bits: no necesita el mutex
    return n;
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }

  bool failed() const { return _failed; }
  const char *why() const { return _why; }
  uint32_t written() const { return _written; }
  const uint8_t *data() const { return _buf; }
  void finish(uint8_t out[32]) { mbedtls_sha256_finish(&_ctx, out); }
  const FwEnvScanner &env() const { return _env; }
  const FwModelScanner &model() const { return _model; }

 private:
  mbedtls_sha256_context _ctx;
  FwEnvScanner _env;
  FwModelScanner _model;
  uint8_t *_buf = nullptr;
  uint32_t _cap;
  char _msg[96] = {0};
  uint32_t _written = 0;
  bool _failed = false;
  const char *_why = "";
};
}  // namespace

// ── Raíces por servidor ───────────────────────────────────────────────────
// Cada conexión carga solo las raíces que le corresponden (cada una parseada cuesta RAM interna).
// Índices en FW_UPDATE_ROOT_CAS, en el orden del fichero: 0 Sectigo E46, 1 Sectigo R46, 2 ISRG X1,
// 3 USERTrust ECC, 4 USERTrust RSA, 5 DigiCert G2. Si el fichero no tiene 6, se usan todas.
static String url_host(const String &url) {
  int s = url.indexOf("://");
  s = (s < 0) ? 0 : s + 3;
  int e = s;
  while (e < (int)url.length() && url[e] != '/' && url[e] != ':' && url[e] != '?') ++e;
  return url.substring(s, e);
}

static String select_cas(const String &host) {
  const bool content = host.endsWith("githubusercontent.com");   // Let's Encrypt / DigiCert
  static const bool kForContent[6] = {false, false, true, false, false, true};
  String out;
  int idx = 0, total = 0;
  for (const char *p = FW_UPDATE_ROOT_CAS; (p = strstr(p, "-----BEGIN CERTIFICATE-----")); ++p) ++total;
  if (total != 6) return String(FW_UPDATE_ROOT_CAS);
  const char *p = FW_UPDATE_ROOT_CAS;
  while ((p = strstr(p, "-----BEGIN CERTIFICATE-----")) != nullptr) {
    const char *e = strstr(p, "-----END CERTIFICATE-----");
    if (!e) break;
    e += strlen("-----END CERTIFICATE-----");
    if (kForContent[idx] == content) { out.concat(p, (unsigned)(e - p)); out += '\n'; }
    ++idx;
    p = e;
  }
  return out.length() ? out : String(FW_UPDATE_ROOT_CAS);
}

// ── Instalación ───────────────────────────────────────────────────────────
static void do_install() {
  FwRelease rel;
  {
    Lock l;
    if (!S().rel_ok) return;
    rel = S().rel;
    S().st.state = FwState::DOWNLOADING;
    S().st.error[0] = '\0';
    S().st.done = 0;
    S().st.size = rel.asset_size;
    fw_copy(S().st.target, sizeof(S().st.target), rel.tag);
  }
  FW_LOG("Instalando %s (instalada %s, modelo de datos %s)", rel.tag, EDUBELL_VERSION,
         fw_model_marker() + FW_MODEL_MARK_PREFIX_LEN);

  if (WiFi.status() != WL_CONNECTED) { fail("Sin conexión WiFi"); return; }
  if (bell_alarm_active()) { fail("Hay una alarma activa: no se puede actualizar ahora"); return; }
  if (!tls_ram_ok()) {
    fail("RAM insuficiente para TLS (libre %u B, bloque %u B; mín. %u / %u B)", (unsigned)internal_free(),
         (unsigned)internal_largest(), (unsigned)MIN_FREE_INTERNAL, (unsigned)MIN_LARGEST_INTERNAL);
    return;
  }

  // Las redirecciones (github.com -> release-assets.githubusercontent.com) se siguen a mano: cada salto abre
  // una conexión nueva, libera la anterior ANTES y solo carga las raíces de ese servidor (la RAM interna es
  // escasa: con todas las raíces cargadas y la conexión previa viva el apretón TLS fallaba).
  const char *kHdr[] = {"Location"};
  std::unique_ptr<WiFiClientSecure> client;
  std::unique_ptr<HTTPClient> http;
  String cas;   // debe vivir mientras viva `client`
  String url = rel.asset_url;
  int code = 0;
  for (int hop = 0; hop < 4; ++hop) {
    if (http) http->end();
    http.reset(); client.reset();
    cas = select_cas(url_host(url));
    client.reset(new WiFiClientSecure());
    client->setCACert(cas.c_str());
    client->setTimeout(20);
    http.reset(new HTTPClient());
    http->setTimeout(20000);
    http->setUserAgent("EduBell/" EDUBELL_VERSION);
    http->setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http->collectHeaders(kHdr, 1);
    FW_LOG("Conectando a %s (RAM interna libre %u, mayor bloque %u)", url_host(url).c_str(),
           (unsigned)internal_free(), (unsigned)internal_largest());
    if (!http->begin(*client, url)) { fail("No se pudo iniciar la descarga"); return; }
    code = http->GET();
    if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
      url = http->header("Location");
      if (url.length()) continue;
    }
    break;
  }
  if (code != 200) {
    char tls[80] = {0};
    if (code < 0) client->lastError(tls, sizeof(tls));
    http->end();
    if (code < 0)
      fail("Descarga fallida: %s%s%s (RAM interna libre %u KB)", HTTPClient::errorToString(code).c_str(),
           tls[0] ? " / " : "", tls, (unsigned)(internal_free() / 1024));
    else
      fail("La descarga devolvió HTTP %d", code);
    return;
  }
  const int len = http->getSize();
  if (len > 0 && (uint32_t)len != rel.asset_size) {
    http->end();
    fail("El tamaño descargado (%d) no coincide con el publicado (%u)", len, (unsigned)rel.asset_size);
    return;
  }

  // Descarga completa a PSRAM, con la pantalla encendida y sin tocar la flash
  ImageSink sink(rel.asset_size);
  if (!sink.ok()) { http->end(); fail("Sin memoria (PSRAM) para %u bytes", (unsigned)rel.asset_size); return; }
  const int w = http->writeToStream(&sink);
  http->end();
  client.reset();

  if (sink.failed()) { fail("%s", sink.why()); return; }
  if (w < 0 || sink.written() != rel.asset_size) {
    fail("Descarga incompleta (%u de %u bytes)", (unsigned)sink.written(), (unsigned)rel.asset_size);
    return;
  }
  // La imagen debe ser de esta placa (el nombre del asset ya lo garantiza; esto lo comprueba en el binario)
  if (sink.env().result() == FwEnvCheck::MISMATCH) {
    fail("El binario descargado es de otra placa (%s)", sink.env().foreign());
    return;
  }
  if (sink.env().result() == FwEnvCheck::NOT_FOUND) FW_LOG("El binario no trae marca de placa (firmware sin esta marca)");

  FW_LOG("Modelo de datos de la imagen: %d%s (instalado %d)", sink.model().effective(),
         sink.model().found() ? "" : " (sin marca)", DATA_MODEL_VERSION);
  if (!fw_model_allows(sink.model().effective(), DATA_MODEL_VERSION)) {
    fail("Modelo de datos %d < %d instalado: no se puede bajar a esa versión", sink.model().effective(),
         DATA_MODEL_VERSION);
    return;
  }

  // Verificar el hash ANTES de tocar la flash
  uint8_t digest[32];
  sink.finish(digest);
  if (rel.has_digest) {
    if (!fw_sha256_equals_hex(digest, rel.sha256)) { fail("El SHA-256 del binario no coincide con el publicado"); return; }
  } else {
    FW_LOG("La release no publica SHA-256: solo se confía en TLS");
  }

  // Escritura en flash con el panel apagado (la escritura lo desincroniza). Si falla, se vuelve a encender.
  panel_off();
  if (!Update.begin(rel.asset_size)) {
    const String why = Update.errorString();
    panel_on();
    fail("No se puede iniciar la actualización: %s", why.c_str());
    return;
  }
  const uint8_t *p = sink.data();
  uint32_t left = rel.asset_size;
  while (left) {
    const size_t n = left > 4096 ? 4096 : left;
    if (Update.write(const_cast<uint8_t *>(p), n) != n) {
      const String why = Update.errorString();
      Update.abort();
      panel_on();
      fail("Error al escribir en flash: %s", why.c_str());
      return;
    }
    p += n; left -= n;
    vTaskDelay(1);   // cede la CPU a la WiFi, al relé y al servidor web
  }
  if (!Update.end(true)) {   // valida la imagen y la marca como siguiente arranque
    const String why = Update.errorString();
    panel_on();
    fail("Error al finalizar: %s", why.c_str());
    return;
  }

  FW_LOG("Instalado %s (%u bytes). Reiniciando.", rel.tag, (unsigned)rel.asset_size);
  set_state(FwState::INSTALLED);
  panel_on();                              // para mostrar «Instalado, reiniciando»
  vTaskDelay(pdMS_TO_TICKS(2500));         // da tiempo a que la pantalla y la web muestren el resultado
  ESP.restart();
}

// ── Tareas ────────────────────────────────────────────────────────────────
static void check_task(void *) { do_check(); S().busy = false; vTaskDelete(nullptr); }
static void install_task(void *) { do_install(); S().busy = false; vTaskDelete(nullptr); }

static bool spawn(TaskFunction_t fn, const char *name) {
  if (S().busy) return false;
  S().busy = true;
  // 16 KB de pila INTERNA (no PSRAM: la tarea escribe en flash): handshake TLS + ArduinoJson
  if (xTaskCreatePinnedToCore(fn, name, 16384, nullptr, 1, nullptr, 0) != pdPASS) {
    S().busy = false;
    return false;
  }
  return true;
}

bool fw_update_check_async() { return spawn(check_task, "fw_check"); }

bool fw_update_install_async(const char *tag) {
  {
    Lock l;
    // Tras un error de instalación (p. ej. modelo de datos incompatible) la lista sigue vigente: se puede elegir otra
    const FwState s = S().st.state;
    if (!S().rel_ok || (s != FwState::AVAILABLE && s != FwState::UP_TO_DATE && s != FwState::ERROR)) return false;
    if (S().busy) return false;
    const int i = (tag && *tag) ? fw_list_find(S().list, tag) : fw_list_latest(S().list);
    if (i < 0) return false;
    S().rel = S().list.rel[i];
    fw_copy(S().st.target, sizeof(S().st.target), S().rel.tag);
  }
  return spawn(install_task, "fw_install");
}

int fw_update_releases(FwReleaseInfo *out, int max) {
  Lock l;
  const FwVersion cur = fw_parse_version(EDUBELL_VERSION);
  int n = 0;
  for (; n < S().list.n && n < max; n++) {
    const FwRelease &r = S().list.rel[n];
    FwReleaseInfo &o = out[n];
    memset(&o, 0, sizeof(o));
    fw_copy(o.tag, sizeof(o.tag), r.tag);
    o.prerelease = r.prerelease;
    o.size = r.asset_size;
    o.has_digest = r.has_digest;
    const int c = (cur.valid) ? fw_compare(fw_parse_version(r.tag), cur) : 1;
    o.cmp = (int8_t)c;
    o.installed = (cur.valid && c == 0);
  }
  return n;
}
