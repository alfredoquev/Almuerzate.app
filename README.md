# Almuérzate.app

Sistema de asignación y gestión de cupos de comedor para estudiantes beneficiarios de la Universidad Nacional de Colombia, sede Bogotá. Proyecto de Ingeniería de Software I (2026-II).

## Descripción

Algunos comedores universitarios están saturados mientras otros tienen un aforo mínimo. Esto genera filas, estudiantes que llegan tarde a clase y descontento. Almuérzate distribuye mejor a los estudiantes asignando a cada beneficiario un comedor por cada día de la semana, mediante un árbol decisional que considera el aforo, el horario, las preferencias y las limitaciones del estudiante.

Los estudiantes consultan sus comedores asignados desde una aplicación web.

## Estado del proyecto

- **Flujo implementado y defendido:** REQ-10, mostrar asignaciones de comedores al estudiante beneficiario.
- **Dependencia:** REQ-10 lee las asignaciones que produce REQ-01.

## Demostración en línea

Frontend alojado en: **http://34.68.135.148:6767

## Requerimientos e interfaz

| Documento | Enlace |
|---|---|
| Requerimiento elegido (REQ-10) | [`docs/requirements/REQ-10.md`](docs/requirements/REQ-10.md) |
| Enunciados de todos los requerimientos | [`docs/requirements/Requirements.md`](docs/requirements/Requirements.md) |
| Documentación de la interfaz - POSTMAN | [`docs/api/remoto.postman_environment.json`](docs/api/remoto.postman_environment.json)  [`docs/api/req10.postman_collection.json`](docs/api/req10.postman_collection.json) |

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

**Para alojar localmente el sistema**
- `PHP 8.6`
- `Visual Studio Code con compilador C++`
- `PostgreSQL 18.3`
**Para usarlo independientemente**
- `Navegador moderno`
- `Acceso a internet`

## Uso de herramientas de IA

El equipo usó asistentes de IA. Todos los integrantes pueden explicar cualquier archivo del flujo defendido: la IA apoyó la producción y la revisión, y no sustituye la comprensión del equipo.

| Herramienta | Dónde se usó | Para qué |
|---|---|---|
| Claude (Anthropic) | Documentación (`docs/`): requerimientos, ADR y diseño | Revisar borradores contra los documentos de contexto del proyecto, señalar inconsistencias y proponer redacción. El equipo revisó y decidió sobre cada propuesta |
| Gemini Gems | Documentación: requerimientos y diseño | Primeras elicitaciones y resolucion de dudas complejas |
| Codex (OpenAI) | Desarrollo e implementación | Ayuda en general con la programacion y el correcto uso y conexion entre las capas de la implementación en C++, JavaScript y PHP. |


## Equipo

@amadodev07, @juanfpg1, @xedroc422, @alfredoquev, @julondono07

## Documentación

- [`docs/requirements/`](docs/requirements/): requerimientos
- [`docs/design/`](docs/design/): diseño arquitectónico, detallado y de interacción
- [`docs/adr/`](docs/adr/): registros de decisiones de arquitectura
- [`docs/api/`](docs/api/): documentación de la interfaz

