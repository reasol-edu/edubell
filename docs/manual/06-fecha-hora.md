# Fecha y hora

Los timbres suenan a la hora que marca el reloj del aparato, así que es lo primero que hay que poner bien. Entra en **Configuración › Fecha y hora**:

![Ajustes de fecha y hora](img/datetime.png)

Arriba se ve la hora actual, la **diferencia con la hora universal** (UTC) y si está activo el **horario de verano**.

## Obtener la hora de internet (recomendado)

Con **Obtener automáticamente de la red** activado, el aparato pide la hora a internet cada vez que se conecta a la [WiFi](08-wifi.md) y la mantiene exacta. Debajo se indica el estado:

- *Sincronizado con la red (NTP).*
- *Esperando sincronización…* (acaba de conectarse).
- *Sin conexión WiFi: no se puede sincronizar.*

!!! note "Centros de la Junta de Andalucía"
    La red del centro puede bloquear los servidores de hora de internet. Si el primero no responde, el aparato prueba con el servidor de hora local del centro (`c0`). No hay que configurar nada, pero la hora puede tardar unos segundos más en aparecer.

## Zona horaria y horario de verano

Elige tu zona en el desplegable (por defecto **Europa/Madrid**). El **cambio de horario de verano a invierno es automático**, no hace falta tocar nada. Si cambias de zona, la hora mostrada se ajusta al instante.

## Poner la hora a mano

Si no hay red, **desactiva** la sincronización automática y toca **Cambiar…**:

![Selector de fecha y hora](img/datetime_picker.png)

Gira las ruedas de día, mes, año, hora y minutos, y pulsa **Aplicar**. Los segundos se ponen a cero.

!!! warning "Tras un corte de luz"
    El aparato **no tiene pila de reloj**. Si se queda sin corriente, pierde la hora y **no sonará ningún timbre programado** hasta que vuelva a sincronizarse por internet o se ponga a mano. Se avisa en la [pantalla principal](01-pantalla-principal.md). Por eso se recomienda dejarlo conectado a la WiFi.
