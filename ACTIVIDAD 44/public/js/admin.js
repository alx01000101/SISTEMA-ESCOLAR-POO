'use strict';

const formUsuario = document.querySelector('#form-usuario');
const tbody = document.querySelector('#tabla-usuarios tbody');
const tablaEstado = document.querySelector('#tabla-estado');
const alerta = document.querySelector('#alerta');
const buscarInput = document.querySelector('#buscar');
const btnNuevo = document.querySelector('#btn-nuevo');
const btnGuardar = document.querySelector('#btn-guardar');
const btnCancelar = document.querySelector('#btn-cancelar');
const btnLogout = document.querySelector('#btn-logout');
const tituloFormulario = document.querySelector('#titulo-formulario');
const campoNombre = document.querySelector('#nombre');
const campoUsuario = document.querySelector('#usuario');
const campoContrasena = document.querySelector('#contrasena');
const campoRol = document.querySelector('#rol');

let usuarioActual = null;
let usuarios = [];
let modoEdicion = false;
let usuarioEditando = null;
let temporizadorAlerta = null;

const ETIQUETAS_ROL = {
  alumno: 'Alumno',
  maestro: 'Maestro',
  admin: 'Administrador'
};

function etiquetaRol(rol) {
  return ETIQUETAS_ROL[rol] || rol;
}

async function leerMensajeError(res) {
  try {
    const datos = await res.json();
    if (datos && datos.error) return datos.error;
  } catch (_) {
  }
  return `HTTP ${res.status}`;
}

function mostrarAlerta(mensaje, tipo = 'exito') {
  if (!alerta) return;

  alerta.textContent = mensaje;
  alerta.className = `alerta ${tipo}`;
  alerta.hidden = false;

  if (temporizadorAlerta) clearTimeout(temporizadorAlerta);
  temporizadorAlerta = setTimeout(() => {
    alerta.hidden = true;
  }, 4000);
}

function limpiarSesionLocal() {
  sessionStorage.removeItem('rol');
  sessionStorage.removeItem('usuario');
  sessionStorage.removeItem('nombre');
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

    if (data.rol !== 'admin') {
      window.location.href = '/index.html';
      return false;
    }

    usuarioActual = data.usuario;

    sessionStorage.setItem('rol', data.rol);
    sessionStorage.setItem('usuario', data.usuario);
    sessionStorage.setItem('nombre', data.nombre);

    const sesion = document.querySelector('#admin-usuario');
    if (sesion) sesion.textContent = `${data.nombre} (${data.rol})`;

    return true;
  } catch (err) {
    mostrarAlerta(`No se pudo verificar la sesión: ${err.message}`, 'error');
    return false;
  }
}

async function cargarUsuarios() {
  if (tablaEstado) tablaEstado.textContent = 'Cargando...';

  try {
    const res = await fetch('/api/usuarios');

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (res.status === 403) {
      window.location.href = '/index.html';
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    usuarios = await res.json();
    renderizarUsuarios();
    actualizarResumen();
  } catch (err) {
    if (tablaEstado) tablaEstado.textContent = `Error: ${err.message}`;
    mostrarAlerta(`No se pudieron cargar los usuarios: ${err.message}`, 'error');
  }
}

function renderizarUsuarios() {
  if (!tbody) return;

  const filtro = buscarInput ? buscarInput.value.trim().toLowerCase() : '';
  const filtrados = usuarios.filter((u) => {
    if (!filtro) return true;
    return [u.nombre, u.usuario, u.rol, etiquetaRol(u.rol)].some(
      (valor) => String(valor).toLowerCase().includes(filtro)
    );
  });

  tbody.innerHTML = '';

  if (filtrados.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.className = 'vacio';
    td.textContent = usuarios.length === 0
      ? 'Sin usuarios registrados'
      : 'No se encontraron usuarios';
    tr.appendChild(td);
    tbody.appendChild(tr);
  } else {
    filtrados.forEach((u) => tbody.appendChild(crearFilaUsuario(u)));
  }

  if (tablaEstado) {
    tablaEstado.textContent = filtro
      ? `${filtrados.length} de ${usuarios.length} usuario(s)`
      : `${usuarios.length} usuario(s)`;
  }
}

function crearFilaUsuario(u) {
  const tr = document.createElement('tr');
  tr.dataset.usuario = u.usuario;

  const tdNombre = document.createElement('td');
  tdNombre.textContent = u.nombre;

  const tdUsuario = document.createElement('td');
  tdUsuario.textContent = u.usuario;

  const tdRol = document.createElement('td');
  const selectRol = document.createElement('select');
  selectRol.className = 'rol-select';
  selectRol.dataset.usuario = u.usuario;
  selectRol.dataset.rolActual = u.rol;
  selectRol.setAttribute('aria-label', `Rol de ${u.usuario}`);

  Object.entries(ETIQUETAS_ROL).forEach(([valor, texto]) => {
    const opcion = document.createElement('option');
    opcion.value = valor;
    opcion.textContent = texto;
    opcion.selected = valor === u.rol;
    selectRol.appendChild(opcion);
  });

  const esUsuarioActual = u.usuario === usuarioActual;
  if (esUsuarioActual) {
    selectRol.disabled = true;
    selectRol.title = 'No puedes cambiar tu propio rol';
  } else {
    selectRol.addEventListener('change', () => {
      cambiarRol(u.usuario, selectRol.value, selectRol);
    });
  }

  tdRol.appendChild(selectRol);

  const tdAcciones = document.createElement('td');
  tdAcciones.className = 'admin-actions';

  const btnEditar = document.createElement('button');
  btnEditar.type = 'button';
  btnEditar.textContent = 'Editar';
  btnEditar.className = 'btn-editar';
  btnEditar.dataset.accion = 'editar';
  btnEditar.dataset.usuario = u.usuario;

  const btnEliminar = document.createElement('button');
  btnEliminar.type = 'button';
  btnEliminar.textContent = 'Eliminar';
  btnEliminar.className = 'btn-eliminar';
  btnEliminar.dataset.accion = 'eliminar';
  btnEliminar.dataset.usuario = u.usuario;

  if (esUsuarioActual) {
    btnEliminar.disabled = true;
    btnEliminar.title = 'No puedes eliminarte a ti mismo';
  }

  tdAcciones.appendChild(btnEditar);
  tdAcciones.appendChild(btnEliminar);

  tr.appendChild(tdNombre);
  tr.appendChild(tdUsuario);
  tr.appendChild(tdRol);
  tr.appendChild(tdAcciones);

  return tr;
}

function actualizarResumen() {
  const total = document.querySelector('#total-usuarios');
  const alumnos = document.querySelector('#total-alumnos');
  const maestros = document.querySelector('#total-maestros');
  const administradores = document.querySelector('#total-administradores');

  if (total) total.textContent = usuarios.length;
  if (alumnos) alumnos.textContent = usuarios.filter((u) => u.rol === 'alumno').length;
  if (maestros) maestros.textContent = usuarios.filter((u) => u.rol === 'maestro').length;
  if (administradores) administradores.textContent = usuarios.filter((u) => u.rol === 'admin').length;
}

function abrirFormularioNuevo() {
  if (!formUsuario) return;

  modoEdicion = false;
  usuarioEditando = null;

  formUsuario.reset();
  formUsuario.hidden = false;
  campoUsuario.readOnly = false;
  campoContrasena.required = true;
  campoContrasena.placeholder = 'Ingresa la contraseña';
  campoRol.disabled = false;
  tituloFormulario.textContent = 'Registrar usuario';
  btnGuardar.textContent = 'Guardar usuario';

  formUsuario.scrollIntoView({ behavior: 'smooth', block: 'start' });
  campoNombre.focus();
}

function abrirFormularioEdicion(usuario) {
  const encontrado = usuarios.find((u) => u.usuario === usuario);
  if (!encontrado || !formUsuario) return;

  modoEdicion = true;
  usuarioEditando = usuario;

  campoNombre.value = encontrado.nombre;
  campoUsuario.value = encontrado.usuario;
  campoUsuario.readOnly = true;
  campoContrasena.value = '';
  campoContrasena.required = false;
  campoContrasena.placeholder = 'Dejar en blanco para mantener la actual';
  campoRol.value = encontrado.rol;
  campoRol.disabled = encontrado.usuario === usuarioActual;

  tituloFormulario.textContent = 'Editar usuario';
  btnGuardar.textContent = 'Guardar cambios';
  formUsuario.hidden = false;

  formUsuario.scrollIntoView({ behavior: 'smooth', block: 'start' });
  campoNombre.focus();
}

function cerrarFormulario() {
  if (!formUsuario) return;

  modoEdicion = false;
  usuarioEditando = null;

  formUsuario.reset();
  formUsuario.hidden = true;
  campoUsuario.readOnly = false;
  campoContrasena.required = true;
  campoContrasena.placeholder = 'Ingresa la contraseña';
  campoRol.disabled = false;
  tituloFormulario.textContent = 'Registrar usuario';
  btnGuardar.textContent = 'Guardar usuario';
}

async function guardarUsuario(evento) {
  evento.preventDefault();

  const editando = modoEdicion;
  const datos = {
    nombre: campoNombre.value.trim(),
    usuario: campoUsuario.value.trim(),
    contrasena: campoContrasena.value,
    rol: campoRol.value
  };

  if (!datos.nombre || !datos.usuario || !datos.rol) {
    mostrarAlerta('Completa nombre, usuario y rol.', 'error');
    return;
  }

  if (!editando && !datos.contrasena) {
    mostrarAlerta('La contraseña es obligatoria para crear un usuario.', 'error');
    return;
  }

  const url = editando
    ? `/api/usuarios/${encodeURIComponent(usuarioEditando)}`
    : '/api/usuarios';
  const metodo = editando ? 'PUT' : 'POST';

  btnGuardar.disabled = true;

  try {
    const res = await fetch(url, {
      method: metodo,
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(datos)
    });

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    mostrarAlerta(editando ? 'Usuario actualizado.' : 'Usuario registrado.', 'exito');
    cerrarFormulario();
    await cargarUsuarios();
  } catch (err) {
    mostrarAlerta(`Error: ${err.message}`, 'error');
  } finally {
    btnGuardar.disabled = false;
  }
}

async function eliminarUsuario(usuario) {
  if (usuario === usuarioActual) {
    mostrarAlerta('No puedes eliminarte a ti mismo.', 'error');
    return;
  }

  if (!confirm(`¿Eliminar al usuario ${usuario}?`)) return;

  try {
    const res = await fetch(`/api/usuarios/${encodeURIComponent(usuario)}`, {
      method: 'DELETE'
    });

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    if (usuarioEditando === usuario) cerrarFormulario();

    mostrarAlerta(`Usuario ${usuario} eliminado.`, 'exito');
    await cargarUsuarios();
  } catch (err) {
    mostrarAlerta(`Error al eliminar: ${err.message}`, 'error');
  }
}

async function cambiarRol(usuario, nuevoRol, select) {
  const rolAnterior = select.dataset.rolActual;

  if (nuevoRol === rolAnterior) return;

  if (usuario === usuarioActual) {
    select.value = rolAnterior;
    mostrarAlerta('No puedes cambiar tu propio rol.', 'error');
    return;
  }

  if (!confirm(`¿Cambiar el rol de ${usuario} a ${etiquetaRol(nuevoRol)}?`)) {
    select.value = rolAnterior;
    return;
  }

  select.disabled = true;

  try {
    const res = await fetch(`/api/usuarios/${encodeURIComponent(usuario)}/rol`, {
      method: 'PUT',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ rol: nuevoRol })
    });

    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }

    if (!res.ok) throw new Error(await leerMensajeError(res));

    mostrarAlerta(`Rol de ${usuario} actualizado a ${etiquetaRol(nuevoRol)}.`, 'exito');
    await cargarUsuarios();
  } catch (err) {
    select.value = rolAnterior;
    select.disabled = false;
    mostrarAlerta(`Error al cambiar el rol: ${err.message}`, 'error');
  }
}

function iniciarEventos() {
  if (buscarInput) {
    buscarInput.addEventListener('input', renderizarUsuarios);
  }

  if (btnNuevo) {
    btnNuevo.addEventListener('click', abrirFormularioNuevo);
  }

  if (btnCancelar) {
    btnCancelar.addEventListener('click', cerrarFormulario);
  }

  if (formUsuario) {
    formUsuario.addEventListener('submit', guardarUsuario);
  }

  if (tbody) {
    tbody.addEventListener('click', (evento) => {
      const boton = evento.target.closest('button[data-accion]');
      if (!boton) return;

      const usuario = boton.dataset.usuario;
      const accion = boton.dataset.accion;

      if (accion === 'editar') abrirFormularioEdicion(usuario);
      if (accion === 'eliminar') eliminarUsuario(usuario);
    });
  }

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
}

async function iniciar() {
  const sesionValida = await verificarSesion();
  if (!sesionValida) return;

  iniciarEventos();
  await cargarUsuarios();
}

iniciar();
