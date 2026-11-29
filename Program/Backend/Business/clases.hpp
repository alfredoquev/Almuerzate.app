#pragma once

// Backend de REQ-10: consulta de comedores asignados.
// Capas (cada una solo conoce a la de abajo):
//   ConsultaAsignaciones -> RepositorioAsignaciones -> EjecutorScript
// Para agregar otra forma de conexión se implementa EjecutorScript o
// RepositorioAsignaciones; ConsultaAsignaciones no cambia.

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------
// Tipos del dominio (diagrama de clases de REQ-10)
// ---------------------------------------------------------------------
using IdEstudiante = std::string;

struct Fecha {
    int anio;
    int mes;
    int dia;
};

enum class DiaSemana { LUNES, MARTES, MIERCOLES, JUEVES, VIERNES };

enum class EstadoConsulta {
    DISPONIBLE,
    NO_ASIGNADOS_AUN,
    SIN_PERIODO_VIGENTE,
    PROBLEMA_DE_COMUNICACION
};

class PeriodoAsignacion {
public:
    PeriodoAsignacion(int idPeriodo, Fecha inicio, Fecha fin)
        : idPeriodo(idPeriodo), inicio(inicio), fin(fin) {}

    // Accesores no incluidos en el diagrama (pendiente agregarlos allí,
    // junto con el atributo idPeriodo)
    int getIdPeriodo() const { return idPeriodo; }
    const Fecha& getInicio() const { return inicio; }
    const Fecha& getFin() const { return fin; }

private:
    int idPeriodo;
    Fecha inicio;
    Fecha fin;
};

class ComedorAsignado {
public:
    ComedorAsignado(DiaSemana dia, std::string nombreComedor)
        : dia(dia), nombreComedor(std::move(nombreComedor)) {}

    // Accesores no incluidos en el diagrama (pendiente agregarlos allí)
    DiaSemana getDia() const { return dia; }
    const std::string& getNombreComedor() const { return nombreComedor; }

private:
    DiaSemana dia;
    std::string nombreComedor;
};

// ---------------------------------------------------------------------
// Conexión: ejecutar un script externo y leer lo que imprime
// ---------------------------------------------------------------------

// Punto de extensión de la conexión. Un ejecutor distinto (otro
// intérprete, otro mecanismo, uno falso para pruebas) se agrega aquí.
class EjecutorScript {
public:
    virtual ~EjecutorScript() = default;

    virtual std::string ejecutar(const std::string& rutaScript,
                                 const std::vector<std::string>& argumentos = {}) = 0;
};

// Ejecuta el script con "php" (ADR-0008, Propuesto).
// rutaScript debe ser ABSOLUTA: el directorio de trabajo del proceso que
// carga la librería no es fijo.
class EjecutorPhp : public EjecutorScript {
public:
    std::string ejecutar(const std::string& rutaScript,
                         const std::vector<std::string>& argumentos = {}) override {
        // Todo lo que entra al comando se valida aquí (inyección de comandos, ADR-0002)
        std::string cmd = "php \"" + validarRuta(rutaScript) + "\"";
        for (const auto& a : argumentos)
            cmd += " \"" + validarArgumento(a) + "\"";

        FILE* pipe = abrirProceso(cmd.c_str());
        if (!pipe)
            throw std::runtime_error("No se pudo ejecutar php");

        std::string salida;
        char buffer[4096];
        while (fgets(buffer, sizeof(buffer), pipe))
            salida += buffer;

        if (cerrarProceso(pipe) != 0)
            throw std::runtime_error("php terminó con error");
        return salida;
    }

private:
    // popen/pclose se llaman _popen/_pclose en Windows (MSVC)
    static FILE* abrirProceso(const char* cmd) {
#ifdef _WIN32
        return _popen(cmd, "r");
#else
        return popen(cmd, "r");
#endif
    }

    static int cerrarProceso(FILE* f) {
#ifdef _WIN32
        return _pclose(f);
#else
        return pclose(f);
#endif
    }

    // Ruta: se aceptan espacios y separadores; se rechaza lo que el shell interpreta
    static const std::string& validarRuta(const std::string& ruta) {
        if (ruta.empty() || ruta.find_first_of("\"%$`\r\n") != std::string::npos)
            throw std::runtime_error("ruta de script no permitida");
        return ruta;
    }

    // Argumento: lista blanca estricta (letras, dígitos, '-', '_', '.')
    static const std::string& validarArgumento(const std::string& arg) {
        if (arg.empty())
            throw std::runtime_error("argumento vacío");
        for (unsigned char c : arg) {
            bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.';
            if (!ok) throw std::runtime_error("argumento no permitido");
        }
        return arg;
    }
};

// ---------------------------------------------------------------------
// RepositorioAsignaciones <<interface>>
// ---------------------------------------------------------------------
class RepositorioAsignaciones {
public:
    virtual ~RepositorioAsignaciones() = default;

    // nullopt si no hay periodo vigente
    virtual std::optional<PeriodoAsignacion> buscarPeriodoVigente() = 0;

    // Vacío si el estudiante no tiene asignaciones. El diagrama dice "0 o 5".
    virtual std::vector<ComedorAsignado> buscarComedoresAsignados(
        const IdEstudiante& idEstudiante,
        const PeriodoAsignacion& periodo) = 0;

    virtual void guardarComedoresAsignados(
        const IdEstudiante& idEstudiante,
        const std::vector<ComedorAsignado>& comedores) = 0;
};

// ---------------------------------------------------------------------
// Lector de JSON mínimo, solo para la respuesta de PHP.
// Soporta objetos, arreglos, cadenas (con \uXXXX), números, true/false/null.
// Cualquier texto mal formado lanza std::runtime_error.
// ---------------------------------------------------------------------
struct ValorJson {
    enum class Tipo { NULO, BOOL, NUMERO, TEXTO, ARREGLO, OBJETO };

    Tipo tipo = Tipo::NULO;
    bool bool_ = false;
    double numero = 0;
    std::string texto_;
    std::vector<ValorJson> elementos;     // ARREGLO
    std::vector<std::string> claves;      // OBJETO (claves[i] <-> elementos[i])

    // nullptr si no es objeto o no existe la clave
    const ValorJson* buscar(const std::string& clave) const {
        if (tipo != Tipo::OBJETO) return nullptr;
        for (size_t i = 0; i < claves.size(); ++i)
            if (claves[i] == clave) return &elementos[i];
        return nullptr;
    }

    const ValorJson& at(const std::string& clave) const {
        const ValorJson* v = buscar(clave);
        if (!v) throw std::runtime_error("falta el campo: " + clave);
        return *v;
    }

    const std::string& texto() const {
        if (tipo != Tipo::TEXTO) throw std::runtime_error("se esperaba un texto");
        return texto_;
    }

    // Acepta número o texto numérico (PDO puede entregar enteros como texto)
    int entero() const {
        double d;
        if (tipo == Tipo::NUMERO) {
            d = numero;
        } else if (tipo == Tipo::TEXTO) {
            char* fin = nullptr;
            d = std::strtod(texto_.c_str(), &fin);
            if (texto_.empty() || *fin != '\0')
                throw std::runtime_error("se esperaba un entero");
        } else {
            throw std::runtime_error("se esperaba un entero");
        }
        int r = static_cast<int>(d);
        if (static_cast<double>(r) != d)
            throw std::runtime_error("se esperaba un entero");
        return r;
    }
};

class LectorJson {
public:
    static ValorJson leer(const std::string& texto) {
        LectorJson l(texto);
        ValorJson v = l.valor(0);
        l.saltarEspacios();
        if (l.i != texto.size())
            throw std::runtime_error("JSON: texto sobrante");
        return v;
    }

private:
    const std::string& t;
    size_t i = 0;

    explicit LectorJson(const std::string& texto) : t(texto) {}

    [[noreturn]] static void error(const char* m) {
        throw std::runtime_error(std::string("JSON inválido: ") + m);
    }

    void saltarEspacios() {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' ||
                                t[i] == '\n' || t[i] == '\r'))
            ++i;
    }

    char actual() {
        if (i >= t.size()) error("fin inesperado");
        return t[i];
    }

    void esperar(char c) {
        if (actual() != c) error("carácter inesperado");
        ++i;
    }

    void literal(const char* palabra) {
        for (const char* p = palabra; *p; ++p) esperar(*p);
    }

    ValorJson valor(int profundidad) {
        if (profundidad > 32) error("anidamiento excesivo");
        saltarEspacios();
        ValorJson v;
        char c = actual();
        if (c == '{')      objeto(v, profundidad);
        else if (c == '[') arreglo(v, profundidad);
        else if (c == '"') { v.tipo = ValorJson::Tipo::TEXTO; v.texto_ = cadena(); }
        else if (c == 't') { literal("true");  v.tipo = ValorJson::Tipo::BOOL; v.bool_ = true; }
        else if (c == 'f') { literal("false"); v.tipo = ValorJson::Tipo::BOOL; }
        else if (c == 'n') { literal("null"); }
        else               numero(v);
        return v;
    }

    void objeto(ValorJson& v, int profundidad) {
        v.tipo = ValorJson::Tipo::OBJETO;
        esperar('{');
        saltarEspacios();
        if (actual() == '}') { ++i; return; }
        while (true) {
            saltarEspacios();
            std::string clave = cadena();
            saltarEspacios();
            esperar(':');
            v.claves.push_back(std::move(clave));
            v.elementos.push_back(valor(profundidad + 1));
            saltarEspacios();
            if (actual() == ',') { ++i; continue; }
            esperar('}');
            return;
        }
    }

    void arreglo(ValorJson& v, int profundidad) {
        v.tipo = ValorJson::Tipo::ARREGLO;
        esperar('[');
        saltarEspacios();
        if (actual() == ']') { ++i; return; }
        while (true) {
            v.elementos.push_back(valor(profundidad + 1));
            saltarEspacios();
            if (actual() == ',') { ++i; continue; }
            esperar(']');
            return;
        }
    }

    void numero(ValorJson& v) {
        size_t ini = i;
        while (i < t.size() && std::string("+-0123456789.eE").find(t[i]) != std::string::npos)
            ++i;
        if (ini == i) error("valor no reconocido");
        std::string s = t.substr(ini, i - ini);
        char* fin = nullptr;
        v.numero = std::strtod(s.c_str(), &fin);
        if (*fin != '\0') error("número mal formado");
        v.tipo = ValorJson::Tipo::NUMERO;
    }

    unsigned hex4() {
        if (i + 4 > t.size()) error("escape \\u incompleto");
        unsigned r = 0;
        for (int k = 0; k < 4; ++k) {
            char c = t[i++];
            r <<= 4;
            if (c >= '0' && c <= '9')      r |= c - '0';
            else if (c >= 'a' && c <= 'f') r |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') r |= c - 'A' + 10;
            else error("dígito hexadecimal inválido");
        }
        return r;
    }

    static void utf8(std::string& o, unsigned cp) {
        if (cp < 0x80) {
            o += static_cast<char>(cp);
        } else if (cp < 0x800) {
            o += static_cast<char>(0xC0 | (cp >> 6));
            o += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            o += static_cast<char>(0xE0 | (cp >> 12));
            o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            o += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            o += static_cast<char>(0xF0 | (cp >> 18));
            o += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            o += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    std::string cadena() {
        esperar('"');
        std::string o;
        while (true) {
            char c = actual();
            ++i;
            if (c == '"') return o;
            if (c != '\\') { o += c; continue; }
            char e = actual();
            ++i;
            switch (e) {
            case '"':  o += '"';  break;
            case '\\': o += '\\'; break;
            case '/':  o += '/';  break;
            case 'b':  o += '\b'; break;
            case 'f':  o += '\f'; break;
            case 'n':  o += '\n'; break;
            case 'r':  o += '\r'; break;
            case 't':  o += '\t'; break;
            case 'u': {
                unsigned cp = hex4();
                if (cp >= 0xD800 && cp <= 0xDBFF) {           // par sustituto
                    if (i + 2 > t.size() || t[i] != '\\' || t[i + 1] != 'u')
                        error("par sustituto incompleto");
                    i += 2;
                    unsigned lo = hex4();
                    if (lo < 0xDC00 || lo > 0xDFFF) error("par sustituto inválido");
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                utf8(o, cp);
                break;
            }
            default: error("escape desconocido");
            }
        }
    }
};

// Implementación que obtiene los datos de un script mediante un EjecutorScript.
//
// Convención con query-fetcher.php: el primer argumento es la función de la DB.
//   php query-fetcher.php buscar_periodo_vigente
//   php query-fetcher.php buscar_comedores_asignados <id_estudiante> <id_periodo>
// PHP responde:
//   {"status":"success","queryResult":[...]}  o  {"status":"error","message":"..."}
class RepositorioAsignacionesPhp : public RepositorioAsignaciones {
public:
    RepositorioAsignacionesPhp(EjecutorScript& ejecutor, std::string rutaScript)
        : ejecutor(ejecutor), rutaScript(std::move(rutaScript)) {}

    std::optional<PeriodoAsignacion> buscarPeriodoVigente() override {
        ValorJson filas = consultar({"buscar_periodo_vigente"});
        if (filas.elementos.empty())
            return std::nullopt;                         // sin periodo vigente

        const ValorJson& f = filas.elementos.front();
        return PeriodoAsignacion(f.at("id_periodo").entero(),
                                 leerFecha(f.at("inicio")),
                                 leerFecha(f.at("fin")));
    }

    std::vector<ComedorAsignado> buscarComedoresAsignados(
            const IdEstudiante& idEstudiante,
            const PeriodoAsignacion& periodo) override {
        ValorJson filas = consultar({"buscar_comedores_asignados",
                                     idEstudiante,
                                     std::to_string(periodo.getIdPeriodo())});

        std::vector<ComedorAsignado> comedores;
        for (const ValorJson& f : filas.elementos)
            comedores.emplace_back(leerDia(f.at("dia").texto()),
                                   f.at("nombre_comedor").texto());
        return comedores;                                // vacío = sin asignaciones
    }

    // Guardar es responsabilidad de Cálculo de Asignaciones (REQ-01),
    // no de REQ-10: este repositorio es de solo lectura.
    void guardarComedoresAsignados(
            const IdEstudiante&, const std::vector<ComedorAsignado>&) override {
        throw std::runtime_error("repositorio de solo lectura");
    }

private:
    EjecutorScript& ejecutor;
    std::string rutaScript;

    // Ejecuta el script y devuelve queryResult (un arreglo); cualquier fallo lanza excepción
    ValorJson consultar(const std::vector<std::string>& args) {
        ValorJson resp = LectorJson::leer(ejecutor.ejecutar(rutaScript, args));
        if (resp.at("status").texto() != "success") {
            const ValorJson* m = resp.buscar("message");
            throw std::runtime_error(m && m->tipo == ValorJson::Tipo::TEXTO
                                         ? m->texto_ : "error de la base de datos");
        }
        ValorJson resultado = resp.at("queryResult");
        if (resultado.tipo != ValorJson::Tipo::ARREGLO)
            throw std::runtime_error("queryResult no es un arreglo");
        return resultado;
    }

    // "AAAA-MM-DD"
    static Fecha leerFecha(const ValorJson& j) {
        Fecha f{};
        if (std::sscanf(j.texto().c_str(), "%d-%d-%d",
                        &f.anio, &f.mes, &f.dia) != 3)
            throw std::runtime_error("fecha con formato inválido");
        return f;
    }

    // Asume que el enum dia_semana de la DB usa los nombres en español
    // sin tilde; la comparación ignora mayúsculas.
    static DiaSemana leerDia(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return std::toupper(c); });
        if (s == "LUNES")     return DiaSemana::LUNES;
        if (s == "MARTES")    return DiaSemana::MARTES;
        if (s == "MIERCOLES") return DiaSemana::MIERCOLES;
        if (s == "JUEVES")    return DiaSemana::JUEVES;
        if (s == "VIERNES")   return DiaSemana::VIERNES;
        throw std::runtime_error("día de la semana desconocido");
    }
};

// ---------------------------------------------------------------------
// ResultadoConsulta
// ---------------------------------------------------------------------
class ResultadoConsulta {
public:
    explicit ResultadoConsulta(EstadoConsulta estado,
                               std::vector<ComedorAsignado> comedoresAsignados = {})
        : estado(estado), comedoresAsignados(std::move(comedoresAsignados)) {}

    bool estaDisponible() const { return estado == EstadoConsulta::DISPONIBLE; }
    EstadoConsulta obtenerEstado() const { return estado; }
    const std::vector<ComedorAsignado>& obtenerComedoresAsignados() const {
        return comedoresAsignados;
    }

private:
    EstadoConsulta estado;
    std::vector<ComedorAsignado> comedoresAsignados;
};

// ---------------------------------------------------------------------
// ConsultaAsignaciones: decide el estado que ve el estudiante (ADR-0006, Propuesto)
// ---------------------------------------------------------------------
class ConsultaAsignaciones {
public:
    explicit ConsultaAsignaciones(RepositorioAsignaciones& repositorio)
        : repositorio(repositorio) {}

    ResultadoConsulta consultarComedoresAsignados(const IdEstudiante& idEstudiante) {
        try {
            // Si no hay periodo ni asignaciones, REQ-10 no dice cuál prevalece:
            // se evalúa primero el periodo (brecha documentada en el diseño).
            std::optional<PeriodoAsignacion> periodo = repositorio.buscarPeriodoVigente();
            if (!periodo)
                return ResultadoConsulta(EstadoConsulta::SIN_PERIODO_VIGENTE);

            std::vector<ComedorAsignado> comedores =
                repositorio.buscarComedoresAsignados(idEstudiante, *periodo);
            if (comedores.empty())
                return ResultadoConsulta(EstadoConsulta::NO_ASIGNADOS_AUN);

            return ResultadoConsulta(EstadoConsulta::DISPONIBLE, std::move(comedores));
        } catch (const std::exception&) {
            return ResultadoConsulta(EstadoConsulta::PROBLEMA_DE_COMUNICACION);
        }
    }

private:
    RepositorioAsignaciones& repositorio;
};