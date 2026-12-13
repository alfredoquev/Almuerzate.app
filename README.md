# Almuerzate.app
## Pruebas de flujo para [REQ-10](docs/requirements/REQ-10.md) (Playwright)
**Instalar node.js**
> Antes de instalar playwright, es necesario instalar node.js siguiendo los pasos en https://nodejs.org/en/download.
> 
**Instalar playwright**
> Para hacer estos tests, es necesario instalar playwright ejecutando el siguiente comando en una carpeta:

    npm init playwright@latest

**Flujo principal**
> En la subcarpeta **tests** de la carpeta en la que se instala playwright, se copia el archivo [con_asignaciones.spec.js](PlaywrightTests/con_asignaciones.spec.js), luego se ejecuta el siguiente comando en la carpeta con playwright:

    npx playwright test con_asignaciones.spec.js
> Luego con el comando:

    npx playwright show-report
> Se asegura que el test fue aprobado con éxito en todos los navegadores y que se mostró al usuario los comedores asignados por día de la semana.

**Alternativa: Sin asignaciones**
> En la subcarpeta **tests** de la carpeta en la que se instala playwright, se copia el archivo [sin_asignaciones.spec.js](PlaywrightTests/sin_asignaciones.spec.js), luego se ejecuta el siguiente comando en la carpeta con playwright:

    npx playwright test sin_asignaciones.spec.js
> Luego con el comando:

    npx playwright show-report
> Se asegura que el test fue aprobado con éxito en todos los navegadores y se informó al usuario que aún no se han asignado comedores.

**Excepción: Error de conexión con la base de datos**
> En la subcarpeta **tests** de la carpeta en la que se instala playwright, se copia el archivo [error_conexion_db.spec.js](PlaywrightTests/error_conexion_db.spec.js), luego se ejecuta el siguiente comando en la carpeta con playwright:

    npx playwright test error_conexion_db.spec.js
> Luego con el comando:

    npx playwright show-report
> Se asegura que el test fue aprobado con éxito en todos los navegadores y por lo tanto, que se informó al usuario que hubo un error de comunicación con la base de datos y que además, se dió la opción de reintentar.
