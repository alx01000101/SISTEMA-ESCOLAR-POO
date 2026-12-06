'use strict';

console.log('app.js cargado correctamente');

class Persona {
#id;

constructor(nombre, edad) {
this.nombre = nombre;
this.edad = edad;
this.#id = Persona.#generarId();
}

static #contador = 0;
static #generarId() {
return ++Persona.#contador;
}

get id() {
return this.#id;
}

rol() {
return 'Persona';
}

mostrarInfo() {
return `${this.rol()}: ${this.nombre} (${this.edad} años)`;
}

toString() {
return this.mostrarInfo();
}
}

class Alumno extends Persona {
constructor(nombre, edad, matricula, correo) {
super(nombre, edad);
this.matricula = matricula;
this.correo = correo;
this.calificaciones = [];
}

rol() {
return 'Alumno';
}

agregarCalificacion(nota) {
if (typeof nota !== 'number' || nota < 0 || nota > 10) {
throw new Error('Calificación inválida');
}
this.calificaciones.push(nota);
}

get promedio() {
if (this.calificaciones.length === 0) return 0;
const suma = this.calificaciones.reduce((a, b) => a + b, 0);
return suma / this.calificaciones.length;
}

mostrarInfo() {
return `${super.mostrarInfo()} — Matrícula: ${this.matricula}`;
}
}

class Maestro extends Persona {
constructor(nombre, edad, empleadoId, materia) {
super(nombre, edad);
this.empleadoId = empleadoId;
this.materia = materia;
}

rol() {
return 'Maestro';
}

mostrarInfo() {
return `${super.mostrarInfo()} — Materia: ${this.materia}`;
}
}

class Administrador extends Persona {
constructor(nombre, edad, departamento) {
super(nombre, edad);
this.departamento = departamento;
}

rol() {
return 'Administrador';
}
}

const btnMensaje = document.querySelector('#btn-mensaje');
const resultado = document.querySelector('#resultado');
const formUsuario = document.querySelector('#form-usuario');
const apiResultado = document.querySelector('#api-resultado');

let modoEdicion = false;
let usuarioEditando = null;

if (btnMensaje) {
  btnMensaje.addEventListener('click', () => {
    mostrarResultado('¡Hola! Este mensaje vive solo en el navegador.', 'ok');
  });
}

function mostrarResultado(mensaje, tipo = 'ok') {
  if (!resultado) return;
  resultado.textContent = mensaje;
  resultado.classList.remove('ok', 'error');
  resultado.classList.add('visible', tipo);
}

async function leerMensajeError(res) {
  try {
    const datos = await res.json();
    if (datos && datos.error) return datos.error;
  } catch (_) {
  }
  return `HTTP ${res.status}`;
}

if (formUsuario) {
  formUsuario.addEventListener('submit', async (e) => {
    e.preventDefault();

    const datos = {
      nombre: document.querySelector('#nombre').value.trim(),
      usuario: document.querySelector('#usuario').value.trim(),
      contrasena: document.querySelector('#contrasena').value,
      rol: document.querySelector('#rol').value
    };

    if (!datos.nombre || !datos.usuario || !datos.rol) {
      mostrarResultado('Completa nombre, usuario y rol.', 'error');
      return;
    }

    if (!modoEdicion && !datos.contrasena) {
      mostrarResultado('La contraseña es obligatoria para crear un usuario.', 'error');
      return;
    }

    const url = modoEdicion
      ? `/api/usuarios/${encodeURIComponent(usuarioEditando)}`
      : '/api/usuarios';
    const method = modoEdicion ? 'PUT' : 'POST';

    try {
      const res = await fetch(url, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(datos)
      });

      if (!res.ok) throw new Error(await leerMensajeError(res));

      mostrarResultado(modoEdicion ? 'Usuario actualizado.' : 'Usuario registrado.', 'ok');

      salirModoEdicion();
      formUsuario.reset();
      await cargarUsuarios();
    } catch (err) {
      mostrarResultado(`Error: ${err.message}`, 'error');
      console.error(err);
    }
  });
}

const btnLimpiar = document.querySelector('#btn-limpiar');
if (btnLimpiar) {
  btnLimpiar.addEventListener('click', (e) => {
    e.preventDefault();
    formUsuario.reset();
    if (modoEdicion) salirModoEdicion();
    mostrarResultado('Formulario limpio.');
  });
}

const botonesApi = document.querySelectorAll('[data-endpoint]');

async function consultarAPI(endpoint, boton) {
  boton.disabled = true;
  apiResultado.textContent = 'Cargando...';
  apiResultado.classList.remove('error');

  try {
    const res = await fetch(endpoint);
    if (!res.ok) {
      throw new Error(`HTTP ${res.status}`);
    }
    const texto = await res.text();
    apiResultado.textContent = texto;
  } catch (err) {
    apiResultado.textContent = `Error: ${err.message}`;
    apiResultado.classList.add('error');
    console.error(err);
  } finally {
    boton.disabled = false;
  }
}

botonesApi.forEach((boton) => {
  boton.addEventListener('click', () => {
    consultarAPI(boton.dataset.endpoint, boton);
  });
});

// ===== Actividad 34: usuarios desde SQLite =====

const tbody = document.querySelector('#tabla-usuarios tbody');
const tablaEstado = document.querySelector('#tabla-estado');
const btnActualizar = document.querySelector('#btn-actualizar');

async function cargarUsuarios() {
  if (!tbody) return;

  const rolActual = sessionStorage.getItem('rol');
  if (rolActual && rolActual !== 'admin') return;

  if (tablaEstado) tablaEstado.textContent = 'Cargando...';
  if (btnActualizar) btnActualizar.disabled = true;

  try {
    const res = await fetch('/api/usuarios');
    if (res.status === 401) {
      limpiarSesionLocal();
      window.location.href = '/login.html';
      return;
    }
    if (res.status === 403) {
      if (tablaEstado) tablaEstado.textContent = 'Acceso denegado';
      return;
    }
    if (!res.ok) throw new Error(`HTTP ${res.status}`);

    const lista = await res.json();
    renderizarTabla(lista);
    actualizarResumen(lista);

    if (tablaEstado) tablaEstado.textContent = `${lista.length} usuario(s)`;
  } catch (err) {
    if (tablaEstado) tablaEstado.textContent = `Error: ${err.message}`;
    console.error(err);
  } finally {
    if (btnActualizar) btnActualizar.disabled = false;
  }
}

function renderizarTabla(lista) {
  if (!tbody) return;
  tbody.innerHTML = '';

  if (!lista || lista.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.className = 'vacio';
    td.textContent = 'Sin usuarios registrados';
    tr.appendChild(td);
    tbody.appendChild(tr);
    return;
  }

  lista.forEach((u) => {
    const tr = document.createElement('tr');
    tr.dataset.usuario = u.usuario;

    const tdUsuario = document.createElement('td');
    tdUsuario.textContent = u.usuario;

    const tdNombre = document.createElement('td');
    tdNombre.textContent = u.nombre;

    const tdRol = document.createElement('td');
    tdRol.textContent = u.rol;

    const tdAcciones = document.createElement('td');
    tdAcciones.className = 'acciones';

    const btnEditar = document.createElement('button');
    btnEditar.textContent = 'Editar';
    btnEditar.className = 'btn-editar';
    btnEditar.dataset.accion = 'editar';
    btnEditar.dataset.usuario = u.usuario;

    const btnEliminar = document.createElement('button');
    btnEliminar.textContent = 'Eliminar';
    btnEliminar.className = 'btn-eliminar';
    btnEliminar.dataset.accion = 'eliminar';
    btnEliminar.dataset.usuario = u.usuario;

    tdAcciones.appendChild(btnEditar);
    tdAcciones.appendChild(btnEliminar);

    tr.appendChild(tdUsuario);
    tr.appendChild(tdNombre);
    tr.appendChild(tdRol);
    tr.appendChild(tdAcciones);
    tbody.appendChild(tr);
  });
}

function editarUsuario(usuario) {
  if (!tbody) return;

  const fila = [...tbody.querySelectorAll('tr')].find(
    tr => tr.children[0]?.textContent === usuario
  );
  if (!fila) return;

  document.querySelector('#nombre').value = fila.children[1].textContent;
  document.querySelector('#usuario').value = usuario;
  document.querySelector('#rol').value = fila.children[2].textContent;

  const passInput = document.querySelector('#contrasena');
  if (passInput) {
    passInput.value = '';
    passInput.required = false;
    passInput.placeholder = 'Dejar en blanco para mantener la actual';
  }

  modoEdicion = true;
  usuarioEditando = usuario;

  const submitBtn = formUsuario?.querySelector('button[type="submit"]');
  if (submitBtn) submitBtn.textContent = 'Guardar cambios';

  const usuarioInput = document.querySelector('#usuario');
  if (usuarioInput) usuarioInput.readOnly = true;

  const titulo = document.querySelector('#titulo-formulario');
  if (titulo) titulo.textContent = 'Editar usuario';

  document.querySelector('#registro')?.scrollIntoView({ behavior: 'smooth' });
}

function salirModoEdicion() {
  modoEdicion = false;
  usuarioEditando = null;

  const usuarioInput = document.querySelector('#usuario');
  if (usuarioInput) usuarioInput.readOnly = false;

  const passInput = document.querySelector('#contrasena');
  if (passInput) {
    passInput.required = true;
    passInput.placeholder = 'Ingresa la contraseña';
  }

  const submitBtn = formUsuario?.querySelector('button[type="submit"]');
  if (submitBtn) submitBtn.textContent = 'Registrar';

  const titulo = document.querySelector('#titulo-formulario');
  if (titulo) titulo.textContent = 'Registrar usuario';
}

async function eliminarUsuario(usuario) {
  if (!confirm(`¿Eliminar al usuario ${usuario}?`)) return;

  try {
    const res = await fetch(`/api/usuarios/${encodeURIComponent(usuario)}`, {
      method: 'DELETE'
    });
    if (!res.ok) throw new Error(await leerMensajeError(res));

    if (usuarioEditando === usuario) {
      salirModoEdicion();
      formUsuario.reset();
    }

    await cargarUsuarios();
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al eliminar: ${err.message}`;
  }
}

if (tbody) {
  tbody.addEventListener('click', (e) => {
    const boton = e.target.closest('button[data-accion]');
    if (!boton) return;

    const usuario = boton.dataset.usuario;
    const accion = boton.dataset.accion;

    if (accion === 'editar') editarUsuario(usuario);
    if (accion === 'eliminar') eliminarUsuario(usuario);
  });
}

function actualizarResumen(lista) {
  const total = document.querySelector('#total-usuarios');
  const alumnos = document.querySelector('#total-alumnos');
  const maestros = document.querySelector('#total-maestros');
  const administradores = document.querySelector('#total-administradores');
  if (!total || !alumnos || !maestros || !administradores) return;

  total.textContent = lista.length;
  alumnos.textContent = lista.filter(u => u.rol === 'alumno').length;
  maestros.textContent = lista.filter(u => u.rol === 'maestro').length;
  administradores.textContent = lista.filter(u => u.rol === 'admin').length;
}

if (btnActualizar) {
  btnActualizar.addEventListener('click', cargarUsuarios);
}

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

  const denegado = document.querySelector('#acceso-denegado');
  if (denegado) denegado.hidden = (rol === 'admin');
}

const rolGuardado = sessionStorage.getItem('rol');
if (rolGuardado) aplicarPermisos(rolGuardado);

const formLogin = document.querySelector('#form-login');
if (formLogin) {
  formLogin.addEventListener('submit', async (e) => {
    e.preventDefault();

    const mensaje = document.querySelector('#login-mensaje');
    const boton = document.querySelector('#btn-login');
    const campoContrasena = document.querySelector('#contrasena');

    boton.disabled = true;
    mensaje.textContent = 'Verificando...';
    mensaje.className = 'mensaje';

    const datos = {
      usuario: document.querySelector('#usuario').value.trim(),
      contrasena: campoContrasena.value
    };

    try {
      const res = await fetch('/api/login', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(datos)
      });

      const respuesta = await res.json();

      if (!res.ok) {
        mensaje.textContent = respuesta.error || 'Credenciales inválidas';
        mensaje.className = 'mensaje error';
        campoContrasena.value = '';
        return;
      }

      sessionStorage.setItem('rol', respuesta.rol);
      sessionStorage.setItem('usuario', respuesta.usuario);
      sessionStorage.setItem('nombre', respuesta.nombre);

      mensaje.textContent = `Bienvenido, ${respuesta.nombre}`;
      mensaje.className = 'mensaje exito';

      setTimeout(() => {
        // Activity 40 adds the administrator panel; for now everyone returns home.
        window.location.href = '/';
      }, 800);
    } catch (err) {
      mensaje.textContent = 'No se pudo conectar con el servidor';
      mensaje.className = 'mensaje error';
    } finally {
      boton.disabled = false;
    }
  });
}

const sesionInfo = document.querySelector('#sesion-info');
if (sesionInfo) {
  fetch('/api/perfil')
    .then((res) => {
      if (res.status === 401) {
        limpiarSesionLocal();
        window.location.href = '/login.html';
        return null;
      }
      if (!res.ok) throw new Error(`HTTP ${res.status}`);
      return res.json();
    })
    .then((data) => {
      if (!data) return;

      sessionStorage.setItem('rol', data.rol);
      sessionStorage.setItem('usuario', data.usuario);
      sessionStorage.setItem('nombre', data.nombre);

      aplicarPermisos(data.rol);

      document.querySelector('#sesion-usuario').textContent = `${data.nombre} (${data.rol})`;
      sesionInfo.hidden = false;

      const enlaceLogin = document.querySelector('#enlace-login');
      if (enlaceLogin) enlaceLogin.hidden = true;

      if (data.rol === 'admin') cargarUsuarios();
    })
    .catch((err) => console.error(err));
}

const btnLogout = document.querySelector('#btn-logout');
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
