# Acceso remoto

Permite **activar y detener las alarmas desde un navegador** (móvil, tablet u ordenador) conectado a la **misma red local**, sin ir hasta el aparato. En el futuro se podrá configurar todo desde ahí.

Entra en **Configuración › Acceso remoto**:

![Ajustes de acceso remoto](img/remote.png)

## Activarlo

1. Toca **Contraseña de acceso** y escribe una contraseña (obligatoria).
2. Opcionalmente cambia el **nombre en la red**: por defecto `edubell`, con lo que se accede en `http://edubell.local`.
3. Activa **Activar acceso remoto desde la red local**. Si no has definido la contraseña, te avisa.

El aparato debe estar [conectado a la WiFi](08-wifi.md). Abajo se muestra la dirección y también la **IP**, por si tu red no resuelve nombres `.local`.

![Contraseña del acceso remoto](img/remote_password.png)

## Usarlo desde el navegador

1. Abre la dirección, por ejemplo `http://timbre-ejemplo.local`.
2. Entra con usuario **admin** y la contraseña que definiste.
3. Verás el nombre del centro, la hora y un botón por cada alarma. Pulsa uno y **confirma** para activarla. Mientras hay una alarma activa aparece el botón **Detener alarma**.

!!! warning "Seguridad"
    El acceso remoto funciona **solo en la red local** y usa HTTP sin cifrar: la contraseña viaja sin protección dentro de la red del centro. Usa una contraseña que no emplees en otros sitios y no abras el aparato a internet.
