# Actualizaciones

EduBell puede **actualizarse él solo** con las versiones que se publican en GitHub, sin cables ni ordenador. Solo consulta GitHub **cuando tú se lo pides**: no busca ni instala nada por su cuenta.

!!! note "La primera vez, por cable"
    La actualización remota existe **desde la versión 1.1.0**. Si tu aparato tiene una versión anterior, hay que grabar la 1.1.0 una vez [por USB](11-instalacion.md); a partir de ahí se actualiza solo.

## Qué necesitas

- El aparato [conectado a la WiFi](08-wifi.md) con acceso a internet.
- La [hora sincronizada](06-fecha-hora.md): sin hora fiable no se puede comprobar el certificado de seguridad de GitHub.
- **Ninguna alarma activa.**

## Actualizar desde el aparato

Entra en **Configuración › Actualizaciones**:

![Pantalla de actualizaciones con una versión nueva disponible](img/updates_available.png)

1. Arriba ves la **versión instalada**, la **placa** y el **modelo de datos** (ver más abajo).
2. Toca **Buscar actualizaciones**. El aparato consulta las últimas versiones publicadas.
3. Si hay una nueva, se indica en verde y se selecciona sola. Puedes **elegir otra** del desplegable: cada una dice si es *nueva*, *instalada* o *anterior* (y si es *preliminar*).
4. Toca **Instalar vX.Y.Z** y confirma.

Durante la descarga se ve el progreso:

![Descarga en curso](img/updates_downloading.png)

Cuando termina de descargar y **verificar** la imagen, la pantalla se apaga unos segundos mientras se escribe en la memoria; después se enciende un momento con el mensaje *Instalado* y el aparato **se reinicia solo** con la versión nueva. **No lo apagues** durante el proceso.

Si algo falla, se muestra el motivo y el aparato **sigue con la versión que tenía**:

![Error en la comprobación](img/updates_error.png)

## Actualizar desde el navegador

En la [web de acceso remoto](09-acceso-remoto.md), pestaña **Actualizaciones**. Funciona igual: **Buscar actualizaciones**, elegir versión y pulsar **Instalar** (hay que pulsar dos veces, la segunda para confirmar). Cuando el aparato se reinicia, la página se recarga sola.

## Volver a una versión anterior

Se puede elegir una versión anterior de la lista (por ejemplo, si la nueva te da problemas). Solo se instala si su **modelo de datos** no es inferior al de la versión instalada: el modelo de datos es el formato en que el aparato guarda sus ajustes, y una versión con un formato más antiguo no sabría leer lo que ya hay guardado. Si no es compatible, el aparato lo rechaza antes de escribir nada.

## Cómo se comprueba que la descarga es buena

- La conexión usa **TLS** y valida el certificado de GitHub contra certificados raíz incluidos en el aparato.
- Se verifica el **SHA-256** del fichero contra el que publica GitHub.
- Se comprueba que el binario es **de esta placa** (cada firmware lleva una marca con el nombre de su placa).
- Se comprueba el **modelo de datos** (ver arriba).
- La imagen se descarga entera **antes** de tocar la memoria; si algo no cuadra, no se escribe nada.

## Si no funciona

| Mensaje | Qué hacer |
|---|---|
| *Sin conexión WiFi* | [Conecta el aparato](08-wifi.md) a una red con internet. |
| *Reloj sin sincronizar* | Espera a que [se ponga en hora](06-fecha-hora.md) o ponla a mano. |
| *Memoria libre insuficiente para TLS* | Reinicia el aparato e inténtalo de nuevo nada más arrancar. |
| *GitHub limita las consultas* | Espera unos minutos: GitHub limita las consultas desde una misma red. |
| *Hay una alarma activa* | Detén la alarma y repite. |
| *Ninguna release incluye binario para esta placa* | La versión publicada no tiene firmware para tu placa. |
