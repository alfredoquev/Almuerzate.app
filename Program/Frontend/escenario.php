<?php
// Utilidad de pruebas: emula "sin periodo vigente" y lo restaura.
header('Content-Type: application/json');

$mapa = [
    'sin_periodo' => 'escenario_sin_periodo',
    'con_periodo' => 'escenario_con_periodo',
];
$e = $_GET['escenario'] ?? '';

if ($_SERVER['REQUEST_METHOD'] !== 'POST' || !isset($mapa[$e])) {
    http_response_code(400);
    echo json_encode(['status' => 'error', 'message' => 'use POST ?escenario=sin_periodo|con_periodo']);
    exit;
}

// Reutiliza la lista blanca de query-fetcher.php, simulando sus argumentos
$argv = ['query-fetcher.php', $mapa[$e]];
require __DIR__ . '/../Backend/Business/query-fetcher.php';