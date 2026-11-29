<?php
declare(strict_types=1);

// consulta_comedores.php: puente entre el frontend y el backend para REQ-10.
// El estado de la consulta lo decide el backend (ConsultaAsignaciones); este archivo
// solo valida la entrada, llama a la librería y entrega el resultado.
// Contrato de salida (no cambia para el front):
//   { "estado": "...", "comedoresAsignados": [ { "dia": "...", "nombreComedor": "..." } ] }
// El login vive en login.php; este archivo no autentica a nadie.

header('Content-Type: application/json; charset=utf-8');

const ESTADO_PROBLEMA = 'PROBLEMA_DE_COMUNICACION';

// ─── Respuesta ───────────────────────────────────────────────────────
function responder(string $estado, array $comedores = [], int $codigo = 200): void
{
    http_response_code($codigo);
    echo json_encode(
        ['estado' => $estado, 'comedoresAsignados' => $comedores],
        JSON_UNESCAPED_UNICODE
    );
    exit;
}

// ─── Entrada ─────────────────────────────────────────────────────────
function leerIdUsuario(): ?int
{
    $id = filter_var(
        $_GET['usuario'] ?? null,
        FILTER_VALIDATE_INT,
        ['options' => ['min_range' => 1]]
    );
    return $id === false ? null : $id;
}

// ─── Acceso al backend (único lugar que conoce FFI y las rutas) ──────
// Llama a consultarComedoresAsignados() de main.cpp y devuelve el sobre ya decodificado:
// {"id":4,"fuente":"...","tipo":"json","datos":{"estado":"...","comedores":[...]}}
function llamarBackend(string $idEstudiante): array
{
    $dirLib     = __DIR__ . '/../Backend/Business';
    $rutaLib    = $dirLib . (PHP_OS_FAMILY === 'Windows' ? '/main.dll' : '/main.so');
    $rutaScript = realpath($dirLib . '/query-fetcher.php');

    if ($rutaScript === false) {
        throw new RuntimeException('No se encontró query-fetcher.php');
    }

    $ffi = FFI::cdef("
        char* consultarComedoresAsignados(const char* idEstudiante, const char* rutaScript);
        void  liberarCadena(char* s);
    ", $rutaLib);

    $ptr = $ffi->consultarComedoresAsignados($idEstudiante, $rutaScript);
    if (FFI::isNull($ptr)) {
        throw new RuntimeException('consultarComedoresAsignados() falló en la librería C++');
    }

    try {
        $texto = FFI::string($ptr);
    } finally {
        $ffi->liberarCadena($ptr); // siempre se libera
    }

    $decoded = json_decode($texto, true, 512, JSON_THROW_ON_ERROR);
    if (!is_array($decoded)) {
        throw new RuntimeException('Respuesta del backend no es un objeto JSON');
    }
    return $decoded;
}

// ─── Flujo principal ─────────────────────────────────────────────────
$idUsuario = leerIdUsuario();
if ($idUsuario === null) {
    responder(ESTADO_PROBLEMA, [], 400);
}

try {
    $r = llamarBackend((string)$idUsuario);

    $datos = $r['datos'] ?? null;
    if (!is_array($datos) || !isset($datos['estado']) || !is_string($datos['estado'])) {
        throw new RuntimeException('Respuesta del backend sin estado');
    }
    $comedores = $datos['comedores'] ?? [];
    if (!is_array($comedores)) {
        throw new RuntimeException('comedores inválido');
    }

    responder($datos['estado'], $comedores);
} catch (Throwable $e) {
    error_log('[consulta_comedores.php] ' . $e->getMessage()); // el detalle queda en el log
    responder(ESTADO_PROBLEMA, [], 500);
}