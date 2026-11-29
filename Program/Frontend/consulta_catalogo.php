<?php
declare(strict_types=1);
header('Content-Type: application/json; charset=utf-8');

$script = realpath(__DIR__ . '/../Backend/Business/query-fetcher.php');
try {
    if ($script === false) throw new RuntimeException('No se encontró query-fetcher.php');
    $raw = shell_exec('php ' . escapeshellarg($script) . ' listar_comedores');
    $r = json_decode((string)$raw, true, 512, JSON_THROW_ON_ERROR);
    if (($r['status'] ?? '') !== 'success') throw new RuntimeException('error de base de datos');

    $comedores = array_map(fn($f) => [
        'id'              => (int)$f['id_comedor'],
        'nombre'          => $f['nombre_comedor'],
        'capacidadMaxima' => (int)$f['capacidad_maxima'],
    ], $r['queryResult']);

    echo json_encode(['comedores' => $comedores], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[consulta_catalogo.php] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['comedores' => []]);
}