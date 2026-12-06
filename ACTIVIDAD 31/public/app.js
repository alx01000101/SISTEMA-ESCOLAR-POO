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
const btnPromedio = document.querySelector('#btn-promedio');
const resultado = document.querySelector('#resultado');
const formAlumno = document.querySelector('#form-alumno');
const apiResultado = document.querySelector('#api-resultado');

let modoEdicion = false;
let matriculaEditando = null;

if (btnMensaje) {
  btnMensaje.addEventListener('click', () => {
    resultado.textContent = '¡Hola! Este mensaje vive solo en el navegador.';
    resultado.classList.add('visible', 'ok');
  });
}

function mostrarResultado(mensaje, tipo = 'ok') {
  if (!resultado) return;
  resultado.textContent = mensaje;
  resultado.classList.remove('ok', 'error');
  resultado.classList.add('visible', tipo);
}

if (formAlumno) {
  formAlumno.addEventListener('submit', async (e) => {
    e.preventDefault();

    const datos = {
      nombre: document.querySelector('#nombre').value.trim(),
      edad: Number(document.querySelector('#edad').value),
      matricula: document.querySelector('#matricula').value.trim()
    };

    if (!datos.nombre || !datos.edad || !datos.matricula) {
      mostrarResultado('Completa nombre, edad y matrícula.', 'error');
      return;
    }

    const url = modoEdicion
      ? `/api/alumnos/${encodeURIComponent(matriculaEditando)}`
      : '/api/alumnos';
    const method = modoEdicion ? 'PUT' : 'POST';

    try {
      const res = await fetch(url, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(datos)
      });

      if (!res.ok) throw new Error(`HTTP ${res.status}`);

      mostrarResultado(`Servidor respondió: ${await res.text()}`, 'ok');

      salirModoEdicion();
      formAlumno.reset();
      await cargarAlumnos();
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
    formAlumno.reset();
    mostrarResultado('Formulario limpio.');
  });
}

if (btnPromedio) {
  btnPromedio.addEventListener('click', () => {
    const c1 = Number(document.querySelector('#cal1').value);
    const c2 = Number(document.querySelector('#cal2').value);
    const c3 = Number(document.querySelector('#cal3').value);

    const v1 = document.querySelector('#cal1').value;
    const v2 = document.querySelector('#cal2').value;
    const v3 = document.querySelector('#cal3').value;

    if (v1 === '' || v2 === '' || v3 === '') {
      mostrarResultado('Faltan calificaciones.', 'error');
      return;
    }

    const promedio = (c1 + c2 + c3) / 3;
    mostrarResultado(`Promedio: ${promedio.toFixed(2)}`);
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

// ===== Actividad 30: tabla + resumen desde el servidor =====

const tbody = document.querySelector('#tabla-alumnos tbody');
const tablaEstado = document.querySelector('#tabla-estado');
const btnActualizar = document.querySelector('#btn-actualizar');

async function cargarAlumnos() {
  if (!tbody) return;
  if (tablaEstado) tablaEstado.textContent = 'Cargando...';
  if (btnActualizar) btnActualizar.disabled = true;

  try {
    const res = await fetch('/api/alumnos');
    if (!res.ok) throw new Error(`HTTP ${res.status}`);

    const lista = await res.json();
    renderizarTabla(lista);
    actualizarResumenDesdeServidor(lista);

    if (tablaEstado) tablaEstado.textContent = `${lista.length} alumno(s)`;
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
    td.textContent = 'Sin alumnos registrados';
    tr.appendChild(td);
    tbody.appendChild(tr);
    return;
  }

  lista.forEach((a) => {
    const tr = document.createElement('tr');
    tr.dataset.matricula = a.matricula;

    const tdMat = document.createElement('td');
    tdMat.textContent = a.matricula;

    const tdNom = document.createElement('td');
    tdNom.textContent = a.nombre;

    const tdEdad = document.createElement('td');
    tdEdad.textContent = a.edad;

    const tdAcciones = document.createElement('td');
    tdAcciones.className = 'acciones';

    const btnEditar = document.createElement('button');
    btnEditar.textContent = 'Editar';
    btnEditar.dataset.accion = 'editar';
    btnEditar.dataset.matricula = a.matricula;

    const btnEliminar = document.createElement('button');
    btnEliminar.textContent = 'Eliminar';
    btnEliminar.dataset.accion = 'eliminar';
    btnEliminar.dataset.matricula = a.matricula;

    tdAcciones.appendChild(btnEditar);
    tdAcciones.appendChild(btnEliminar);

    tr.appendChild(tdMat);
    tr.appendChild(tdNom);
    tr.appendChild(tdEdad);
    tr.appendChild(tdAcciones);
    tbody.appendChild(tr);
  });
}

function editarAlumno(matricula) {
  if (!tbody) return;

  const fila = [...tbody.querySelectorAll('tr')].find(
    tr => tr.children[0]?.textContent === matricula
  );
  if (!fila) return;

  document.querySelector('#nombre').value    = fila.children[1].textContent;
  document.querySelector('#edad').value      = fila.children[2].textContent;
  document.querySelector('#matricula').value = matricula;

  const correoInput = document.querySelector('#correo');
  if (correoInput) correoInput.value = '';

  modoEdicion = true;
  matriculaEditando = matricula;

  const submitBtn = formAlumno?.querySelector('button[type="submit"]');
  if (submitBtn) submitBtn.textContent = 'Guardar cambios';

  const matInput = document.querySelector('#matricula');
  if (matInput) matInput.readOnly = true;
}

function salirModoEdicion() {
  modoEdicion = false;
  matriculaEditando = null;

  const matInput = document.querySelector('#matricula');
  if (matInput) matInput.readOnly = false;

  const submitBtn = formAlumno?.querySelector('button[type="submit"]');
  if (submitBtn) submitBtn.textContent = 'Registrar';
}

async function eliminarAlumno(matricula) {
  if (!confirm(`¿Eliminar al alumno con matrícula ${matricula}?`)) return;

  try {
    const res = await fetch(`/api/alumnos/${encodeURIComponent(matricula)}`, {
      method: 'DELETE'
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    await cargarAlumnos();
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al eliminar: ${err.message}`;
  }
}

if (tbody) {
  tbody.addEventListener('click', (e) => {
    const boton = e.target.closest('button[data-accion]');
    if (!boton) return;

    const matricula = boton.dataset.matricula;
    const accion = boton.dataset.accion;

    if (accion === 'editar') editarAlumno(matricula);
    if (accion === 'eliminar') eliminarAlumno(matricula);
  });
}

function actualizarResumenDesdeServidor(lista) {
  const total = document.querySelector('#total-alumnos');
  const promedio = document.querySelector('#promedio-general');
  const ultimo = document.querySelector('#ultimo-alumno');
  if (!total || !promedio || !ultimo) return;

  total.textContent = lista.length;

  if (lista.length === 0) {
    promedio.textContent = '—';
    ultimo.textContent = '—';
    return;
  }

  const sumaEdades = lista.reduce((acc, a) => acc + Number(a.edad), 0);
  promedio.textContent = (sumaEdades / lista.length).toFixed(1);
  ultimo.textContent = lista[lista.length - 1].nombre;
}

if (btnActualizar) {
  btnActualizar.addEventListener('click', cargarAlumnos);
}

if (tbody) {
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', cargarAlumnos);
  } else {
    cargarAlumnos();
  }
}