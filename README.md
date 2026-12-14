# Almuérzate.app

Sistema de asignación y gestión de cupos de comedor para estudiantes beneficiarios de la Universidad Nacional de Colombia, sede Bogotá. Proyecto de Ingeniería de Software I (2026-II).

## Descripción

Algunos comedores universitarios están saturados mientras otros tienen un aforo mínimo. Esto genera filas, estudiantes que llegan tarde a clase y descontento. Almuérzate distribuye mejor a los estudiantes asignando a cada beneficiario un comedor por cada día de la semana, mediante un árbol decisional que considera el aforo, el horario, las preferencias y las limitaciones del estudiante.

Los estudiantes consultan sus comedores asignados desde una aplicación web.

## Estado del proyecto

- **Flujo implementado y defendido:** REQ-10, mostrar asignaciones de comedores al estudiante beneficiario.
- **Dependencia:** REQ-10 lee las asignaciones que produce REQ-01.
- Versión defendida: v1.0-delivery-2.

## Demostración en línea

Frontend alojado en: http://34.68.135.148:6767

## Requerimientos e interfaz

| Documento | Enlace |
|---|---|
| Requerimiento elegido (REQ-10) | [`docs/requirements/REQ-10.md`](docs/requirements/REQ-10.md) |
| Enunciados de todos los requerimientos | [`docs/requirements/Requirements.md`](docs/requirements/Requirements.md) |
| Documentación de la interfaz (Postman): colección | [`docs/api/req10.postman_collection.json`](docs/api/req10.postman_collection.json) |
| Documentación de la interfaz (Postman): environment | [`docs/api/remoto.postman_environment.json`](docs/api/remoto.postman_environment.json) |

Para usar la documentación: en Postman, importar ambos archivos y seleccionar el environment `remoto`.

## Arquitectura

El backend en C++ (incluido el árbol decisional) corre en el servidor y consulta PostgreSQL. PHP entrega al navegador solo los datos ya procesados. El frontend es una aplicación web que los muestra.

| Capa | Tecnología |
|---|---|
| Base de datos | PostgreSQL |
| Integración frontend–backend | PHP |
| Backend y árbol decisional | C++ |
| Frontend | HTML, JavaScript y CSS con Tailwind CSS |

Las decisiones están registradas en [`docs/adr/`](docs/adr/). El diseño está en [`docs/design/`](docs/design/).

## Requisitos previos

**Para alojar el sistema localmente**
- PHP 8.6, con la extensión FFI habilitada
- PostgreSQL 18.3
- Compilador `g++` de MinGW-w64 x64, el que usa la extensión de C/C++ de Visual Studio Code (usar la última versión disponible; verificar con `g++ --version`)

**Para ejecutar los tests de Playwright**
- Node.js (última versión LTS) y Playwright (última versión, se instala con `npm init playwright@latest`)

**Para usar el sistema sin instalarlo**
- Navegador moderno y acceso a internet

## Preparar y arrancar el sistema

### 1. Compilar el backend

```bash
g++ -std=c++17 -shared -o main.dll main.cpp
```

### 2. Arrancar el servidor

```bash
php -S localhost:8000
```

Abrir `http://localhost:8000/`.

## Reproducir los tests

### Pruebas de flujo (Playwright)

Estas pruebas recorren la interfaz contra el servidor y la base de datos reales. Los archivos están en [`PlaywrightTests/`](PlaywrightTests/).

1. Instalar [Node.js](https://nodejs.org/en/download).
2. En una carpeta de trabajo, instalar Playwright:

       npm init playwright@latest

3. Copiar a la subcarpeta `tests` los archivos de [`PlaywrightTests/`](PlaywrightTests/) y ejecutar, uno por vez:

       npx playwright test con_asignaciones.spec.js
       npx playwright test sin_asignaciones.spec.js
       npx playwright test error_conexion_db.spec.js

4. Ver el resultado con `npx playwright show-report`.

| Archivo | Qué verifica |
|---|---|
| [`con_asignaciones.spec.js`](PlaywrightTests/con_asignaciones.spec.js) | Flujo principal: el estudiante ve sus comedores asignados por día de la semana (AC-03) |
| [`sin_asignaciones.spec.js`](PlaywrightTests/sin_asignaciones.spec.js) | Alternativa: se informa que aún no hay comedores asignados |
| [`error_conexion_db.spec.js`](PlaywrightTests/error_conexion_db.spec.js) | Excepción: se informa el problema de comunicación y se ofrece reintentar. Se simula enviando un identificador de usuario inválido mediante una página de prueba ([`test_double_no_db.html`](Program/Frontend/test_double_no_db.html)); no es una caída real de la base de datos |

## Uso de herramientas de IA

El equipo usó asistentes de IA. Todos los integrantes pueden explicar cualquier archivo del flujo defendido: la IA apoyó la producción y la revisión, y no sustituye la comprensión del equipo.

| Herramienta | Dónde se usó | Para qué |
|---|---|---|
| Claude (Anthropic) | Documentación (`docs/`): requerimientos, ADR y diseño; README y documentación de la interfaz | Revisar borradores contra los documentos de contexto del proyecto, señalar inconsistencias y proponer redacción. También se hizo los scripts para las bases de datos. El equipo revisó y decidió sobre cada propuesta |
| Gemini Gems | Documentación: requerimientos y diseño | Primeras elicitaciones y resolución de dudas complejas |
| Codex (OpenAI) | Desarrollo e implementación | Ayuda general con la programación y con la conexión entre las capas en C++, JavaScript y PHP |

## Equipo

@amadodev07, @juanfpg1, @xedroc422, @alfredoquev, @julondono07

## Documentación

- [`docs/requirements/`](docs/requirements/): requerimientos
- [`docs/design/`](docs/design/): diseño arquitectónico, detallado y de interacción
- [`docs/adr/`](docs/adr/): registros de decisiones de arquitectura
- [`docs/api/`](docs/api/): documentación de la interfaz
