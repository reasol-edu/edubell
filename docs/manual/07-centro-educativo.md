# Centro educativo

Entra en **Configuración › Centro educativo**:

![Ajustes del centro educativo](img/center.png)

## Nombre del centro

Aparece en la cabecera de la pantalla principal y en la web de acceso remoto.

## Período lectivo

Define **cuándo empiezan y terminan las clases**. Solo suena el timbre **entre estas dos fechas**, ambas incluidas. Se indica solo día y mes, así que **sirve para todos los cursos**, no hay que cambiarlo cada año.

![Selector de día y mes](img/center_date.png)

## Idioma de la interfaz

Español o English. El cambio se aplica al momento.

## Días no lectivos

Lista de **festivos, puentes y días sin clase** (día y mes) en los que no sonará el timbre aunque estén dentro del período lectivo. En la sección «Días no lectivos» de esta pantalla (desplázala hacia abajo si no se ve):

- **+ Añadir día** abre un selector de día y mes.
- Toca cualquier día de la lista para **quitarlo**.

Los días se repiten **todos los años**: no hace falta volver a introducirlos. Los de fecha variable, como Semana Santa, hay que ajustarlos cada año.

### Importar desde un fichero CSV

Desde el navegador (ver [Acceso remoto](09-acceso-remoto.md)) puedes añadir de una vez todos los días del calendario escolar:

1. En la pestaña **Centro**, sección «Días no lectivos», pulsa **Importar CSV…** y elige el fichero.
2. Revisa la lista: las fechas nuevas **se añaden** a las que ya había.
3. Pulsa **Guardar**.

La primera fila del fichero debe tener los nombres de las columnas. Solo se usa la columna **Fecha**, con el formato `DD/MM/AAAA`; las demás se ignoran, y las columnas pueden ir separadas por comas, puntos y comas o tabuladores.

!!! warning "Al cambiar de curso"
    Importar no borra los días anteriores, y como solo se guardan el día y el mes, el timbre tampoco sonaría en los festivos del curso pasado. Pulsa **Vaciar lista** antes de importar el calendario nuevo. Nada cambia en el aparato hasta que pulses **Guardar**.

!!! tip "Fines de semana"
    No hace falta incluir los sábados y domingos: basta con no definir timbres esos días en el [programa](03-programas.md).
