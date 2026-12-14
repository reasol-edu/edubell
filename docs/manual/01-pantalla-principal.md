# La pantalla principal

Es la pantalla que se queda siempre encendida. De arriba abajo:

![Pantalla principal con la hora grande, la cuenta atrás y la línea de tiempo](img/main.png)

1. **Cabecera:** el nombre del centro, el programa que está en vigor, un icono de **campana** (se pone rojo mientras el timbre está sonando), el estado de la **WiFi** (verde conectada, gris sin conexión) y el botón de **configuración** (⚙).
2. **Fecha y hora** en grande, con los segundos.
3. **Cuenta atrás** hasta el próximo timbre, con su hora y su tipo.
4. **Timbres de hoy:** una línea de tiempo con todos los timbres del día.
5. **Botones de acción:** el timbre inmediato y una alarma por cada alarma definida.

## La línea de tiempo del día

Cada tarjeta es un timbre. Se va «llenando» a medida que pasa el día:

| Aspecto | Significado |
|---|---|
| Gris con ✓ | Ya ha sonado |
| **Naranja** | Es el siguiente |
| Azul | Pendiente |

La línea se desplaza sola para que el próximo timbre quede siempre a la vista. Puedes deslizarla con el dedo para ver el resto.

### Cuando no hay timbres

Si hoy no suena ningún timbre, en lugar de la línea de tiempo se indica el motivo:

![Día no lectivo: el aparato indica que hoy no hay timbres](img/main_nonschool.png)

- *Hoy no hay timbres programados*: el programa no tiene timbres para este día de la semana.
- *Hoy es un día no lectivo*: la fecha está en la lista de [días no lectivos](07-centro-educativo.md).
- *Fuera del período lectivo*: estamos antes del inicio o después del final del curso.
- *No hay ningún programa activo*: [activa un programa](03-programas.md).

## Timbre inmediato

Mantén pulsado el botón azul **TIMBRE** y el timbre suena mientras no lo sueltes. Sirve para avisos puntuales o para comprobar que todo funciona. Por seguridad, si se queda pulsado más de 20 segundos se corta solo.

## Disparar una alarma

Cada alarma tiene su botón rojo. Para evitar disparos accidentales hay que **mantenerlo pulsado 5 segundos**. Mientras lo pulsas, el botón **late** de rojo a ámbar y su texto muestra la cuenta atrás:

![Botón de alarma mantenido: «Mantén… 3 s»](img/main_hold.png)

Si sueltas antes de que llegue a cero, no pasa nada.

Al activarse una alarma, el **programa se suspende** y suena el patrón de la alarma **indefinidamente** hasta que alguien la detenga. La pantalla se pone roja con el nombre de la alarma:

![Alarma activa](img/main_alarm.png)

El **círculo con la campana** se rellena mientras el timbre está sonando y se queda vacío durante las pausas del patrón, así sabes en qué punto del ciclo está.

Para pararla, toca **DETENER ALARMA** y confirma. El programa se reanuda con normalidad; los timbres que hubieran sonado durante la alarma no se repiten.

## Si no hay hora fiable

El aparato no tiene reloj con pila, así que tras un corte de luz **no sabe qué hora es** hasta que se sincroniza por internet o se la pones a mano. Mientras tanto muestra este aviso y **no hace sonar ningún timbre programado**:

![Aviso de hora sin configurar](img/main_notime.png)

Consulta [Fecha y hora](06-fecha-hora.md). Los botones de timbre inmediato y de alarma siguen funcionando.
