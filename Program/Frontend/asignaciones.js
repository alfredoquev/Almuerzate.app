// PresentacionAsignaciones (REQ-10)
// Solo muestra lo que decide el backend (ConsultaAsignaciones). No deduce estados.
// Contrato esperado de consulta_comedores.php:
//   { estado: 'DISPONIBLE' | 'NO_ASIGNADOS_AUN' | 'SIN_PERIODO_VIGENTE' | 'PROBLEMA_DE_COMUNICACION',
//     comedoresAsignados: [ { dia: 'Lunes', nombreComedor: '...' }, ... ] }

const API_URL = 'consulta_comedores.php';
const CATALOGO_URL = 'consulta_catalogo.php';
const DIAS = ['Lunes', 'Martes', 'Miércoles', 'Jueves', 'Viernes'];

// ─── EstadoConsulta y CatalogoMensajes ───────────────────────────────
const EstadoConsulta = Object.freeze({
  DISPONIBLE: 'DISPONIBLE',
  NO_ASIGNADOS_AUN: 'NO_ASIGNADOS_AUN',
  SIN_PERIODO_VIGENTE: 'SIN_PERIODO_VIGENTE',
  PROBLEMA_DE_COMUNICACION: 'PROBLEMA_DE_COMUNICACION',
});

const CatalogoMensajes = {
  mensajePara(estado) {
    switch (estado) {
      case EstadoConsulta.DISPONIBLE:
        return 'Estos son tus comedores asignados.';
      case EstadoConsulta.NO_ASIGNADOS_AUN:
        return 'Aún no tienes comedores asignados.';
      case EstadoConsulta.SIN_PERIODO_VIGENTE:
        return 'No hay un periodo de asignación vigente.';
      case EstadoConsulta.PROBLEMA_DE_COMUNICACION:
        return 'Hubo un problema de comunicación. Intenta nuevamente.';
    }
    return '';
  },
};

let catalogo = new Map();   // id -> { nombre, capacidadMaxima }

async function cargarCatalogo() {
  try {
    const res = await fetch(CATALOGO_URL, { credentials: 'same-origin' }); // tu URL original
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const d = await res.json();
    catalogo = new Map(d.comedores.map(c => [c.id, c]));
  } catch (e) {
    console.error(e);
  }
}

function datosDeComedor(nombre) {
  for (const c of catalogo.values()) if (c.nombre === nombre) return c;
  return null;
}

// ─── Lectura del contrato (no decide estados, solo valida la forma) ──
function leerResultado(data) {
  const problema = { estado: EstadoConsulta.PROBLEMA_DE_COMUNICACION, comedoresAsignados: [] };
  if (!data || !Object.values(EstadoConsulta).includes(data.estado)) {
    console.error('Respuesta sin estado válido', data);
    return problema;
  }

  if (data.estado !== EstadoConsulta.DISPONIBLE) {
    return { estado: data.estado, comedoresAsignados: [] };
  }

  // El backend envía "Miercoles" sin tilde; se normaliza para mostrarlo y compararlo con DIAS
  const lista = Array.isArray(data.comedoresAsignados)
    ? data.comedoresAsignados.map(c => c && {
      ...c,
      dia: c.dia === 'Miercoles' ? 'Miércoles' : c.dia,
    })
    : null;

  const valida = Array.isArray(lista) && lista.length > 0 &&
    lista.every(c => c && DIAS.includes(c.dia) && typeof c.nombreComedor === 'string');
  if (!valida) {
    console.error('Respuesta con forma inválida', data);
    return problema;
  }

  // Nota: no se exige 5 elementos; qué hacer con asignaciones parciales sigue abierto en REQ-10.
  return { estado: data.estado, comedoresAsignados: lista };
}

async function consultarComedoresAsignados(idEstudiante) {
  try {
    const res = await fetch(`${API_URL}?usuario=${encodeURIComponent(idEstudiante)}`, {
      credentials: 'same-origin',
    });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    return leerResultado(await res.json());
  } catch (e) {
    console.error(e);
    return leerResultado(null);
  }
}

// ─── Vistas ──────────────────────────────────────────────────────────
const VISTAS = ['view-skeleton', 'view-error', 'view-aviso', 'view-schedule'];

function verVista(id) {
  VISTAS.forEach(v => document.getElementById(v).classList.toggle('hidden', v !== id));
}

function setMensaje(estado) {
  document.getElementById('estado-msg').textContent =
    estado ? CatalogoMensajes.mensajePara(estado) : '';
}

function el(tag, clase, texto) {
  const nodo = document.createElement(tag);
  if (clase) nodo.className = clase;
  if (texto != null) nodo.textContent = texto; // textContent: sin inyección de HTML
  return nodo;
}

function renderHorario(comedoresAsignados) {
  const diaHoy = DIAS[new Date().getDay() - 1] ?? null;
  const contenedor = document.getElementById('weekly-schedule');
  contenedor.replaceChildren();

  comedoresAsignados.forEach(({ dia, nombreComedor }) => {
    const hoy = dia === diaHoy;
    const fila = el('div', 'day-row' + (hoy ? ' today' : ''));

    // clic: abre el modal con los datos guardados del catálogo
    const abrir = () => {
      const extra = datosDeComedor(nombreComedor);   // se busca al hacer clic, no al pintar
      abrirDetalleComedor({
        dia,
        nombreComedor,
        id: extra?.id,
        capacidad: extra?.capacidadMaxima,
      });
    };
    fila.tabIndex = 0;
    fila.setAttribute('role', 'button');
    fila.addEventListener('click', abrir);
    fila.addEventListener('keydown', e => {
      if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); abrir(); }
    });

    const izq = el('div', 'day-left');
    izq.append(el('span', 'day-dot' + (hoy ? ' today' : '')),
      el('span', 'day-name' + (hoy ? ' today' : ''), dia));
    if (hoy) izq.append(el('span', 'today-badge', 'Hoy'));

    const der = el('div', 'day-right');
    der.append(el('span', 'day-comedor' + (hoy ? ' today' : ''), nombreComedor));

    fila.append(izq, der);
    contenedor.append(fila);
  });
}

// ─── Detalle de comedor (modal) ──────────────────────────────────────
function abrirDetalleComedor({ dia, nombreComedor, id, capacidad }) {
  document.getElementById('modal-comedor-dia').textContent = dia;
  document.getElementById('modal-comedor-nombre').textContent = nombreComedor;

  // Solo se muestran los datos que el backend entrega
  const idEl = document.getElementById('modal-comedor-id');
  idEl.textContent = id != null ? 'ID: ' + id : '';
  idEl.classList.toggle('hidden', id == null);

  const capEl = document.getElementById('modal-comedor-capacidad');
  capEl.textContent = capacidad != null ? capacidad + ' personas' : '';
  capEl.parentElement.classList.toggle('hidden', capacidad == null);

  document.getElementById('modal-detalle-overlay').classList.add('active');
}

function cerrarDetalleDirecto() {
  document.getElementById('modal-detalle-overlay').classList.remove('active');
}

function cerrarDetalleComedor(e) {          // clic en el fondo
  if (e.target.id === 'modal-detalle-overlay') cerrarDetalleDirecto();
}

document.addEventListener('keydown', e => {
  if (e.key === 'Escape') cerrarDetalleDirecto();
});

// ─── PresentacionAsignaciones ────────────────────────────────────────
function pintarResultado({ estado, comedoresAsignados }) {
  setMensaje(estado);
  switch (estado) {
    case EstadoConsulta.DISPONIBLE:
      renderHorario(comedoresAsignados);
      verVista('view-schedule');
      break;
    case EstadoConsulta.PROBLEMA_DE_COMUNICACION:
      verVista('view-error'); // único estado con reintento
      break;
    default: // NO_ASIGNADOS_AUN, SIN_PERIODO_VIGENTE
      document.getElementById('aviso-texto').textContent = CatalogoMensajes.mensajePara(estado);
      verVista('view-aviso');
  }
}

async function mostrar(idEstudiante) {
  verVista('view-skeleton');
  setMensaje(null);
  pintarResultado(await consultarComedoresAsignados(idEstudiante));
}

function reintentar() {
  const u = Sesion.obtener();
  if (u?.idUsuario != null) mostrar(u.idUsuario); else abrirLogin();
}

// ─── Init ────────────────────────────────────────────────────────────
pintarUsuario();
cargarCatalogo();   // en paralelo, no bloquea
reintentar();