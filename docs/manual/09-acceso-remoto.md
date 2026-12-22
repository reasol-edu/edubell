# Acceso remoto

Permite **manejar el aparato desde un navegador** (móvil, tablet u ordenador) conectado a la **misma red local**, sin ir hasta él: activar y detener alarmas y **configurar** programas, timbres, alarmas, fecha y hora y datos del centro. La WiFi y el propio acceso remoto solo se configuran en el aparato.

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
3. Verás el nombre del centro, la hora y una barra de pestañas (ver más abajo). En **Inicio** hay un botón por cada alarma: púlsalo y **confirma** para activarla. Mientras hay una alarma activa aparece el botón **Detener alarma**.

## Configurar desde el navegador

| Pestaña | Qué puedes hacer |
|---|---|
| **Inicio** | Disparar y detener alarmas. |
| **Programas** | Crear, editar, copiar, eliminar y activar programas (o dejar **ninguno**). Cada día tiene su lista de timbres con selector de hora; se puede copiar un día a otros. |
| **Timbres** | Crear, renombrar, cambiar la duración, **probar** y eliminar tipos de timbre. |
| **Alarmas** | Definir el patrón de timbre y pausa de cada alarma y **probar un ciclo**. |
| **Fecha y hora** | Sincronización NTP, zona horaria y ajuste manual. |
| **Centro** | Nombre, período lectivo, días no lectivos (también [importándolos de un CSV](07-centro-educativo.md)) e idioma. |
| **Actualizaciones** | Buscar e instalar versiones nuevas del aparato (ver [Actualizaciones](10-actualizaciones.md)). |

Los botones de prueba hacen sonar **el timbre del centro** con los valores que haya en el formulario, aunque no los hayas guardado.

Los cambios se aplican y se **guardan al pulsar Guardar** en cada elemento, y se reflejan enseguida en la pantalla del aparato. La web valida los datos (por ejemplo, no deja eliminar un tipo de timbre que esté en uso ni poner dos timbres a la misma hora).

!!! note "Si alguien edita a la vez en el aparato"
    La pantalla del aparato no se refresca sola mientras está abierta una pantalla de configuración. Si cambias algo desde la web, vuelve atrás y entra de nuevo en esa tarjeta para ver los datos actualizados.

!!! info "Al guardar, la pantalla puede parpadear"
    Guardar escribe en la memoria del aparato, y durante unos instantes la imagen puede desplazarse o parpadear. Es normal.

!!! warning "Seguridad"
    El acceso remoto funciona **solo en la red local** y usa HTTP sin cifrar: la contraseña viaja sin protección dentro de la red del centro. Usa una contraseña que no emplees en otros sitios y no abras el aparato a internet.
