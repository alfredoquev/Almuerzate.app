#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include "clases.hpp"

using namespace std;

#ifdef _WIN32
  #define API __declspec(dllexport)
#else
  #define API __attribute__((visibility("default")))
#endif

// Un identificador por funcion; PHP/front lo leen en "id"
enum Funcion : int {
    FUNC_BUSCAR_PERIODO    = 1,   // buscar_periodo_vigente(p_fecha)
    FUNC_BUSCAR_COMEDORES  = 2,   // buscar_comedores_asignados(p_id_estudiante, p_id_periodo)
    FUNC_GUARDAR_COMEDORES = 3,   // guardar_comedores_asignados(p_id_estudiante, p_comedores, p_id_periodo)
    FUNC_CONSULTAR         = 4,   // consulta completa de REQ-10
    FUNC_LIBRE             = 9    // string/JSON arbitrario
};

static const char *nombreFuncion(int f)
{
    switch (f)
    {
    case FUNC_BUSCAR_PERIODO:    return "BUSCAR_PERIODO_VIGENTE";
    case FUNC_BUSCAR_COMEDORES:  return "BUSCAR_COMEDORES_ASIGNADOS";
    case FUNC_GUARDAR_COMEDORES: return "GUARDAR_COMEDORES_ASIGNADOS";
    case FUNC_CONSULTAR:         return "CONSULTAR_COMEDORES_ASIGNADOS";
    case FUNC_LIBRE:             return "LIBRE";
    }
    return nullptr;
}

static string jsonEscape(const string &s)
{
    string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s)
    {
        switch (c)
        {
        case '"':  o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n";  break;
        case '\r': o += "\\r";  break;
        case '\t': o += "\\t";  break;
        default:
            if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
            else o += static_cast<char>(c);
        }
    }
    return o;
}

static string str(const string &s) { return "\"" + jsonEscape(s) + "\""; }

// Parametro entero opcional: valor < 0 -> null
static string entOpc(int v) { return v < 0 ? string("null") : to_string(v); }

static const char *nombreDia(DiaSemana d)
{
    switch (d) {
    case DiaSemana::LUNES:     return "Lunes";
    case DiaSemana::MARTES:    return "Martes";
    case DiaSemana::MIERCOLES: return "Miercoles";
    case DiaSemana::JUEVES:    return "Jueves";
    case DiaSemana::VIERNES:   return "Viernes";
    }
    return "";
}

static const char *nombreEstado(EstadoConsulta e)
{
    switch (e) {
    case EstadoConsulta::DISPONIBLE:               return "DISPONIBLE";
    case EstadoConsulta::NO_ASIGNADOS_AUN:         return "NO_ASIGNADOS_AUN";
    case EstadoConsulta::SIN_PERIODO_VIGENTE:      return "SIN_PERIODO_VIGENTE";
    case EstadoConsulta::PROBLEMA_DE_COMUNICACION: return "PROBLEMA_DE_COMUNICACION";
    }
    return "";
}

static bool pareceJson(const char *s)
{
    if (!s) return false;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') ++s;
    return *s == '{' || *s == '[';
}

// Sobre comun: {"id":..,"fuente":"..","tipo":"json|texto","datos":..}
static string envolver(int funcion, const string &datos, bool crudo)
{
    const char *nombre = nombreFuncion(funcion);
    string o = "{\"id\":" + to_string(funcion)
             + ",\"fuente\":\"" + (nombre ? nombre : "") + "\""
             + ",\"tipo\":\"" + (crudo ? "json" : "texto") + "\""
             + ",\"datos\":";
    o += crudo ? datos : str(datos);
    o += "}";
    return o;
}

static char *copiar(const string &s)
{
    char *out = static_cast<char *>(malloc(s.size() + 1));
    if (!out) return nullptr;
    memcpy(out, s.c_str(), s.size() + 1);
    return out;
}

extern "C" {

// ---------------- Solicitudes: una por funcion de la DB ----------------

// -> {"fecha":"2026-11-28"} o {"fecha":null}
API char *enviarBuscarPeriodoVigente(const char *fecha)
{
    try {
        string d = string("{\"fecha\":") + (fecha ? str(fecha) : "null") + "}";
        return copiar(envolver(FUNC_BUSCAR_PERIODO, d, true));
    } catch (...) { return nullptr; }
}

// -> {"idEstudiante":7,"idPeriodo":2}
API char *enviarBuscarComedoresAsignados(int idEstudiante, int idPeriodo)
{
    try {
        string d = "{\"idEstudiante\":" + to_string(idEstudiante)
                 + ",\"idPeriodo\":" + to_string(idPeriodo) + "}";
        return copiar(envolver(FUNC_BUSCAR_COMEDORES, d, true));
    } catch (...) { return nullptr; }
}

// comedores: ids Lunes..Viernes. idPeriodo < 0 -> null. La DB valida que sean 5.
// -> {"idEstudiante":7,"comedores":[1,2,3,4,5],"idPeriodo":null}
API char *enviarGuardarComedoresAsignados(int idEstudiante, const int *comedores, int n, int idPeriodo)
{
    if (!comedores || n < 0) return nullptr;
    try {
        string d = "{\"idEstudiante\":" + to_string(idEstudiante) + ",\"comedores\":[";
        for (int i = 0; i < n; ++i)
        {
            if (i) d += ",";
            d += to_string(comedores[i]);
        }
        d += "],\"idPeriodo\":" + entOpc(idPeriodo) + "}";
        return copiar(envolver(FUNC_GUARDAR_COMEDORES, d, true));
    } catch (...) { return nullptr; }
}

// ---------------- Respuesta (DB -> PHP -> front) ----------------
// Incrusta el JSON del PHP ({"status":...,"queryResult":[...]}) con el id de origen.
API char *enviarRespuesta(int funcion, const char *jsonDb)
{
    if (funcion < FUNC_BUSCAR_PERIODO || funcion > FUNC_GUARDAR_COMEDORES) return nullptr;
    if (!pareceJson(jsonDb)) return nullptr;
    try {
        return copiar(envolver(funcion, jsonDb, true));
    } catch (...) { return nullptr; }
}

// ---------------- Generica (JSON o string cualquiera) ----------------
API char *imprimirContenido(int funcion, const char *contenido, int esJson)
{
    if (!contenido || !nombreFuncion(funcion)) return nullptr;
    if (esJson && !pareceJson(contenido)) return nullptr;
    try {
        return copiar(envolver(funcion, contenido, esJson != 0));
    } catch (...) { return nullptr; }
}

// ---------------- Consulta completa de REQ-10 ----------------
// idEstudiante: id como texto. rutaScript: ruta ABSOLUTA de query-fetcher.php.
// Los fallos de la DB no dan NULL: llegan como estado PROBLEMA_DE_COMUNICACION.
API char *consultarComedoresAsignados(const char *idEstudiante, const char *rutaScript)
{
    if (!idEstudiante || !rutaScript) return nullptr;
    try {
        EjecutorPhp ejecutor;
        RepositorioAsignacionesPhp repositorio(ejecutor, rutaScript);
        ConsultaAsignaciones consulta(repositorio);
        ResultadoConsulta r = consulta.consultarComedoresAsignados(idEstudiante);

        string d = string("{\"estado\":\"") + nombreEstado(r.obtenerEstado())
                 + "\",\"comedores\":[";
        bool primero = true;
        for (const ComedorAsignado &c : r.obtenerComedoresAsignados()) {
            if (!primero) d += ",";
            primero = false;
            d += string("{\"dia\":\"") + nombreDia(c.getDia())
               + "\",\"nombreComedor\":" + str(c.getNombreComedor()) + "}";
        }
        d += "]}";
        return copiar(envolver(FUNC_CONSULTAR, d, true));
    } catch (...) { return nullptr; }
}

API void liberarCadena(char *s) { free(s); }

} // extern "C"