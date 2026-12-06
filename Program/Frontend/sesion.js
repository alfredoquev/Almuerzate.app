// Sesión e inicio de sesión (REQ-11). Se carga ANTES de asignaciones.js.
// Limitación: el id vive en localStorage y el navegador puede alterarlo.
// Mientras no exista una sesión verificada en el servidor, no es una identificación confiable.

const LOGIN_URL = 'login.php';

const Sesion = {
  CLAVE: 'almuerzate_usuario',
  _mem: null,

  guardar(usuario) {
    this._mem = usuario;
    try { localStorage.setItem(this.CLAVE, JSON.stringify(usuario)); } catch (_) { }
  },

  obtener() {
    if (this._mem) return this._mem;
    try {
      const raw = localStorage.getItem(this.CLAVE);
      if (raw) this._mem = JSON.parse(raw);
    } catch (_) { }
    return this._mem;
  },

  limpiar() {
    this._mem = null;
    try { localStorage.removeItem(this.CLAVE); } catch (_) { }
  },

};

function pintarUsuario() {
  document.getElementById('usuario-nombre').textContent = Sesion.obtener()?.usuario ?? 'Usuario';
}

// ─── Diálogo de inicio de sesión ─────────────────────────────────────
function abrirLogin() {
  document.getElementById('login-error').classList.add('hidden');
  document.getElementById('login-clave').value = '';
  document.getElementById('login-usuario').value = '';
  document.getElementById('login-overlay').classList.add('active');
  setTimeout(() => document.getElementById('login-usuario').focus(), 300);
}

function cerrarLogin() {
  document.getElementById('login-overlay').classList.remove('active');
  document.getElementById('login-clave').value = '';
}

function cerrarLoginFondo(event) {
  if (event.target === document.getElementById('login-overlay')) cerrarLogin();
}

function alternarClave() {
  const input = document.getElementById('login-clave');
  const ver = input.type === 'password';
  input.type = ver ? 'text' : 'password';
  document.getElementById('login-ver').textContent = ver ? 'Ocultar' : 'Ver';
}

function mostrarErrorLogin(texto) {
  const el = document.getElementById('login-error');
  el.textContent = texto;
  el.classList.remove('hidden');
}

async function enviarLogin(event) {
  event.preventDefault();
  const usuario = document.getElementById('login-usuario').value.trim();
  const clave = document.getElementById('login-clave').value;

  if (!usuario || !clave) {
    mostrarErrorLogin('Escribe tu usuario y tu contraseña.');
    return;
  }

  const boton = document.getElementById('login-enviar');
  boton.disabled = true;
  boton.textContent = 'Ingresando...';

  try {
    const res = await fetch(LOGIN_URL, {
      method: 'POST',
      credentials: 'same-origin',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ usuario, clave }),
    });

    if (res.status === 401) {
      mostrarErrorLogin('Usuario o contraseña incorrectos.');
      return;
    }

    const data = await res.json();
    const u = data.usuario;
    if (!res.ok || data.status !== 'success' || u?.idUsuario == null) {
      throw new Error('Respuesta inválida');
    }

    // Solo idUsuario; la contraseña nunca se almacena
    Sesion.guardar({ idUsuario: Number(u.idUsuario), usuario });

    cerrarLogin();
    pintarUsuario();
    reintentar(); // definido en asignaciones.js: vuelve a consultar con el nuevo usuario
  } catch (e) {
    console.error(e);
    mostrarErrorLogin('No se pudo conectar. Intenta nuevamente.');
  } finally {
    boton.disabled = false;
    boton.textContent = 'Ingresar';
  }
}

document.addEventListener('keydown', e => {
  if (e.key === 'Escape') cerrarLogin();
});
