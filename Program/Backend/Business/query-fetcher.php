<?php
// Uso: php query-fetcher.php <funcion> [args...]
//   buscar_periodo_vigente
//   buscar_comedores_asignados <id_estudiante> <id_periodo>
//   guardar_comedores_asignados <id_estudiante> <c1> <c2> <c3> <c4> <c5> [id_periodo]
//   hex = texto codificado en hexadecimal (se decodifica y se envía como cadena)
ini_set('display_errors', '0');   // un warning rompería el JSON que lee C++

$host = '34.69.97.140';
$port = '5432';
$db   = 'g2-team-1-db';
$user = 'g2_team_1_user';
$pass = 'einszweidreivierfunf';                       // no subir la contraseña real al repositorio

$dsn = "pgsql:host=$host;port=$port;dbname=$db";

$options = [
    PDO::ATTR_ERRMODE            => PDO::ERRMODE_EXCEPTION,
    PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
];

// Lista blanca: solo estas funciones se pueden ejecutar.
// 'args' son los tipos esperados a partir de argv[2]:
//   int = entero obligatorio, int_opc = entero opcional (ausente -> NULL)
//   lista5 = 5 enteros consecutivos, que se envían como un arreglo de PostgreSQL
//   iniciar_sesion <usuario_hex> <clave_hex>
$funciones = [
    'buscar_periodo_vigente' => [
        'sql'  => 'SELECT id_periodo, inicio, fin FROM public.buscar_periodo_vigente()',
        'args' => [],
    ],
    'buscar_comedores_asignados' => [
        'sql'  => 'SELECT dia, nombre_comedor FROM public.buscar_comedores_asignados(:est, :per)',
        'args' => [':est' => 'int', ':per' => 'int'],
    ],
    'guardar_comedores_asignados' => [
        'sql'  => 'SELECT public.guardar_comedores_asignados(:est, CAST(:com AS int[]), :per)',
        'args' => [':est' => 'int', ':com' => 'lista5', ':per' => 'int_opc'],
    ],
    'listar_comedores' => [
        'sql'  => 'SELECT id_comedor, nombre AS nombre_comedor, capacidad_maxima FROM public.comedor ORDER BY id_comedor',
        'args' => [],
    ],
    'iniciar_sesion' => [
        'sql'  => 'SELECT id_usuario, es_administrador FROM public.validar_login(:usu, :cla)',
        'args' => [':usu' => 'hex', ':cla' => 'hex'],
    ],
        'escenario_sin_periodo' => [
        'sql'  => "UPDATE public.periodo_asignacion SET fecha_fin = CURRENT_DATE - 1 WHERE id_periodo = 2 RETURNING id_periodo, fecha_inicio, fecha_fin",
        'args' => [],
    ],
    'escenario_con_periodo' => [
        'sql'  => "UPDATE public.periodo_asignacion SET fecha_fin = DATE '2027-01-23' WHERE id_periodo = 2 RETURNING id_periodo, fecha_inicio, fecha_fin",
        'args' => [],
    ]
];

function responder($respuesta)
{
    echo json_encode($respuesta);
    exit(0);
}

function error($mensaje)
{
    responder(['status' => 'error', 'message' => $mensaje]);
}

$nombre = $argv[1] ?? '';
if (!isset($funciones[$nombre])) {
    error('funcion no permitida');
}
$def = $funciones[$nombre];

// Validar y convertir los argumentos
$params = [];
$i = 2;
foreach ($def['args'] as $marca => $tipo) {
    if ($tipo === 'lista5') {
        $ids = [];
        for ($k = 0; $k < 5; $k++, $i++) {
            $v = filter_var($argv[$i] ?? null, FILTER_VALIDATE_INT);
            if ($v === false) error("argumento invalido: $marca");
            $ids[] = $v;
        }
        $params[$marca] = '{' . implode(',', $ids) . '}';
        continue;
    }

    if ($tipo === 'hex') {
        $raw = $argv[$i] ?? '';
        $i++;
        if ($raw === '' || strlen($raw) % 2 !== 0 || strlen($raw) > 400 || !ctype_xdigit($raw)) {
            error("argumento invalido: $marca");
        }
        $params[$marca] = hex2bin($raw);   // se envía como parámetro preparado, nunca dentro del SQL
        continue;
    }

    $raw = $argv[$i] ?? null;
    $i++;
    if ($tipo === 'int_opc' && ($raw === null || $raw === 'null')) {
        $params[$marca] = null;      // la DB usa el periodo actual
        continue;
    }
    $v = filter_var($raw, FILTER_VALIDATE_INT);
    if ($v === false) error("argumento invalido: $marca");
    $params[$marca] = $v;
}

try {
    $pdo = new PDO($dsn, $user, $pass, $options);
    $stmt = $pdo->prepare($def['sql']);
    $stmt->execute($params);
    $results = $stmt->fetchAll(PDO::FETCH_ASSOC);
    responder(['status' => 'success', 'queryResult' => $results]);
} catch (PDOException $e) {
    error($e->getMessage());
}
