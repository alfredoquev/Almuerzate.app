<?php
declare(strict_types=1);

// login.php: puente entre el frontend y el backend para REQ-11.
// El estado del inicio de sesión lo decide el backend (VerificacionIdentidad);
// este archivo valida la entrada, llama a la librería y crea la sesión del servidor.
// Salida: 200 {status:'success', usuario:{idUsuario}} | 401 credenciales | 500 problema.

header('Content-Type: application/json; charset=utf-8');

function responder(int $codigo, array $cuerpo): never
{
    http_response_code($codigo);
    echo json_encode($cuerpo);
    exit;
}

// ─── Acceso al backend (mismas rutas que consulta_comedores.php) ─────
// Devuelve el sobre decodificado:
// {"id":5,"fuente":"INICIAR_SESION","tipo":"json","datos":{"estado":"...","cuenta":{...}}}
function llamarBackend(string $usuario, string $clave): array
{
    $dirLib     = __DIR__ . '/../Backend/Business';
    $rutaLib    = $dirLib . (PHP_OS_FAMILY === 'Windows' ? '/main.dll' : '/main.so');
    $rutaScript = realpath($dirLib . '/query-fetcher.php');

    if ($rutaScript === false) {
        throw new RuntimeException('No se encontró query-fetcher.php');
    }

    $ffi = FFI::cdef("
        char* iniciarSesion(const char* usuario, const char* clave, const char* rutaScript);
        void  liberarCadena(char* s);
    ", $rutaLib);

    $ptr = $ffi->iniciarSesion($usuario, $clave, $rutaScript);
    if (FFI::isNull($ptr)) {
        throw new RuntimeException('iniciarSesion() falló en la librería C++');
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
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    responder(405, ['status' => 'error']);
}

$entrada = json_decode(file_get_contents('php://input'), true);
$usuario = trim((string)($entrada['usuario'] ?? ''));
$clave   = (string)($entrada['clave'] ?? '');

if ($usuario === '' || $clave === '') {
    responder(400, ['status' => 'error']);
}

try {
    $r = llamarBackend($usuario, $clave);

    $datos = $r['datos'] ?? null;
    if (!is_array($datos) || !isset($datos['estado']) || !is_string($datos['estado'])) {
        throw new RuntimeException('Respuesta del backend sin estado');
    }

    switch ($datos['estado']) {
        case 'SESION_INICIADA':
            $idUsuario = (int)($datos['cuenta']['idUsuario'] ?? 0);
            if ($idUsuario <= 0) {
                throw new RuntimeException('Cuenta sin idUsuario');
            }

            session_set_cookie_params([
                'httponly' => true,
                'secure'   => !empty($_SERVER['HTTPS']),
                'samesite' => 'Lax',
            ]);
            session_start();
            session_regenerate_id(true);
            $_SESSION['idUsuario'] = $idUsuario;
            $_SESSION['rol']       = (string)($datos['cuenta']['rol'] ?? '');

            responder(200, [
                'status'  => 'success',
                'usuario' => ['idUsuario' => $idUsuario],
            ]);

        case 'CREDENCIALES_NO_VALIDAS':
            responder(401, ['status' => 'error']);

        default: // PROBLEMA_DE_COMUNICACION u otro valor
            responder(500, ['status' => 'error']);
    }
} catch (Throwable $e) {
    error_log('[login.php] ' . $e->getMessage()); // el detalle queda en el log
    responder(500, ['status' => 'error']);
}
