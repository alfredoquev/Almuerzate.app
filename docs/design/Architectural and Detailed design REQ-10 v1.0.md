# Almuérzate — Architectural & Detailed Design v1.0

| | |
|---|---|
| **Team** | Almuérzate |
| **Members** | @amadodev07, @juanfpg1, @xedroc422, @alfredoquev, @julondono07 |
| **Status** | Draft |
| **Date** | 2026-12-07 |
| **Inputs** | `docs/requirements/REQ-10.md`, `docs/requirements/REQ-01.md`, `ADR-0001`, `ADR-0002`, `ADR-0004`, `ADR-0005`, `ADR-0006`, `ADR-0007`, `ADR-0008` |

> **Alcance:** este documento cubre REQ-10 (mostrar asignaciones de comedores), que se alimenta únicamente de REQ-01.
>
> **Revisión:** esta versión alinea el diseño con la implementación: fronteras técnicas entre componentes (ADR-0007 y ADR-0008), el almacén de datos externo, el contrato de `RepositorioAsignaciones`, los accesores y las multiplicidades del diagrama de clases, y el estado actual de los ADR. No cambia los componentes, las capacidades ni las decisiones A y B.

---

## 1. System Overview & Design Drivers

**System purpose**
> Que cada estudiante beneficiario conozca a qué comedor debe ir cada día de la semana, mostrándole los comedores asignados que el sistema ya calculó. Cuando no se pueden mostrar, el estudiante debe saber por qué (aún no asignados, sin periodo de asignación vigente o problema de comunicación).

| Requirement / Use Case ID | Why it shapes the structure | Quality attribute, constraint or business rule involved |
|---|---|---|
| REQ-10 / UC-01 Ver comedores asignados | El flujo tiene cuatro resultados distintos (la asignación existe y está disponible, no se han realizado asignaciones aún, no hay un periodo de asignación vigente, no se pudo obtener los comedores asignados) que deben distinguirse y comunicarse al estudiante | Riesgo de REQ-10: error de acceso a los datos (probabilidad Low, impacto High); su origen pasa por la librería compartida del backend (ADR-0007) y por el script de acceso a la base de datos (ADR-0008). Restricción: el periodo vigente cubre solo la semana en curso. Restricción: el navegador no habla directo con el backend (ADR-0002, ADR-0005) y toda consulta pasa por Consulta de Asignaciones (ADR-0006). <br> Criterios AC-03 y AC-04 |
| REQ-01 Asignación diaria de comedores durante el semestre | Produce y persiste los comedores asignados (uno por cada día, de lunes a viernes, igual para todas las semanas del semestre). REQ-10 solo los lee y los muestra | Restricción: solo estudiantes beneficiarios reciben asignación. <br> Dependencia declarada de REQ-10. <br> BR-01 y BR-02 (asignaciones solo durante el semestre académico). |

---

## 2. Architectural Design

### 2.1 System Context & Boundary

| Outside the system | Type (actor / external system / hardware) | How the system interacts with it |
|---|---|---|
| Estudiante beneficiario | Actor | Consulta sus comedores asignados de la semana y recibe los comedores asignados o el mensaje que corresponde; puede reintentar ante un problema de comunicación |
| Asignaciones de Beneficiarios | External system (almacén de datos, PostgreSQL, ADR-0001) | Guarda las asignaciones de comedor de cada estudiante beneficiario y los periodos de asignación. `Registro de Asignaciones` lo consulta desde el backend ejecutando un script PHP que devuelve JSON (ADR-0008); `Cálculo de Asignaciones` (REQ-01) guarda en él a través de `Registro de Asignaciones` |

### 2.2 Components, Responsibilities & Capabilities

```mermaid
flowchart LR
    Est([Estudiante beneficiario])

    subgraph SYS["Sistema de consulta de comedores"]
        PA["Presentación de Asignaciones"]
        CA["Consulta de Asignaciones"]
        RA["Registro de Asignaciones"]
        CAL["Cálculo de Asignaciones (REQ-01)"]
    end

    DB[("Asignaciones de Beneficiarios")]

    Est -->|"ver comedores asignados / reintentar consulta"| PA
    PA -->|"consultar comedores asignados del estudiante (FFI / JSON)"| CA
    CA -->|"buscar periodo vigente / buscar comedores asignados"| RA
    CAL -->|"guardar comedores asignados"| RA
    RA -->|"consultar y guardar datos de asignaciones (script PHP / JSON)"| DB

    classDef alcance fill:#1E2761,color:#ffffff,stroke:#1E2761;
    classDef insumo fill:#E8EAF0,color:#1E2761,stroke:#9AA0B4,stroke-dasharray:4 3;
    classDef externo fill:#E8EAF0,color:#1E2761,stroke:#9AA0B4,stroke-dasharray:4 3;
    class PA,CA,RA alcance;
    class CAL insumo;
    class DB externo;
```

> *Cálculo de Asignaciones* se muestra solo como productor de los registros que REQ-10 consume. Su diseño interno y sus datos de entrada (horario de clases, capacidad de cada comedor, estudiantes beneficiarios) pertenecen a REQ-01 y no se detallan aquí.
>
> *Asignaciones de Beneficiarios* se muestra fuera de la frontera del sistema como el almacén de datos que no se controla desde el diseño de componentes.
>
> **Notas de frontera técnica (`ADR-0002`, `ADR-0007` y `ADR-0008`):** los componentes se nombran por responsabilidad; las tecnologías aparecen solo en los rótulos de las fronteras. El navegador nunca habla directo con el backend: `Presentación de Asignaciones` incluye el código que corre en el navegador y el puente en PHP en el servidor (ADR-0002). Ese puente cruza hacia `Consulta de Asignaciones` cargando la librería compartida del backend vía FFI con intercambio JSON y liberando la memoria que reserva C++ (ADR-0007). `Registro de Asignaciones` accede a la base de datos ejecutando desde C++ un script PHP que devuelve JSON (ADR-0008).

| Component | Main responsibility | Requirements / use cases supported | Provided capabilities | Required capabilities | Main dependencies |
|---|---|---|---|---|---|
| Presentación de Asignaciones | Recibe la solicitud del estudiante, la entrega al backend invocando la librería compartida vía FFI/JSON y libera la memoria devuelta (ADR-0007); muestra el nombre de cada comedor asignado con su día, o el mensaje que corresponde cuando no se puede mostrar (incluida la falta de una respuesta válida de Consulta), y permite reintentar | REQ-10 / UC-01 | Ver comedores asignados; reintentar consulta | Consultar comedores asignados del estudiante | Consulta de Asignaciones |
| Consulta de Asignaciones | Decide qué debe ver el estudiante: sus comedores asignados o la razón por la que no están disponibles | REQ-10 / UC-01 | Consultar comedores asignados del estudiante | Buscar periodo vigente; buscar comedores asignados | Registro de Asignaciones |
| Registro de Asignaciones | Persiste y entrega los comedores asignados y el periodo de asignación vigente; accede a la base de datos ejecutando el script PHP de consulta y procesa el JSON retornado (ADR-0008) | REQ-01, REQ-10 | Buscar periodo vigente; buscar comedores asignados; guardar comedores asignados | Consultar y guardar datos de asignaciones | Asignaciones de Beneficiarios (externo) |
| Cálculo de Asignaciones | Calcula y asigna a cada estudiante beneficiario un comedor por día de la semana | REQ-01 | Asignar comedor por día a cada estudiante beneficiario | Guardar comedores asignados | Registro de Asignaciones |

---

## 3. Detailed Design

### 3.1 Components selected (at least two)

| Component | Why it was selected (risk, complexity, centrality to the drivers) |
|---|---|
| Consulta de Asignaciones | Es el componente central de REQ-10: resuelve los resultados del flujo de UC-01, aplica BR-02 (periodo vigente) y contiene el riesgo de error de acceso a los datos |
| Presentación de Asignaciones | Es lo único que ve el estudiante: debe mostrar los comedores asignados (AC-03), el aviso de falta de periodo (AC-04), el aviso de "aún no asignados" y el problema de comunicación con petición de reintentar; además gestiona el cruce de la frontera FFI/JSON hacia el backend (ADR-0007) |

### 3.2 Class Diagram(s)

```mermaid
classDiagram
    class PresentacionAsignaciones {
        -consulta : ConsultaAsignaciones
        -catalogo : CatalogoMensajes
        +mostrar(idEstudiante : IdEstudiante) void
        +reintentar(idEstudiante : IdEstudiante) void
    }
    class CatalogoMensajes {
        +mensajePara(estado : EstadoConsulta) String
    }
    class ConsultaAsignaciones {
        -repositorio : RepositorioAsignaciones
        +consultarComedoresAsignados(idEstudiante : IdEstudiante) ResultadoConsulta
    }
    class ResultadoConsulta {
        -estado : EstadoConsulta
        -comedoresAsignados : List~ComedorAsignado~
        +estaDisponible() Boolean
        +obtenerEstado() EstadoConsulta
        +obtenerComedoresAsignados() List~ComedorAsignado~
    }
    class EstadoConsulta {
        <<enumeration>>
        DISPONIBLE
        NO_ASIGNADOS_AUN
        SIN_PERIODO_VIGENTE
        PROBLEMA_DE_COMUNICACION
    }
    class RepositorioAsignaciones {
        <<interface>>
        +buscarPeriodoVigente() PeriodoAsignacion
        +buscarComedoresAsignados(idEstudiante : IdEstudiante, periodo : PeriodoAsignacion) List~ComedorAsignado~
        +guardarComedoresAsignados(idEstudiante : IdEstudiante, comedores : List~ComedorAsignado~) void
    }
    class PeriodoAsignacion {
        -idPeriodo : Integer
        -inicio : Fecha
        -fin : Fecha
        +getIdPeriodo() Integer
        +getInicio() Fecha
        +getFin() Fecha
    }
    class ComedorAsignado {
        -dia : DiaSemana
        -nombreComedor : String
        +getDia() DiaSemana
        +getNombreComedor() String
    }

    PresentacionAsignaciones "1" --> "1" ConsultaAsignaciones : solicita (FFI / JSON)
    PresentacionAsignaciones "1" --> "1" CatalogoMensajes : usa
    PresentacionAsignaciones "1" ..> "1" ResultadoConsulta : recibe
    PresentacionAsignaciones "1" ..> "1" EstadoConsulta : evalua
    CatalogoMensajes "1" ..> "1" EstadoConsulta : recibe
    ConsultaAsignaciones "1" ..> "1" ResultadoConsulta : devuelve
    ConsultaAsignaciones "1" ..> "1" EstadoConsulta : asigna
    ConsultaAsignaciones "1" --> "1" RepositorioAsignaciones : usa
    ResultadoConsulta "1" --> "1" EstadoConsulta : tiene
    ResultadoConsulta "1" --> "0 o 5" ComedorAsignado : contiene
    RepositorioAsignaciones "1" ..> "0..1" PeriodoAsignacion : entrega
    RepositorioAsignaciones "1" ..> "0 o 5" ComedorAsignado : entrega
```

> No se usa composición ni generalización: `ComedorAsignado` existe en el registro independientemente del resultado de una consulta, y nada en este diseño es un tipo especializado de otra cosa. `ResultadoConsulta` contiene 5 comedores asignados (uno por cada día, de lunes a viernes, REQ-01) cuando el estado es `DISPONIBLE`, y ninguno en otro caso: el estudiante tiene un comedor asignado cada día aunque no asista ese día. El periodo es `0..1` porque puede no existir un periodo vigente.
>
> `IdEstudiante`, `Fecha` y `DiaSemana` son tipos de valor y no se detallan como clases.
>
> La condición "0 o 5 comedores asignados" la garantiza la base de datos con una restricción que se verifica al confirmar la transacción; `ConsultaAsignaciones` no la comprueba: trata cualquier lista no vacía como `DISPONIBLE` y una lista vacía como `NO_ASIGNADOS_AUN`.
>
> `guardarComedoresAsignados` pertenece al contrato porque `Cálculo de Asignaciones` (REQ-01) lo requiere. La realización que usa REQ-10 es de solo lectura y no lo implementa: guardar es responsabilidad de REQ-01.
>
> **Notas de frontera técnica (`ADR-0007` y `ADR-0008`):** acorde con el alcance demostrativo, el diagrama conserva solo las clases de dominio y aplicación. La ejecución del script y la lectura del JSON viven en clases de infraestructura detrás de `RepositorioAsignaciones` (un ejecutor de scripts, su realización con PHP, la realización del repositorio para ese script y un lector de JSON) que no se modelan aquí. El cruce entre el puente PHP y `ConsultaAsignaciones` se hace con funciones exportadas con ABI de C, intercambiando el resultado en JSON.
>
> El diseño fija solo la representación **lógica** del horario de comedores de un estudiante (lista de día y nombre de comedor). La representación visual sigue siendo la Open Question de REQ-10.

### 3.3 Class Responsibilities

| Class | Component it belongs to | Responsibility | Key collaborators |
|---|---|---|---|
| PresentacionAsignaciones | Presentación de Asignaciones | Entrega el identificador del estudiante al backend y recibe el resultado en JSON, liberando la memoria devuelta por C++ (ADR-0007). Muestra, sin transformarlos, el nombre de cada comedor asignado con su día cuando el estado es `DISPONIBLE`; en otro caso muestra el mensaje del estado. Si `ConsultaAsignaciones` no responde o responde algo inválido, o el identificador recibido no es válido, aplica `PROBLEMA_DE_COMUNICACION`. Permite reintentar | ConsultaAsignaciones, CatalogoMensajes, ResultadoConsulta, EstadoConsulta |
| CatalogoMensajes | Presentación de Asignaciones | Entrega el texto de cada estado no disponible: `NO_ASIGNADOS_AUN` (aún no se ha brindado el subsidio alimentario), `SIN_PERIODO_VIGENTE` (actualmente no se están realizando asignaciones de comedores) y `PROBLEMA_DE_COMUNICACION` (hubo un problema de comunicación y se pide reintentar). `DISPONIBLE` no tiene mensaje | EstadoConsulta |
| ConsultaAsignaciones | Consulta de Asignaciones | Busca el periodo vigente y los comedores asignados del estudiante y decide el estado de la consulta | RepositorioAsignaciones, ResultadoConsulta, EstadoConsulta |
| ResultadoConsulta | Consulta de Asignaciones | Lleva el estado de la consulta y, si está disponible, los comedores asignados; define la estructura que se intercambia en JSON con la presentación | EstadoConsulta, ComedorAsignado |
| EstadoConsulta | Consulta de Asignaciones | Enumera los resultados del flujo de UC-01: `DISPONIBLE` (la asignación existe y está disponible), `NO_ASIGNADOS_AUN` (no se han realizado asignaciones aún), `SIN_PERIODO_VIGENTE` (no hay un periodo de asignación vigente) y `PROBLEMA_DE_COMUNICACION` (no se pudo obtener los comedores asignados) | Ninguno |
| RepositorioAsignaciones | Registro de Asignaciones | Contrato para guardar y recuperar comedores asignados y periodo vigente; oculta la ejecución del script de consulta y el procesamiento del JSON retornado (ADR-0008). `buscarPeriodoVigente` entrega el periodo o ninguno (no es un error); `buscarComedoresAsignados` entrega una lista vacía si el estudiante no tiene asignaciones; cualquier falla de acceso a los datos se señala como excepción | PeriodoAsignacion, ComedorAsignado |
| PeriodoAsignacion | Registro de Asignaciones | Representa el periodo de asignación vigente: su identificador y el intervalo que cubre | Ninguno |
| ComedorAsignado | Registro de Asignaciones | Representa el comedor asignado a un estudiante para un día de la semana | Ninguno |

### 3.4 Behavior of one key operation

```text
consultarComedoresAsignados(idEstudiante):
    INTENTAR:                                                    // "El sistema busca los comedores asignados"
        periodo = repositorio.buscarPeriodoVigente()
        SI no hay periodo:
            RETORNAR ResultadoConsulta(SIN_PERIODO_VIGENTE)      // AC-04
        comedores = repositorio.buscarComedoresAsignados(idEstudiante, periodo)
    SI EL ACCESO A LOS DATOS FALLA:
        RETORNAR ResultadoConsulta(PROBLEMA_DE_COMUNICACION)     // flujo de excepción
    SI comedores está vacío:
        RETORNAR ResultadoConsulta(NO_ASIGNADOS_AUN)             // flujo alternativo
    RETORNAR ResultadoConsulta(DISPONIBLE, comedores)            // AC-03
```

> El flujo de UC-01 no define cuál rama prevalece si no hay periodo vigente y tampoco hay asignaciones. Se evalúa primero el periodo porque AC-04 no depende de que existan asignaciones.
>
> Contrato de `buscarPeriodoVigente()`: ausencia de periodo no es una falla; devuelve "ninguno" y la operación termina en `SIN_PERIODO_VIGENTE`. Solo una falla de acceso a los datos produce `PROBLEMA_DE_COMUNICACION`.

---

## 4. Design Quality — Cohesion, Coupling, Information Hiding

| Question | Your answer, with evidence from your design |
|---|---|
| **Cohesion:** do the responsibilities inside each class or component belong together? | `ConsultaAsignaciones` solo decide el estado; el texto de cada mensaje vive en `CatalogoMensajes`; `PresentacionAsignaciones` solo entrega la solicitud, muestra y reintenta (únicamente aplica `PROBLEMA_DE_COMUNICACION` cuando no recibe una respuesta válida); `ComedorAsignado` solo guarda día y comedor. |
| **Coupling:** how far does a change in one element spread? Where are the strongest dependencies? | La dependencia más fuerte dentro del dominio es `ConsultaAsignaciones` → `RepositorioAsignaciones`: un cambio en el almacenamiento llega solo a Registro de Asignaciones. Hay dos acoplamientos técnicos en las fronteras: (1) las firmas FFI y el formato JSON entre la presentación y `ConsultaAsignaciones` (ADR-0007: un desajuste de firma puede tumbar el proceso) y (2) el formato JSON del script y la disponibilidad de `php` en el servidor detrás de `RepositorioAsignaciones` (ADR-0008). `PresentacionAsignaciones` depende únicamente de `ResultadoConsulta` y `EstadoConsulta`. Agregar un estado nuevo toca tres clases (`EstadoConsulta`, `ConsultaAsignaciones`, `CatalogoMensajes`) y la serialización del estado en JSON, más la lista de estados que reconoce la presentación. |
| **Information hiding:** what did you keep private or internal, and why? | El almacenamiento, la ejecución del script y el procesamiento del JSON quedan detrás de `RepositorioAsignaciones` y `ConsultaAsignaciones`; la carga de la librería, los punteros y la liberación de memoria quedan en la frontera de la presentación (ADR-0007); la presentación solo ve un estado y una lista de día y comedor. El intervalo del periodo vigente lo provee `RepositorioAsignaciones` y lo usa `ConsultaAsignaciones`. |

**At least one real finding** (a problem you found in your own design) **and what you changed or would change:**
> 1. `PROBLEMA_DE_COMUNICACION` solo lo producía `ConsultaAsignaciones` cuando fallaba el registro, pero el riesgo de REQ-10 (error de acceso a los datos) también ocurre si la propia consulta no responde. Se decidió: `PresentacionAsignaciones` trate la falta de respuesta de Consulta como ese mismo estado y toma el mensaje de `CatalogoMensajes`. En la implementación esa segunda causa se resuelve en dos lugares (el puente PHP, ante un fallo de FFI, de JSON o un identificador inválido, y el código del navegador, ante una respuesta inválida o un fallo de red) y ambos aplican el mismo estado.
> 2. El riesgo de REQ-10 mencionaba un reintento periódico, pero el flujo de excepción solo pide al estudiante reintentar. `REQ-10.md` ya alinea la mitigación con ese flujo (mensaje de error y opción de reintentar); el diseño sigue el flujo de excepción: `reintentar()` lo dispara el estudiante.
> 3. `RepositorioAsignaciones.buscarPeriodoVigente()` pone en Registro de Asignaciones un dato (el periodo vigente) cuya fuente no está definida en REQ-01 ni en REQ-10. Hoy se lee de la base de datos y se entiende como el periodo que contiene la fecha actual, mientras REQ-10 habla de la "semana en curso": falta confirmar cómo se relacionan (BR-01 frente a la asignación fija del semestre). Si el periodo proviene de otra fuente, se separa en su propio contrato; el costo es bajo porque solo `ConsultaAsignaciones` lo usa.
> 4. `consultarComedoresAsignados` recibe un `IdEstudiante`, pero lo que llega a la presentación tras iniciar sesión (REQ-11) es un `idUsuario`, y el puente lo entrega como si fuera el identificador del estudiante. Ambos identificadores son distintos (en los datos de prueba, `estudiante01` tiene `id_usuario` 3 e `id_estudiante` 1 si el seed se ejecuta sobre una base vacía). Pendiente de decisión del equipo: dónde se traduce de usuario a estudiante y cómo recibe la presentación esa identidad sin confiar en datos manipulables desde el navegador.

---

## 5. Design Decisions & Decision Record

### Decision A — Architectural

| | |
|---|---|
| **Context** | REQ-10 tiene cuatro resultados distintos y un riesgo de error de acceso a los datos (impacto High). El estudiante usa un frontend web y los datos le llegan ya procesados (ADR-0002, ADR-0005); el backend se invoca como librería compartida vía FFI (ADR-0007) y accede a la base de datos mediante un script PHP (ADR-0008). |
| **Decision** | Presentación de Asignaciones nunca accede a Registro de Asignaciones. Toda consulta pasa por Consulta de Asignaciones, que es el único componente que decide el resultado y conoce el acceso a los datos. |
| **Rationale** | Los resultados del flujo y el fallo de acceso a los datos se resuelven en un solo lugar; a la presentación solo le queda tratar la falta de respuesta de Consulta como `PROBLEMA_DE_COMUNICACION` (AC-03, AC-04 y los flujos alternativo y de excepción de UC-01). |
| **Trade-off accepted** | Un componente y un salto adicionales para una función de solo lectura, con algo más de latencia, y un estado (`PROBLEMA_DE_COMUNICACION`) que puede originarse en dos puntos (el fallo de acceso a los datos y la falta de respuesta de Consulta). Se descartó que la presentación consultara el registro directamente porque cada resultado y cada fallo tendrían que manejarse en la interfaz. |

### Decision B — Detailed design

| | |
|---|---|
| **Context** | El flujo de excepción de REQ-10 pasó de mostrar un código de error HTTP a informar un problema de comunicación y pedir reintentar. Hay tres mensajes distintos para los casos no disponibles. |
| **Decision** | `ConsultaAsignaciones` devuelve siempre un `ResultadoConsulta` con un `EstadoConsulta`: nunca textos ni errores que se propaguen. El texto de cada mensaje vive solo en `CatalogoMensajes`. |
| **Rationale** | Un cambio de redacción, como el de la corrección de REQ-10, afecta una sola clase, y `ConsultaAsignaciones` se puede verificar contra AC-03 y AC-04 sin depender de textos. |
| **Trade-off accepted** | Todo estado nuevo exige actualizar tres clases y la serialización del estado en la frontera JSON, y si `CatalogoMensajes` olvida un estado, el estudiante no recibe mensaje alguno. |

### ADR

**ADR file:** `docs/adr/0006-consulta-de-asignaciones-unico-punto-de-acceso.md` — records Decision A. Estado: Aceptado; la fecha del ADR sigue pendiente de formalizar (`AAAA-MM-DD`).

---

## 6. Traceability

| Requirement ID | Use Case | Component(s) | Class(es) |
|---|---|---|---|
| REQ-10 | UC-01 Ver comedores asignados | Presentación de Asignaciones, Consulta de Asignaciones, Registro de Asignaciones | PresentacionAsignaciones, CatalogoMensajes, ConsultaAsignaciones, ResultadoConsulta, EstadoConsulta, RepositorioAsignaciones, PeriodoAsignacion, ComedorAsignado |
| REQ-01 | N/A: proceso interno sin caso de uso (REQ-01, sección 4.3) | Cálculo de Asignaciones, Registro de Asignaciones | RepositorioAsignaciones (`guardarComedoresAsignados`), ComedorAsignado. Las clases internas de Cálculo de Asignaciones se diseñan con REQ-01 |

---

## 7. Optional — AI-Assisted Design Reflection

Se usó una IA para revisar este borrador contra ai_context_design.md y ai_context_adrs.md.
Estas son las recomendaciones recibidas y lo que hizo el equipo con cada una.

| Recomendación de la IA | Decisión del equipo | Motivo |
|---|---|---|
| ADR-0006: dejar una sola decisión (toda consulta pasa por Consulta de Asignaciones y Presentación no accede a Registro de Asignaciones) y mover la regla de falta de respuesta a Consecuencias | Modificada: se aceptó la estructura y el equipo ajustó la redacción de la Decisión | Pendiente |
| Diagrama de componentes: ampliar el rótulo a "ver comedores asignados / reintentar consulta" y agregar una nota sobre el ADR-0002 | Pendiente | Pendiente |
| Diagrama de clases: agregar multiplicidad a todas las asociaciones continuas y accesores a PeriodoAsignacion y ComedorAsignado | Pendiente | Pendiente |
| Documento: corregir la fecha, marcar los Inputs faltantes como Pendiente, reformular el hallazgo 1 y dejar como brecha la rama que prevalece en 3.4 | Pendiente | Pendiente |
| Documento: señalar las brechas de identificación del estudiante, la precondición de UC-01, BR-01 frente a "semana en curso" y quién escribe el periodo vigente | Pendiente | Pendiente |
| Segunda revisión: comedores parciales, contrato de buscarPeriodoVigente(), dependencia faltante hacia EstadoConsulta y contradicciones en las secciones 4 y 5 | Pendiente | Pendiente |

---

## 8. Consistency Checklist

- [x] Every component in the diagram appears in the responsibilities table, and the other way around. *(El almacén "Asignaciones de Beneficiarios" aparece en la sección 2.1 y en la tabla de componentes como dependencia externa.)*
- [x] Every class belongs to an identifiable component.
- [x] Components are named by responsibility, not technology.
- [x] Nothing inside the system boundary is something you do not control.
- [x] Provided and required capabilities match across components (what one requires, another provides). *(La capacidad requerida por Registro de Asignaciones, "consultar y guardar datos de asignaciones", corresponde al sistema externo Asignaciones de Beneficiarios, documentado en la sección 2.1.)*
- [x] Both decisions name a real cost or limitation, and at least one has an ADR. *(Ambas nombran su costo; ADR-0006 aceptado, con fecha pendiente.)*
- [x] The traceability table has no empty rows and no orphan components or classes.
- [ ] Diagrams render correctly on GitHub. *(Pendiente de verificar en la vista previa de GitHub tras los cambios en los diagramas 2.2 y 3.2.)*
