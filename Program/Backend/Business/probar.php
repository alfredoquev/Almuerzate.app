<?php
ini_set('display_errors', '1');
error_reporting(E_ALL);
$ffi = FFI::cdef("
    char* consultarComedoresAsignados(const char* idEstudiante, const char* rutaScript);
    void  liberarCadena(char* s);
", __DIR__ . '/main.dll');
$p = $ffi->consultarComedoresAsignados('2', __DIR__ . '/query-fetcher.php');
echo FFI::isNull($p) ? 'NULL' : FFI::string($p);