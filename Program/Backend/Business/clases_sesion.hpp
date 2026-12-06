#pragma once

// Backend de REQ-11: inicio de sesión.
// Capas (cada una solo conoce a la de abajo):
//   VerificacionIdentidad -> RepositorioCuentas -> EjecutorScript
// El front solo guarda idUsuario; el rol lo usa el servidor.
// Para agregar otra forma de conexión se implementa EjecutorScript o
// RepositorioCuentas; VerificacionIdentidad no cambia.

#include "clases.hpp"   // EjecutorScript, LectorJson, ValorJson

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------
// Tipos del dominio (diagrama de clases de REQ-11)
// ---------------------------------------------------------------------
using IdUsuario = std::string;   // mismo criterio que IdEstudiante

struct Credenciales {
    std::string usuario;   // username en la DB
    std::string clave;
};

enum class RolUsuario { ESTUDIANTE_BENEFICIARIO, ADMINISTRADOR };

enum class EstadoInicioSesion {
    SESION_INICIADA,
    CREDENCIALES_NO_VALIDAS,
    PROBLEMA_DE_COMUNICACION
};

class CuentaUsuario {
public:
    CuentaUsuario(IdUsuario idUsuario, RolUsuario rol)
        : idUsuario(std::move(idUsuario)), rol(rol) {}

    const IdUsuario& obtenerIdUsuario() const { return idUsuario; }
    RolUsuario obtenerRol() const { return rol; }

private:
    IdUsuario idUsuario;
    RolUsuario rol;
};

// ---------------------------------------------------------------------
// ValidadorCredenciales: solo valida la forma de la entrada, no la identidad
// ---------------------------------------------------------------------
class ValidadorCredenciales {
public:
    bool esValidaEntrada(const Credenciales& c) const {
        return !c.usuario.empty() && !c.clave.empty() &&
               c.usuario.size() <= 100 && c.clave.size() <= 200;
    }
};

// ---------------------------------------------------------------------
// ResultadoInicioSesion
// ---------------------------------------------------------------------
class ResultadoInicioSesion {
public:
    // La cuenta solo se conserva cuando la sesión se inició
    explicit ResultadoInicioSesion(EstadoInicioSesion estado,
                                   std::optional<CuentaUsuario> cuenta = std::nullopt)
        : estado(estado),
          cuenta(estado == EstadoInicioSesion::SESION_INICIADA ? std::move(cuenta)
                                                               : std::nullopt) {}

    bool estaIniciada() const { return estado == EstadoInicioSesion::SESION_INICIADA; }
    EstadoInicioSesion obtenerEstado() const { return estado; }
    const std::optional<CuentaUsuario>& obtenerCuenta() const { return cuenta; }

private:
    EstadoInicioSesion estado;
    std::optional<CuentaUsuario> cuenta;   // 0..1
};

// ---------------------------------------------------------------------
// RepositorioCuentas <<interface>>
// ---------------------------------------------------------------------
class RepositorioCuentas {
public:
    virtual ~RepositorioCuentas() = default;

    // nullopt si las credenciales no corresponden a ninguna cuenta.
    // Lanza excepción si falla el acceso a los datos.
    virtual std::optional<CuentaUsuario> buscarPorCredenciales(
        const Credenciales& credenciales) = 0;
};

// ---------------------------------------------------------------------
// RepositorioCuentasPhp: obtiene la cuenta de un script mediante un EjecutorScript
//
// Convención con query-fetcher.php:
//   php query-fetcher.php iniciar_sesion <usuario_hex> <clave_hex>
// PHP responde:
//   {"status":"success","queryResult":[{"id_usuario":1,"es_administrador":false}]}
//   queryResult vacío = credenciales no válidas
//   {"status":"error","message":"..."} = fallo de acceso a los datos
// ---------------------------------------------------------------------
class RepositorioCuentasPhp : public RepositorioCuentas {
public:
    RepositorioCuentasPhp(EjecutorScript& ejecutor, std::string rutaScript)
        : ejecutor(ejecutor), rutaScript(std::move(rutaScript)) {}

    std::optional<CuentaUsuario> buscarPorCredenciales(
            const Credenciales& credenciales) override {
        ValorJson filas = consultar({"iniciar_sesion",
                                     aHex(credenciales.usuario),
                                     aHex(credenciales.clave)});
        if (filas.elementos.empty())
            return std::nullopt;                         // credenciales no válidas

        const ValorJson& f = filas.elementos.front();
        return CuentaUsuario(std::to_string(f.at("id_usuario").entero()),
                             leerRol(f.at("es_administrador")));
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

    // EjecutorPhp solo acepta letras, dígitos, '-', '_' y '.' como argumento.
    // Codificar en hexadecimal permite enviar cualquier carácter sin abrir
    // la puerta a la inyección de comandos.
    static std::string aHex(const std::string& s) {
        static const char* d = "0123456789abcdef";
        std::string o;
        o.reserve(s.size() * 2);
        for (unsigned char c : s) {
            o += d[c >> 4];
            o += d[c & 0x0F];
        }
        return o;
    }

    // es_administrador: PDO puede entregar true/false o "t"/"f"
    static RolUsuario leerRol(const ValorJson& j) {
        bool admin;
        if (j.tipo == ValorJson::Tipo::BOOL) {
            admin = j.bool_;
        } else if (j.tipo == ValorJson::Tipo::TEXTO) {
            const std::string& t = j.texto();
            if (t == "t" || t == "true" || t == "1")       admin = true;
            else if (t == "f" || t == "false" || t == "0") admin = false;
            else throw std::runtime_error("es_administrador inválido");
        } else {
            throw std::runtime_error("es_administrador inválido");
        }
        return admin ? RolUsuario::ADMINISTRADOR : RolUsuario::ESTUDIANTE_BENEFICIARIO;
    }
};

// ---------------------------------------------------------------------
// VerificacionIdentidad: decide el estado del intento de inicio de sesión
// ---------------------------------------------------------------------
class VerificacionIdentidad {
public:
    VerificacionIdentidad(const ValidadorCredenciales& validador,
                          RepositorioCuentas& repositorio)
        : validador(validador), repositorio(repositorio) {}

    ResultadoInicioSesion verificarCredenciales(const Credenciales& credenciales) {
        if (!validador.esValidaEntrada(credenciales))
            return ResultadoInicioSesion(EstadoInicioSesion::CREDENCIALES_NO_VALIDAS);

        try {
            std::optional<CuentaUsuario> cuenta =
                repositorio.buscarPorCredenciales(credenciales);
            if (!cuenta)
                return ResultadoInicioSesion(EstadoInicioSesion::CREDENCIALES_NO_VALIDAS);

            return ResultadoInicioSesion(EstadoInicioSesion::SESION_INICIADA,
                                         std::move(cuenta));
        } catch (const std::exception&) {
            return ResultadoInicioSesion(EstadoInicioSesion::PROBLEMA_DE_COMUNICACION);
        }
    }

private:
    ValidadorCredenciales validador;
    RepositorioCuentas& repositorio;
};
