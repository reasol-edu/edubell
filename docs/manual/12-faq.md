# Anexo: preguntas frecuentes

??? question "El timbre no suena a la hora programada"
    Comprueba, por este orden:

    1. ¿Se ve la hora en la pantalla principal o aparece el aviso de **hora sin configurar**? Si es así, [pon la hora](06-fecha-hora.md).
    2. ¿Es un **día lectivo**? Revisa el [período lectivo y los días no lectivos](07-centro-educativo.md).
    3. ¿Hay un **programa activo** (se ve en la cabecera) con timbres ese día de la semana? Mira el [programa](03-programas.md).
    4. ¿Hay una **alarma activa**? Suspende el programa.
    5. Pulsa el botón **TIMBRE**: si suena, el cableado está bien.

??? question "Se fue la luz y ahora no suena"
    El aparato pierde la hora. Si está conectado a la WiFi, se pone sola en cuanto conecta (unos segundos). Si no, hay que ponerla [a mano](06-fecha-hora.md).

??? question "Está conectado a la WiFi, pero sigue en «Esperando sincronización…»"
    Espera un par de minutos. Si no cambia, es probable que la red bloquee el servicio de hora (NTP, puerto UDP 123): pide que lo permitan para el aparato o pon la hora [a mano](06-fecha-hora.md). En los centros de la Junta de Andalucía se usa automáticamente el servidor local `c0`.

??? question "¿Cambia solo de horario de verano a invierno?"
    Sí, siempre que la zona horaria esté bien elegida (por defecto Europa/Madrid).

??? question "¿Puedo tener un horario distinto cada día?"
    Sí. Cada programa tiene una lista de timbres propia para cada día de la semana. Y puedes copiar un día a otros.

??? question "¿Y si un día suena el timbre de otra clase, como en exámenes?"
    Crea otro [programa](03-programas.md) (por ejemplo «Exámenes») y actívalo ese día; después vuelve a activar el ordinario.

??? question "Disparé una alarma sin querer"
    Toca **DETENER ALARMA** y confirma. El programa se reanuda solo.

??? question "No puedo entrar en `edubell.local`"
    Comprueba que el [acceso remoto](09-acceso-remoto.md) está activado y que el aparato está conectado a la WiFi. Algunas redes o móviles no resuelven nombres `.local`: usa la **IP** que se muestra en la pantalla de acceso remoto.

??? question "No se puede eliminar un tipo de timbre"
    Está siendo usado en algún [programa](03-programas.md). Cámbialo o bórralo allí primero.

??? question "La pantalla se apaga un momento al cambiar ajustes"
    Es normal. Al guardar en la memoria del aparato se apaga y se vuelve a encender el panel para que la imagen no se desplace.

??? question "¿Cómo actualizo el aparato?"
    Desde **Configuración › Actualizaciones** o desde la web de acceso remoto. Lee [Actualizaciones](10-actualizaciones.md).

??? question "¿Cómo sé qué versión tengo?"
    Al final de la pantalla de [configuración](02-configuracion.md) y al pie de la página del [acceso remoto](09-acceso-remoto.md).

??? question "¿Dónde se guardan mis datos?"
    Solo dentro del aparato. No hay nube ni cuentas. Las contraseñas de la WiFi y del acceso remoto se guardan sin cifrar.
