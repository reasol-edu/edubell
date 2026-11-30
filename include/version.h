#pragma once
// Versión y parámetros de la actualización remota.

// Versión por defecto; scripts/git_version.py la sobreescribe con `git describe`
// (en una build sobre la etiqueta v1.0.0 vale "1.0.0"; en desarrollo "1.0.0+3.gabc1234[.dirty]").
// Debe coincidir con la última entrada de CHANGELOG.md.
#ifndef EDUBELL_VERSION
#define EDUBELL_VERSION "1.0.0"
#endif

// Versión del modelo de datos guardado (config.json). Un firmware solo se deja instalar sobre otro si su
// modelo es igual o superior: uno inferior no sabría leer lo que ya hay guardado. Subirla al cambiar de
// forma incompatible el formato de /config.json (y migrar en cfg_load).
#ifndef DATA_MODEL_VERSION
#define DATA_MODEL_VERSION 1
#endif

// Repositorio cuyas releases consulta la actualización remota.
#ifndef FW_UPDATE_REPO
#define FW_UPDATE_REPO "reasol-edu/edubell"
#endif

// Nombre del entorno de PlatformIO (decide qué .bin descarga). Lo define platformio.ini.
#ifndef FW_ENV_NAME
#define FW_ENV_NAME ""
#endif
