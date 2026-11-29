#pragma once
#include <WebServer.h>

// API REST de configuración (centro, fecha/hora, timbres, alarmas y programas).
// Todas las rutas exigen autenticación; las que modifican exigen además la cabecera
// X-EduBell (protección frente a CSRF). La WiFi y el acceso remoto NO se exponen.
void webapi_setup(WebServer &server, bool (*auth)());
