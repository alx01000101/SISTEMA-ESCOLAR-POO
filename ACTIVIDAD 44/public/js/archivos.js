'use strict';

const sesionInfo = document.querySelector('#sesion-info');
const formSubir = document.querySelector('#form-subir');
const inputArchivo = document.querySelector('#input-archivo');
const btnSubir = document.querySelector('#btn-subir');
const subirMensaje = document.querySelector('#subir-mensaje');
const tbody = document.querySelector('#tabla-archivos tbody');
const archivosEstado = document.querySelector('#archivos-estado');
const btnActualizar = document.querySelector('#btn-actualizar-archivos');
const btnLogout = document.querySelector('#btn-logout');

const MAX_ARCHIVO = 10 * 1024 * 1024;

let rolActual = null;

function limpiarSesionLocal() {
  sessionStorage.removeItem('rol');
  sessionStorage.removeItem('usuario');
  sessionStorage.removeItem('nombre');
}

function aplicarPermisos(rol) {
  document.querySelectorAll('[data-rol]').forEach((el) => {
    const permitidos = el.dataset.rol.split(',').map((r) => r.trim());
    el.hidden = !permitidos.includes(rol);
  });
}

async function leerMensajeError(res) {
  try {
    const datos = await res.json();
    if (datos && datos.error) return datos.error;
  } catch (_) {
  }
  return `HTTP ${res.status}`;
}

function mostrarMensaje(texto, tipo) {
  if (!subirMensaje) return;
  subirMensaje.textContent = texto;
  subirMensaje.className = tipo ? `mensaje ${tipo}` : 'mensaje';
  subirMensaje.hidden = false;
}

async function verificarSesion() {
  try {
    const res = await fetch('/api/perfil');

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return false;
    }

    if (!res.ok) throw new Error(`HTTP ${res.status}`);

    const data = await res.json();
    rolActual = data.rol;

    sessionStorage.setItem('rol', data.rol);
    sessionStorage.setItem('usuario', data.usuario);
    sessionStorage.setItem('nombre', data.nombre);

    if (sesionInfo) {
      document.querySelector('#sesion-usuario').textContent = `${data.nombre} (${data.rol})`;
      sesionInfo.hidden = false;
    }

    aplicarPermisos(data.rol);
    return true;
  } catch (err) {
    if (archivosEstado) archivosEstado.textContent = `Error: ${err.message}`;
    return false;
  }
}

function formatearTamano(bytes) {
  const total = Number(bytes) || 0;
  if (total < 1024) return `${total} B`;
  if (total < 1024 * 1024) return `${(total / 1024).toFixed(1)} KB`;
  return `${(total / (1024 * 1024)).toFixed(2)} MB`;
}

function renderizarArchivos(lista) {
  if (!tbody) return;

  tbody.innerHTML = '';

  if (!lista || lista.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.className = 'vacio';
    td.textContent = 'Sin archivos disponibles';
    tr.appendChild(td);
    tbody.appendChild(tr);
    return;
  }

  lista.forEach((archivo) => {
    const tr = document.createElement('tr');

    const tdNombre = document.createElement('td');
    tdNombre.textContent = archivo.nombre;

    const tdTamano = document.createElement('td');
    tdTamano.textContent = formatearTamano(archivo.tamano);

    const tdFecha = document.createElement('td');
    tdFecha.textContent = archivo.fecha;

    const tdAcciones = document.createElement('td');
    const enlace = document.createElement('a');
    enlace.href = `/archivo/${encodeURIComponent(archivo.id)}`;
    enlace.textContent = 'Descargar';
    enlace.setAttribute('download', archivo.nombre || '');
    tdAcciones.appendChild(enlace);

    tr.appendChild(tdNombre);
    tr.appendChild(tdTamano);
    tr.appendChild(tdFecha);
    tr.appendChild(tdAcciones);
    tbody.appendChild(tr);
  });
}

async function cargarArchivos() {
  if (!tbody) return;

  if (archivosEstado) archivosEstado.textContent = 'Cargando...';
  if (btnActualizar) btnActualizar.disabled = true;

  try {
    const res = await fetch('/api/archivos');

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    const lista = await res.json();
    renderizarArchivos(lista);

    if (archivosEstado) {
      archivosEstado.textContent = `${lista.length} archivo(s)`;
    }
  } catch (err) {
    if (archivosEstado) archivosEstado.textContent = `Error: ${err.message}`;
  } finally {
    if (btnActualizar) btnActualizar.disabled = false;
  }
}

async function subirArchivo(evento) {
  evento.preventDefault();

  const archivo = inputArchivo && inputArchivo.files ? inputArchivo.files[0] : null;

  if (!archivo) {
    mostrarMensaje('Selecciona un archivo antes de subir.', 'error');
    return;
  }

  if (archivo.size > MAX_ARCHIVO) {
    mostrarMensaje('El archivo supera el límite de 10 MB.', 'error');
    return;
  }

  const datos = new FormData();
  datos.append('archivo', archivo);

  if (btnSubir) {
    btnSubir.disabled = true;
    btnSubir.textContent = 'Subiendo...';
  }
  mostrarMensaje('Subiendo archivo...', '');

  try {
    const res = await fetch('/api/subir', {
      method: 'POST',
      body: datos
    });

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (res.status === 413) {
      mostrarMensaje('El archivo supera el límite de 10 MB.', 'error');
      return;
    }

    if (res.status === 415) {
      mostrarMensaje('El servidor esperaba un formulario multipart.', 'error');
      return;
    }

    if (res.status === 403) {
      mostrarMensaje('Tu rol no tiene permiso para subir archivos.', 'error');
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    mostrarMensaje('Archivo subido correctamente.', 'exito');
    if (inputArchivo) inputArchivo.value = '';
    await cargarArchivos();
  } catch (err) {
    mostrarMensaje(`Error al subir: ${err.message}`, 'error');
  } finally {
    if (btnSubir) {
      btnSubir.disabled = false;
      btnSubir.textContent = 'Subir archivo';
    }
  }
}

async function iniciar() {
  const sesionValida = await verificarSesion();
  if (!sesionValida) return;

  if (formSubir) formSubir.addEventListener('submit', subirArchivo);
  if (btnActualizar) btnActualizar.addEventListener('click', cargarArchivos);

  if (btnLogout) {
    btnLogout.addEventListener('click', async () => {
      btnLogout.disabled = true;
      try {
        await fetch('/api/logout', { method: 'POST' });
      } catch (err) {
        console.error(err);
      }
      limpiarSesionLocal();
      window.location.href = '/login.html';
    });
  }

  await cargarArchivos();
}

iniciar();
