# Almuérzate — Interaction & Data Design v1.0 (REQ-11)

| | |
|---|---|
| **Team** | Almuérzate |
| **Members** | @amadodev07, @juanfpg1, @xedroc422, @alfredoquev, @julondono07 |
| **Status** | Draft |
| **Date** | 2026-11-30 |
| **Inputs** | `docs/design/Architectural and Detailed design REQ-11 V1.0.md` (D1 de REQ-11), `docs/requirements/REQ-11.md` (UC-02), `docs/requirements/REQ-10.md` (UC-01), `docs/design/02_Interaction_and_Data_Design.md` (D2 de REQ-10), `docs/adr/0009-verificacion-de-identidad-unico-punto-de-acceso.md` (Propuesto) |

> **Alcance:** este documento cubre REQ-11 (inicio de sesión de estudiantes beneficiarios y administradores). UC-01 (REQ-10) aparece como segundo caso de uso porque necesita la sesión que habilita REQ-11; su diseño interno no se repite aquí (ver D2 de REQ-10). El diseño de REQ-11 y el ADR-0009 siguen en estado Draft / Propuesto.

---

## 1. Behavior — Selected Use Cases

### 1.1 Iniciar sesión — from requirement [REQ-11]

```mermaid
sequenceDiagram
    actor Per as Estudiante beneficiario o administrador
    participant PIS as Presentación de Inicio de Sesión
    participant CMA as CatalogoMensajesAcceso
    participant VI as Verificación de Identidad
    participant RC as Registro de Cuentas

    Per->>PIS: iniciar sesión (credenciales)
    PIS->>VI: verificarCredenciales(credenciales)

    alt VI no responde o su respuesta es inválida
        Note over PIS: PIS asume el estado PROBLEMA_DE_COMUNICACION
    else VI responde
        alt entrada malformada
            VI-->>PIS: ResultadoInicioSesion CREDENCIALES_NO_VALIDAS
        else entrada bien formada
            VI->>RC: buscarPorCredenciales(credenciales)
            alt falla de acceso a datos
                RC-->>VI: fallo
                VI-->>PIS: ResultadoInicioSesion PROBLEMA_DE_COMUNICACION
            else no existe una cuenta con esas credenciales
                RC-->>VI: sin cuenta
                VI-->>PIS: ResultadoInicioSesion CREDENCIALES_NO_VALIDAS
            else existe la cuenta
                RC-->>VI: CuentaUsuario con idUsuario y rol
                VI-->>PIS: ResultadoInicioSesion SESION_INICIADA con la cuenta
            end
        end
    end

    alt estado SESION_INICIADA
        PIS-->>Per: acceso según el rol (el estudiante accede a Presentación de Asignaciones)
    else cualquier otro estado
        PIS->>CMA: mensajePara(estado)
        CMA-->>PIS: texto del mensaje
        PIS-->>Per: mensaje del estado
        opt el estado es PROBLEMA_DE_COMUNICACION
            Per->>PIS: reintentar(credenciales)
            Note over PIS: repite el flujo desde verificarCredenciales
        end
    end
```

| Use Case step or flow | Message(s) in the diagram | Information exchanged | Operation defined in (Deliverable 1) |
|---|---|---|---|
| Main flow, steps 1 y 2: la persona solicita iniciar sesión y entrega sus credenciales | `iniciar sesión` | `credenciales` | `PresentacionInicioSesion.iniciarSesion` (capacidad "Iniciar sesión") |
| Main flow, step 3: el sistema verifica las credenciales | `verificarCredenciales`, `buscarPorCredenciales` | `credenciales`, `CuentaUsuario` | `VerificacionIdentidad.verificarCredenciales`, `RepositorioCuentas.buscarPorCredenciales` |
| Main flow, step 4 [AC-05]: reconoce el rol y concede acceso | Rama "existe la cuenta" y rama "estado SESION_INICIADA" | `ResultadoInicioSesion` SESION_INICIADA con `idUsuario` y `rol` | `VerificacionIdentidad.verificarCredenciales`, `PresentacionInicioSesion.iniciarSesion` (habilitar acceso) |
| Alternative flow [AC-06]: credenciales no válidas | Ramas "entrada malformada" y "no existe una cuenta", `mensajePara` | `ResultadoInicioSesion` CREDENCIALES_NO_VALIDAS, texto | `ValidadorCredenciales.esValidaEntrada`, `VerificacionIdentidad.verificarCredenciales`, `CatalogoMensajesAcceso.mensajePara` |
| Exception: no se pueden verificar las credenciales por falla de acceso a los datos | Rama "falla de acceso a datos" y rama "VI no responde", `mensajePara` | `ResultadoInicioSesion` PROBLEMA_DE_COMUNICACION, texto | `VerificacionIdentidad.verificarCredenciales` (falla de acceso), `PresentacionInicioSesion` (falta de respuesta o respuesta inválida), `CatalogoMensajesAcceso.mensajePara` |
| Exception: la persona reintenta | `reintentar` | `credenciales` | `PresentacionInicioSesion.reintentar` |

> Si la entrada está malformada y a la vez hay una falla de acceso a datos, prevalece `CREDENCIALES_NO_VALIDAS`: la entrada se valida primero y no llega a consultarse el registro (brecha ya registrada en D1, sección 3.4).

---

### 1.2 Ver comedores asignados — from requirement [REQ-10]

Se incluye porque es el caso de uso que consume la sesión iniciada en 1.1. El detalle de sus contratos está en el D2 de REQ-10.

```mermaid
sequenceDiagram
    actor Est as Estudiante beneficiario
    participant PA as Presentación de Asignaciones
    participant CA as Consulta de Asignaciones
    participant RA as Registro de Asignaciones

    Est->>PA: ver comedores asignados
    Note over PA: idEstudiante sale de la sesión iniciada en REQ-11 (mecanismo sin definir, OQ-1)
    PA->>CA: consultarComedoresAsignados(idEstudiante)

    alt CA no responde
        Note over PA: PA asume el estado PROBLEMA_DE_COMUNICACION
    else CA responde
        CA->>RA: buscarPeriodoVigente()
        alt falla de acceso a datos
            RA-->>CA: fallo
            CA-->>PA: ResultadoConsulta PROBLEMA_DE_COMUNICACION
        else no hay periodo vigente
            RA-->>CA: sin periodo
            CA-->>PA: ResultadoConsulta SIN_PERIODO_VIGENTE
        else hay periodo vigente
            RA-->>CA: PeriodoAsignacion
            CA->>RA: buscarComedoresAsignados(idEstudiante, periodo)
            alt falla de acceso a datos
                RA-->>CA: fallo
                CA-->>PA: ResultadoConsulta PROBLEMA_DE_COMUNICACION
            else sin comedores asignados
                RA-->>CA: lista vacía
                CA-->>PA: ResultadoConsulta NO_ASIGNADOS_AUN
            else con comedores asignados
                RA-->>CA: lista de ComedorAsignado
                CA-->>PA: ResultadoConsulta DISPONIBLE con la lista
            end
        end
    end

    alt estado DISPONIBLE
        PA-->>Est: nombre de cada comedor con su día
    else cualquier otro estado
        PA-->>Est: mensaje del estado (CatalogoMensajes)
        opt el estado es PROBLEMA_DE_COMUNICACION
            Est->>PA: reintentar(idEstudiante)
        end
    end
```

| Use Case step or flow | Message(s) in the diagram | Information exchanged | Operation defined in (Deliverable 1) |
|---|---|---|---|
| Precondición: el estudiante inició sesión (UC-02) | Nota sobre `idEstudiante` | `idEstudiante` | Resultado de 1.1 (`CuentaUsuario`) |
| Main flow, steps 1 a 3 [AC-03] | `ver comedores asignados`, `consultarComedoresAsignados`, `buscarPeriodoVigente`, `buscarComedoresAsignados` | `idEstudiante`, `PeriodoAsignacion`, lista de `ComedorAsignado` | `PresentacionAsignaciones.mostrar`, `ConsultaAsignaciones.consultarComedoresAsignados`, `RepositorioAsignaciones` |
| Alternative flows [AC-04] | Ramas "no hay periodo vigente" y "sin comedores asignados" | `SIN_PERIODO_VIGENTE`, `NO_ASIGNADOS_AUN` | `ConsultaAsignaciones.consultarComedoresAsignados`, `CatalogoMensajes.mensajePara` |
| Exception | Ramas de falla y "CA no responde", `reintentar` | `PROBLEMA_DE_COMUNICACION` | `ConsultaAsignaciones`, `PresentacionAsignaciones.reintentar` |

---

## 2. Data Design

### 2.1 Principal information the system needs

| Information | Needed by (use cases) | Persisted? | Why (or why not) |
|---|---|---|---|
| Usuarios (nombre, apellido, username, passkey, indicador de administrador) | UC-02 | Yes | Una cuenta existe independientemente de cualquier intento de inicio de sesión y debe conservarse entre sesiones. Son los datos más sensibles del modelo (RFC, Seguridad) |
| Estudiantes beneficiarios (vínculo con su usuario) | UC-02 (reconocer el rol y obtener `idEstudiante`), UC-01 | Yes | Solo los beneficiarios reciben asignación. Su relación con el usuario sirve para saber si la cuenta es de un estudiante beneficiario |
| Rol de la cuenta (`RolUsuario`) | UC-02 | No | Se deduce en cada verificación: administrador si `es_administrador` es verdadero, estudiante beneficiario si existe un registro en ESTUDIANTE_BENEFICIARIO. Guardarlo crearía una segunda fuente de verdad |
| Credenciales escritas por la persona | UC-02 | No | Solo viajan durante la verificación. No se guardan ni se registran |
| `ResultadoInicioSesion` y `EstadoInicioSesion` | UC-02 | No | Se calculan en cada intento a partir de la entrada y de la cuenta |
| Textos de los mensajes de acceso | UC-02 | No | Son textos fijos de la presentación (`CatalogoMensajesAcceso`), no datos de negocio |
| Sesión activa (quién tiene la sesión iniciada y por cuánto tiempo) | UC-02, UC-01 | Sin decidir | REQ-11 y D1 no definen cómo se conserva la sesión ni sus políticas (OQ-1, OQ-5). No se inventa un almacenamiento |
| Asignaciones, periodos y comedores | UC-01 | Yes | Definidos en el D2 de REQ-10 (sección 2.1); no se redefinen aquí |

### 2.2 Data model

**Justification:** relacional (ADR-0001, PostgreSQL). Las cuentas y su vínculo con el estudiante tienen reglas de integridad directas (un nombre de usuario identifica una sola cuenta y un usuario es propietario de a lo sumo un estudiante). Es el mismo modelo ya migrado para REQ-10; aquí solo se detallan las entidades que usa REQ-11.

```mermaid
erDiagram
    USUARIO ||--o| ESTUDIANTE_BENEFICIARIO : "es propietario de"
    ESTUDIANTE_BENEFICIARIO ||--o{ ASIGNACION : tiene

    USUARIO {
        int id_usuario PK
        string nombre
        string apellido
        string username UK
        string passkey
        boolean es_administrador
    }
    ESTUDIANTE_BENEFICIARIO {
        int id_estudiante PK
        int id_usuario FK
    }
    ASIGNACION {
        int id_asignacion PK
        int id_estudiante FK
    }
```

> ASIGNACION se muestra solo para ubicar la relación con UC-01; sus demás atributos están en el D2 de REQ-10.

| Entity / document type | Meaning in the system | Identifier | Constraints (required, unique, allowed values) |
|---|---|---|---|
| USUARIO | Persona con una cuenta en el sistema, sea estudiante beneficiario o administrador | `id_usuario` | `nombre`, `apellido`, `username` y `passkey` requeridos. `username` único. `es_administrador` requerido, falso por defecto. La `passkey` nunca se devuelve en una consulta. Cómo se almacena y compara: OQ-4 |
| ESTUDIANTE_BENEFICIARIO | Estudiante que recibe asignación; pertenece a un usuario propietario | `id_estudiante` | `id_usuario` requerido, único y clave foránea a USUARIO (a lo sumo un estudiante por usuario, suposición del D2 de REQ-10, OQ-9 allí) |

**Correspondencia entre el modelo y los contratos (sección 3)**

| Elemento del contrato / D1 | Se obtiene del modelo así |
|---|---|
| `Credenciales` | Supuesto: `username` y clave escritos por la persona (OQ-2). Se compara contra `USUARIO.username` y `USUARIO.passkey` (OQ-4) |
| `CuentaUsuario.idUsuario` | `USUARIO.id_usuario` |
| `CuentaUsuario.rol` | `ADMINISTRADOR` si `USUARIO.es_administrador` es verdadero. `ESTUDIANTE_BENEFICIARIO` si existe una fila en ESTUDIANTE_BENEFICIARIO con ese `id_usuario`. Otros casos: OQ-3 |
| `IdEstudiante` (necesario para UC-01) | `ESTUDIANTE_BENEFICIARIO.id_estudiante` del usuario. No es lo mismo que `id_usuario` (ver sección 4, cambio propuesto 1) |
| `EstadoInicioSesion` | No se almacena: se deduce de la validación de la entrada, de si existe la cuenta y de si el acceso a los datos falló |

### 2.3 Data Ownership

| Information | Authoritative owner (component responsible for maintaining it) | Consumed by (uses it without owning it) | Access through |
|---|---|---|---|
| Usuarios | Registro de Cuentas | Verificación de Identidad (lee, para verificar credenciales y determinar el rol) | `RepositorioCuentas` (`buscarPorCredenciales`) |
| Estudiantes beneficiarios | Registro de Cuentas (vínculo usuario-estudiante). La fuente externa de quiénes son beneficiarios sigue sin definir (OQ-3) | Verificación de Identidad (rol y `idEstudiante`). Registro de Asignaciones solo referencia `id_estudiante` en ASIGNACION, sin mantener el vínculo | `RepositorioCuentas` |
| Asignaciones, periodos y comedores | Registro de Asignaciones (D2 de REQ-10) | Consulta de Asignaciones (UC-01) | `RepositorioAsignaciones` |

> Quién crea o actualiza las cuentas no está definido en las fuentes. No se asigna a un actor ni componente inexistente: es OQ-3.

### 2.4 Business rules and invariants enforced in data

| Business rule or invariant | Where it is enforced (component logic / data constraint / both) | How |
|---|---|---|
| REQ-11 no define reglas de negocio (`N/A — none identified`) | N/A | Las invariantes siguientes son de diseño, no reglas del dominio |
| Un nombre de usuario identifica a una sola cuenta | Data | `username` requerido y único en USUARIO |
| Un usuario es propietario de a lo sumo un estudiante beneficiario (suposición) | Data | `id_usuario` requerido y único en ESTUDIANTE_BENEFICIARIO, con clave foránea a USUARIO |
| Las credenciales no se exponen (RFC, Seguridad) | Logic | `ResultadoInicioSesion` y `CuentaUsuario` solo llevan estado, `idUsuario` y rol. La passkey no sale de `RepositorioCuentas` |
| Las entradas malformadas no llegan al acceso a datos (riesgo de inyección de comandos) | Logic | `ValidadorCredenciales` se evalúa antes de `RepositorioCuentas`. Además, el ejecutor del script PHP valida cada argumento con lista blanca (ADR-0008, Propuesto) |
| Credenciales inexistentes y malformadas se tratan igual (AC-06, D1 Decisión B) | Logic | Ambos casos devuelven `CREDENCIALES_NO_VALIDAS`, sin indicar si la cuenta existe |
| Una cuenta autenticada tiene un único rol reconocido | Logic | `VerificacionIdentidad` deduce un `RolUsuario` por cuenta. Qué pasa si una cuenta es administrador y a la vez tiene un estudiante, o no tiene ninguno de los dos roles: OQ-3 |

---

## 3. Interface Contract

**Interaction chosen** (from diagram 1.1, message `verificarCredenciales(credenciales)` de Presentación de Inicio de Sesión hacia Verificación de Identidad):
> Es el punto único de acceso definido por la Decisión A de D1 y el ADR-0009 (Propuesto): ahí se validan las entradas, se resuelven los tres resultados de UC-02 y se contiene el fallo de acceso a los datos.

| Element | Specification |
|---|---|
| **Operation and purpose** | `verificarCredenciales(credenciales)`: determinar si la persona puede iniciar sesión y con qué rol, o la razón por la que no |
| **Input** (parameters and types) | `credenciales` (`Credenciales`): lo que la persona escribió. Supuesto: `username` y clave, ambos como texto (OQ-2). Puede estar vacío o malformado: el contrato lo contempla |
| **Output** (successful result and data structure) | `ResultadoInicioSesion`: un `EstadoInicioSesion` (`SESION_INICIADA`, `CREDENCIALES_NO_VALIDAS` o `PROBLEMA_DE_COMUNICACION`) y, solo si el estado es `SESION_INICIADA`, una `CuentaUsuario` con `idUsuario` y `rol` (`ESTUDIANTE_BENEFICIARIO` o `ADMINISTRADOR`) |
| **Preconditions** | `credenciales` no es nulo. La persona no ha iniciado sesión (precondición de UC-02, la cumple quien invoca) |
| **Postconditions** | Siempre se devuelve un `ResultadoInicioSesion`: nunca una excepción ni un texto hacia la presentación. Primero se valida la entrada y después se consulta el registro, así que una entrada malformada devuelve `CREDENCIALES_NO_VALIDAS` aunque el acceso a datos esté fallando. Si el estado no es `SESION_INICIADA`, no hay cuenta en el resultado. El resultado nunca contiene la passkey |
| **Failure outcomes** | Entrada malformada: `CREDENCIALES_NO_VALIDAS`. Cuenta inexistente o clave incorrecta: `CREDENCIALES_NO_VALIDAS` (indistinguibles para quien invoca). Falla de acceso a los datos (no se pudo lanzar `php`, error de PostgreSQL o JSON inválido): `PROBLEMA_DE_COMUNICACION`. En ningún caso se modifica algún dato |
| **Invariants and side effects** | Side effects: ninguno, es solo lectura. No se registra ni se limita el número de intentos fallidos (políticas de sesión abiertas, OQ-5). Invariant: `SESION_INICIADA` implica una cuenta con un rol; los otros estados implican ausencia de cuenta |

**Testable examples** (con los datos de prueba de `seed_001.sql`)

| Case | Before | Request | Expected |
|---|---|---|---|
| Estudiante con credenciales válidas [AC-05] | Existe `estudiante01` con un registro en ESTUDIANTE_BENEFICIARIO | `verificarCredenciales` con su username y su clave | `SESION_INICIADA`, rol `ESTUDIANTE_BENEFICIARIO` |
| Administrador con credenciales válidas [AC-05] | Existe `admin01` con `es_administrador` verdadero | `verificarCredenciales` con su username y su clave | `SESION_INICIADA`, rol `ADMINISTRADOR` |
| Clave incorrecta [AC-06] | Existe `estudiante01` | `verificarCredenciales` con su username y otra clave | `CREDENCIALES_NO_VALIDAS`, sin cuenta |
| Usuario inexistente [AC-06] | No existe el username escrito | `verificarCredenciales` con ese username y cualquier clave | `CREDENCIALES_NO_VALIDAS` (mismo resultado que el caso anterior) |
| Entrada malformada | Cualquier estado de los datos | `verificarCredenciales` con campos vacíos o con caracteres no permitidos | `CREDENCIALES_NO_VALIDAS`, sin consultar el registro |
| Falla de acceso a datos | PostgreSQL no responde o `php` no está disponible | `verificarCredenciales` con credenciales bien formadas | `PROBLEMA_DE_COMUNICACION`, sin cuenta |

---

## 4. Cross-Consistency & Changes to Deliverable 1

| Check | Result |
|---|---|
| Every participant in a sequence diagram is an actor, a component, a class or an external system from Deliverable 1 | Yes. En 1.1: Presentación de Inicio de Sesión, Verificación de Identidad y Registro de Cuentas son componentes de D1 de REQ-11 (2.2); `CatalogoMensajesAcceso` es una clase de D1 (3.3) que pertenece a Presentación de Inicio de Sesión. En 1.2: componentes de D1 de REQ-10. `ValidadorCredenciales` actúa dentro de Verificación de Identidad y no se dibuja como participante |
| Every message corresponds to a capability, operation or contract | Yes. Cada mensaje está mapeado en las tablas 1.1 y 1.2 a una operación de D1 |
| Every entity or document type is reflected in the class diagrams, or the reason it is not is stated | USUARIO y ESTUDIANTE_BENEFICIARIO no tienen clase propia: D1 solo modela `CuentaUsuario` (`idUsuario`, `rol`) como proyección de lectura, para no exponer credenciales. `RolUsuario` no es una entidad: se deduce (2.1). ASIGNACION está cubierta por el D2 de REQ-10 |
| Every persisted information element has exactly one authoritative owner | Yes (2.3). La sesión activa queda sin decidir y sin dueño (OQ-1); la fuente externa de los beneficiarios queda en OQ-3 |
| The contract agrees with the sequence diagram and with the data model (same behavior in all three views) | Yes para los tres resultados de UC-02, la precedencia validación → registro y el reintento. Lo no definido (OQ-1 a OQ-6) no se resuelve por suposición |

**Changes made to Deliverable 1 because of this deliverable**
> Ninguno aplicado: D1 de REQ-11 es el borrador vigente y este documento se ajustó a él. Se detectaron dos puntos de alineación, pendientes de decisión del equipo:
>
> 1. **`idUsuario` frente a `idEstudiante`:** `CuentaUsuario` entrega `idUsuario`, pero UC-01 consulta por `IdEstudiante` (`ESTUDIANTE_BENEFICIARIO.id_estudiante`), que en general es otro valor. Conviene que, para un estudiante beneficiario, el resultado de la verificación permita obtener su `idEstudiante` (por ejemplo, un atributo opcional en `CuentaUsuario` o una operación del registro). Si no, el frontend podría consultar con un identificador equivocado. Se actualizaría D1 de REQ-11 (3.2 y 3.3).
> 2. **Dueño de los usuarios:** el D2 de REQ-10 (2.3 y sección 4, punto 3) asignó los usuarios, de forma provisional, a Registro de Asignaciones. Este documento los asigna a Registro de Cuentas, que es el componente de D1 de REQ-11 para ese fin. Falta actualizar esa tabla en el D2 de REQ-10.
>
> Observación de implementación (no cambia el diseño): la lista blanca de `query-fetcher.php` aún no tiene una función para buscar cuentas, y la lista blanca de argumentos del ejecutor C++ solo admite letras, dígitos, `-`, `_` y `.` (ver OQ-4).

---

## 5. Open Questions

> **OQ-1.** ¿Cómo se conserva la sesión entre solicitudes y cómo recibe REQ-10 el identificador del estudiante de forma confiable? Hoy el frontend guarda el id en `localStorage` y la consulta de comedores lo recibe por parámetro de URL, ambos manipulables desde el navegador (el propio `sesion.js` lo advierte). REQ-10 también deja abierto qué ocurre si alguien sin sesión intenta consultar.
>
> **OQ-2.** ¿Con qué credenciales inicia sesión cada rol? Este documento supone `username` y clave para ambos, por coherencia con USUARIO y con el formulario actual; REQ-11 no lo define.
>
> **OQ-3.** ¿Quién crea y mantiene las cuentas y cómo se determina que una persona es estudiante beneficiario o administrador? Tampoco está definido qué rol tiene una cuenta que sea a la vez administrador y estudiante, ni una que no sea ninguno de los dos (por ejemplo, estudiantes no beneficiarios o trabajadores de los comedores).
>
> **OQ-4.** ¿Cómo se almacena y compara la passkey? La migración indica que solo debería guardarse un hash, pero los datos de prueba usan texto plano y no hay una función de búsqueda de cuentas. Además, pasar la clave como argumento del subproceso `php` (ADR-0008, Propuesto) exige una lista blanca que hoy rechazaría claves con símbolos, y los argumentos pueden verse en la lista de procesos del servidor.
>
> **OQ-5.** ¿Qué políticas de sesión aplican (duración, cierre de sesión e intentos fallidos repetidos)? El contrato 3.1 no registra ni limita intentos.
>
> **OQ-6.** El reintento ante una falla de acceso a datos se adoptó en D1 (análogo a REQ-10), pero `REQ-11.md` lo deja como Open Question. Hay que formalizarlo allí.

---

## 6. Optional — AI-Assisted Design Reflection

> Pendiente: el equipo no ha registrado una recomendación de IA para este documento.

---

## 7. Consistency Checklist

- [x] Two use cases from the project, each traceable to a Use Case written in the requirements. *(UC-02 en REQ-11.md y UC-01 en REQ-10.md.)*
- [x] Each sequence diagram shows the main flow and at least one alternative or exception flow.
- [x] No business behavior is invented: anything unspecified is marked as an assumption or Open Question.
- [x] Section 2.1 explains what is NOT persisted as well as what is.
- [x] The data model has identifiers, relationships and constraints, not only boxes.
- [x] Every piece of principal information has one authoritative owner, and consumers are listed (Section 2.3). *(Excepto la sesión activa, marcada como sin decidir: OQ-1.)*
- [x] The contract defines input, output, preconditions, postconditions and failure outcomes.
- [x] Sequence, data model and contract describe the same behavior.
- [ ] Diagrams render correctly on GitHub (or the exported images are embedded). *(Pendiente de verificar en la vista previa de GitHub.)*
