# WiFi

La WiFi sirve para poner la hora por internet y para el [acceso remoto](09-acceso-remoto.md). Entra en **Configuración › WiFi**:

![Pantalla de WiFi](img/wifi.png)

## Estado de la conexión

A la izquierda se muestra:

- La **dirección MAC** del aparato (útil si tu red filtra dispositivos).
- Si está conectado: la **red**, la **IP**, la **máscara**, la **puerta de enlace**, el **DNS** y la **potencia de la señal** (en dBm, con una valoración: Excelente, Buena, Aceptable o Débil) y una barra.

## Buscar y conectar a una red

Toca **Buscar redes**. Tras unos segundos aparece la lista, ordenada por señal:

![Búsqueda de redes](img/wifi_scan.png)

Toca la red que quieras. Si tiene contraseña (marcada con *), se pide con el teclado:

![Contraseña de la red](img/wifi_password.png)

La contraseña es **opcional**: déjala en blanco para redes abiertas. Pulsa ✓ y el aparato se conecta. La red queda guardada y se **reconecta sola** tras un corte de luz o si se cae la señal.

## Configurar la IP a mano

Lo habitual es que la red asigne la dirección automáticamente (DHCP), y no hay que tocar nada. Si el centro exige una **IP fija**, toca **Configuración IP** y activa **Configurar la IP manualmente**:

![Configuración IP manual](img/wifi_ip.png)

- **Dirección IP**, **máscara de subred**, **puerta de enlace** y **DNS:** pide los datos a quien administre la red. Si el aparato ya está conectado, aparecen rellenos con los que le ha dado la red.
- **Aplicar** comprueba los datos, los guarda y vuelve a conectar. Si algo no cuadra (por ejemplo, una puerta de enlace de otra subred), lo avisa y no cambia nada.

Para volver a la dirección automática, desactiva la opción y pulsa **Aplicar**. También se vuelve a ella al **olvidar la red** o conectarse a **otra distinta**.

!!! warning "Elige una IP libre"
    Si otro equipo usa la misma dirección, fallarán los dos. El aparato no puede comprobarlo.

!!! note "Centros de la Junta de Andalucía"
    Usa el **DNS del centro**, no uno de internet: el aparato lo necesita para encontrar el [servidor de hora local](06-fecha-hora.md).

## Olvidar la red

**Olvidar red** desconecta y borra la red guardada.

!!! note "Solo redes de 2,4 GHz"
    El aparato no detecta redes de 5 GHz.

!!! warning "Seguridad"
    La contraseña de la WiFi se guarda en el propio aparato, sin cifrar. No lo dejes al alcance de quien no deba conocerla.
