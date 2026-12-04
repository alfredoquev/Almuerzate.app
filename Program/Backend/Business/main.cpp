#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include "clases.hpp"
#include "clases_sesion.hpp"

using namespace std;

#ifdef _WIN32
  #define API __declspec(dllexport)
#else
  #define API __attribute__((visibility("default")))
#endif

// Identificador de la funcion que origina el mensaje; viaja en "id"
enum Funcion : int {
    FUNC_CONSULTAR = 4,    // consulta completa de REQ-10
    FUNC_INICIAR_SESION = 5
};

static const char *nombreFuncion(int f)
{
    switch (f)
    {
    case FUNC_CONSULTAR: return "CONSULTAR_COMEDORES_ASIGNADOS";
    case FUNC_INICIAR_SESION: return "INICIAR_SESION";
    }
    return "";
}

static const char *nombreEstadoSesion(EstadoInicioSesion e)
{
    switch (e) {
    case EstadoInicioSesion::SESION_INICIADA:          return "SESION_INICIADA";
    case EstadoInicioSesion::CREDENCIALES_NO_VALIDAS:  return "CREDENCIALES_NO_VALIDAS";
    case EstadoInicioSesion::PROBLEMA_DE_COMUNICACION: return "PROBLEMA_DE_COMUNICACION";
    }
    return "";
}

static const char *nombreRol(RolUsuario r)
{
    switch (r) {
    case RolUsuario::ESTUDIANTE_BENEFICIARIO: return "ESTUDIANTE_BENEFICIARIO";
    case RolUsuario::ADMINISTRADOR:           return "ADMINISTRADOR";
    }
    return "";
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

// Sobre comun: {"id":..,"fuente":"..","tipo":"json","datos":..}
// "datos" debe ser JSON valido (lo arma quien llama).
static string envolver(int funcion, const string &datosJson)
{
    return "{\"id\":" + to_string(funcion)
         + ",\"fuente\":\"" + nombreFuncion(funcion) + "\""
         + ",\"tipo\":\"json\""
         + ",\"datos\":" + datosJson + "}";
}

static char *copiar(const string &s)
{
    char *out = static_cast<char *>(malloc(s.size() + 1));
    if (!out) return nullptr;
    memcpy(out, s.c_str(), s.size() + 1);
    return out;
}

extern "C" {

// idEstudiante: id como texto. rutaScript: ruta ABSOLUTA de query-fetcher.php.
// Los fallos de la DB no dan NULL: llegan como estado PROBLEMA_DE_COMUNICACION.
// NULL solo si falta un argumento o falla la memoria. Liberar con liberarCadena().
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
        return copiar(envolver(FUNC_CONSULTAR, d));
    } catch (...) { return nullptr; }
}

// usuario y clave: texto plano tal como los escribió la persona.
// rutaScript: ruta ABSOLUTA de query-fetcher.php.
// Los fallos de la DB no dan NULL: llegan como estado PROBLEMA_DE_COMUNICACION.
// NULL solo si falta un argumento o falla la memoria. Liberar con liberarCadena().
API char *iniciarSesion(const char *usuario, const char *clave, const char *rutaScript)
{
    if (!usuario || !clave || !rutaScript) return nullptr;
    try {
        EjecutorPhp ejecutor;
        RepositorioCuentasPhp repositorio(ejecutor, rutaScript);
        ValidadorCredenciales validador;
        VerificacionIdentidad verificacion(validador, repositorio);

        ResultadoInicioSesion r =
            verificacion.verificarCredenciales(Credenciales{usuario, clave});

        string d = string("{\"estado\":\"") + nombreEstadoSesion(r.obtenerEstado()) + "\"";
        if (r.estaIniciada() && r.obtenerCuenta()) {
            const CuentaUsuario &c = *r.obtenerCuenta();
            d += ",\"cuenta\":{\"idUsuario\":" + str(c.obtenerIdUsuario())
               + ",\"rol\":\"" + nombreRol(c.obtenerRol()) + "\"}";
        }
        d += "}";
        return copiar(envolver(FUNC_INICIAR_SESION, d));
    } catch (...) { return nullptr; }
}

API void liberarCadena(char *s) { free(s); }

} // extern "C"