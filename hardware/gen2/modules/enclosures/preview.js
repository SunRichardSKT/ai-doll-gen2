'use strict';

const modelList = globalThis.moduleShells;
const models = new Map(modelList.map(model => [model.key, model]));
const $ = id => document.getElementById(id);
const modes = {closed: '闭壳', open: '开盖', exploded: '爆炸'};
const mainCanvas = $('view');

function colorRgb(hex) {
  const n = Number.parseInt(hex.slice(1), 16);
  return [n >> 16, (n >> 8) & 255, n & 255].map(value => value / 255);
}

function modelRenderer(canvas) {
  const gl = canvas.getContext('webgl', {alpha: false, antialias: true, preserveDrawingBuffer: true});
  if (!gl) return null;
  const program = gl.createProgram();

  function attachShader(kind, source) {
    const shader = gl.createShader(kind);
    gl.shaderSource(shader, source);
    gl.compileShader(shader);
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program, shader);
  }

  attachShader(gl.VERTEX_SHADER, [
    'attribute vec3 position;',
    'attribute vec3 normal;',
    'uniform mat3 view;',
    'uniform vec3 center, shift;',
    'uniform vec2 scale, screenCenter;',
    'varying vec3 surface;',
    'void main() {',
    '  vec3 projected = view * (position + shift - center);',
    '  gl_Position = vec4(projected.xy * scale + screenCenter, -projected.z / 160.0, 1.0);',
    '  surface = normal;',
    '}'
  ].join('\n'));
  attachShader(gl.FRAGMENT_SHADER, [
    'precision mediump float;',
    'varying vec3 surface;',
    'uniform vec3 paint;',
    'void main() {',
    '  vec3 n = normalize(gl_FrontFacing ? surface : -surface);',
    '  vec3 sun = normalize(vec3(-0.3, -0.6, 1.0));',
    '  vec3 bounce = normalize(vec3(0.7, 0.8, 0.35));',
    '  float light = 0.61 + 0.34 * max(dot(n, sun), 0.0) + 0.14 * max(dot(n, bounce), 0.0);',
    '  gl_FragColor = vec4(paint * light, 1.0);',
    '}'
  ].join('\n'));
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  gl.enable(gl.DEPTH_TEST);
  const position = gl.getAttribLocation(program, 'position');
  const normal = gl.getAttribLocation(program, 'normal');
  gl.enableVertexAttribArray(position);
  gl.enableVertexAttribArray(normal);
  const locations = Object.fromEntries(
    ['view', 'center', 'shift', 'scale', 'screenCenter', 'paint'].map(name => [name, gl.getUniformLocation(program, name)])
  );

  const modelBuffers = new Map();
  function triangles(model) {
    if (modelBuffers.has(model.key)) return modelBuffers.get(model.key);
    const batches = {};
    for (const [label, [vertices, faces]] of Object.entries(model.mesh)) {
      const data = new Float32Array(6 * faces.length);
      let offset = 0;
      for (let i = 0; i < faces.length; i += 3) {
        const p = faces.slice(i, i + 3).map(index => vertices.slice(index * 3, index * 3 + 3));
        const u = p[1].map((v, j) => v - p[0][j]);
        const v = p[2].map((v, j) => v - p[0][j]);
        const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
        const length = Math.hypot(...n);
        if (length < 0.000001) continue;
        const unit = n.map(value => value / length);
        for (const point of p) {
          data.set(point, offset);
          data.set(unit, offset + 3);
          offset += 6;
        }
      }
      const buffer = gl.createBuffer();
      gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
      gl.bufferData(gl.ARRAY_BUFFER, data.subarray(0, offset), gl.STATIC_DRAW);
      batches[label] = {buffer, count: offset / 6};
    }
    modelBuffers.set(model.key, batches);
    return batches;
  }

  function render(model, mode, yaw, pitch, fixedScale = 0, background = [0.929, 0.953, 0.945]) {
    const hall = Math.sin(yaw), fore = Math.cos(yaw), sin = Math.sin(pitch), cos = Math.cos(pitch);
    const rx = -fore, ry = -hall, ux = hall * sin, uy = -fore * sin, uz = cos;
    const view = [rx, ux, -hall * cos, ry, uy, fore * cos, 0, uz, sin];
    const [w, l, h] = model.size;
    const exploded = mode === 'exploded';
    const boardLift = h - 3;
    const lidLift = boardLift + 18;
    const screwLift = lidLift + 9;
    const vertical = h + (exploded ? screwLift + 1 : 0);
    const projectedW = Math.abs(rx * w) + Math.abs(ry * l);
    const projectedH = Math.abs(ux * w) + Math.abs(uy * l) + Math.abs(uz * vertical);
    const pxPerMm = fixedScale || Math.min(canvas.width * 0.83 / projectedW, canvas.height * 0.76 / projectedH);
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.clearColor(...background, 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.uniformMatrix3fv(locations.view, false, view);
    gl.uniform3f(locations.center, model.pcbSize[0] / 2, model.pcbSize[1] / 2, vertical / 2);
    gl.uniform2f(locations.scale, 2 * pxPerMm / canvas.width, 2 * pxPerMm / canvas.height);
    gl.uniform2f(locations.screenCenter, 0, fixedScale ? 0 : -0.05);

    const lid = colorRgb(model.color);
    const colors = {
      lid, base: lid.map(value => 0.67 * value + 0.09), pcb: [0.13, 0.47, 0.36],
      connector: [0.93, 0.86, 0.70], chip: [0.17, 0.21, 0.23], passive: [0.57, 0.48, 0.38],
      pico: [0.33, 0.65, 0.44], screw: [0.66, 0.71, 0.73]
    };
    for (const [part, {buffer, count}] of Object.entries(triangles(model))) {
      if (mode === 'open' && (part === 'lid' || part === 'screw')) continue;
      const lift = {screw: screwLift, lid: lidLift, base: 0}[part] ?? boardLift;
      gl.uniform3f(locations.shift, 0, 0, exploded ? lift : 0);
      gl.uniform3fv(locations.paint, colors[part]);
      gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
      gl.vertexAttribPointer(position, 3, gl.FLOAT, false, 24, 0);
      gl.vertexAttribPointer(normal, 3, gl.FLOAT, false, 24, 12);
      gl.drawArrays(gl.TRIANGLES, 0, count);
    }
  }

  return render;
}

const baseYaw = -2.52;
const basePitch = 0.60;
const galleryCamera = {
  body: [baseYaw, basePitch], heartbeat: [baseYaw, 0.51], audio: [baseYaw, -0.51],
  heater: [baseYaw, basePitch], motion: [baseYaw, basePitch], hub8: [-2.81, 0.48],
  uart: [baseYaw, 0.48], camera: [baseYaw, basePitch], eyes: [-0.69, 0.54]
};
let active = models.get(decodeURIComponent(location.hash.slice(1))) || models.get('body');
let mode = 'closed';
let yaw = baseYaw;
let pitch = basePitch;
let raf = 0;
const mainRender = modelRenderer(mainCanvas);
let comparison = null;

function updateRendering() {
  if (!mainRender || raf) return;
  raf = requestAnimationFrame(() => {
    raf = 0;
    const ratio = Math.min(window.devicePixelRatio || 1, 2);
    const size = mainCanvas.getBoundingClientRect();
    const width = Math.round(size.width * ratio);
    const height = Math.round(size.height * ratio);
    if (mainCanvas.width !== width) mainCanvas.width = width;
    if (mainCanvas.height !== height) mainCanvas.height = height;
    mainRender(active, mode, yaw, pitch);
  });
}

function smallImage(model, state, scale = 1.42) {
  if (!comparison) {
    const canvas = document.createElement('canvas');
    canvas.width = 250;
    canvas.height = 190;
    comparison = {canvas, render: modelRenderer(canvas)};
  }
  const [angle, elevation] = galleryCamera[model.key];
  comparison.render(model, state, angle, state === 'closed' ? elevation : Math.abs(elevation), scale, [1, 1, 1]);
  return comparison.canvas.toDataURL();
}

function refreshGallery() {
  if (!mainRender) return;
  for (const image of $('gallery').querySelectorAll('img')) {
    image.src = smallImage(models.get(image.dataset.key), mode);
  }
  $('compare-status').textContent = '统一比例 · ' + modes[mode] + ' · 点击查看装配';
}

function select(model) {
  active = model;
  const text = {
    'model-name': model.name, feature: model.feature, ports: model.ports, external: model.external,
    'outer-size': model.size.join(' × ') + ' mm', 'pcb-size': model.pcbSize.join(' × ') + ' mm',
    screws: model.mount + ' · 各 4 颗'
  };
  for (const [id, copy] of Object.entries(text)) $(id).textContent = copy;
  $('model-color').style.background = model.color;
  for (const [id, path] of Object.entries({'base-stl': '底座.stl', 'lid-stl': '上盖.stl', step: '装配.step'})) {
    $(id).href = '模型/' + model.key + '/' + path;
    $(id).download = model.name + '_' + path;
  }
  for (const button of document.querySelectorAll('button[data-key]')) {
    button.setAttribute('aria-pressed', String(model.key === button.dataset.key));
  }
  [yaw, pitch] = model.key === 'audio' ? [baseYaw, basePitch] : galleryCamera[model.key];
  $('base-view').setAttribute('aria-pressed', 'false');
  updateRendering();
}

function selectFromButton(model) {
  select(model);
  history.replaceState(null, '', '#' + model.key);
}

for (const model of modelList) {
  const button = document.createElement('button');
  button.type = 'button';
  button.dataset.key = model.key;
  button.textContent = model.name;
  button.addEventListener('click', () => selectFromButton(model));
  $('modules').append(button);
  const card = document.createElement('button');
  card.type = 'button';
  card.dataset.key = model.key;
  const image = document.createElement('img');
  image.dataset.key = model.key;
  image.alt = '';
  const name = document.createElement('span');
  name.textContent = model.name;
  if (mainRender) card.append(image);
  card.append(name);
  card.addEventListener('click', () => selectFromButton(model));
  $('gallery').append(card);
}

for (const button of document.querySelectorAll('[data-mode]')) {
  button.addEventListener('click', () => {
    mode = button.dataset.mode;
    for (const item of document.querySelectorAll('[data-mode]')) item.setAttribute('aria-pressed', String(item === button));
    updateRendering();
    refreshGallery();
  });
}
$('base-view').addEventListener('click', event => {
  const showBottom = pitch > -0.15;
  pitch = showBottom ? -0.93 : basePitch;
  event.currentTarget.setAttribute('aria-pressed', String(showBottom));
  updateRendering();
});
$('reset-view').addEventListener('click', () => {
  yaw = baseYaw;
  pitch = basePitch;
  $('base-view').setAttribute('aria-pressed', 'false');
  updateRendering();
});

function rotate(dx, dy) {
  yaw += dx;
  pitch = Math.min(1.52, Math.max(-1.52, pitch + dy));
  $('base-view').setAttribute('aria-pressed', String(pitch < -0.15));
  updateRendering();
}

let pointer = null;
mainCanvas.addEventListener('pointerdown', event => {
  if (event.button !== 0) return;
  mainCanvas.setPointerCapture(event.pointerId);
  pointer = [event.clientX, event.clientY];
});
mainCanvas.addEventListener('lostpointercapture', () => { pointer = null; });
mainCanvas.addEventListener('pointermove', event => {
  if (!pointer) return;
  rotate((event.clientX - pointer[0]) * 0.010, (event.clientY - pointer[1]) * 0.009);
  pointer = [event.clientX, event.clientY];
});
mainCanvas.addEventListener('keydown', event => {
  const movement = {ArrowLeft: [-0.13, 0], ArrowRight: [0.13, 0], ArrowUp: [0, 0.13], ArrowDown: [0, -0.13]}[event.key];
  if (movement) {
    event.preventDefault();
    rotate(...movement);
  }
});
if (mainRender) {
  new ResizeObserver(updateRendering).observe(mainCanvas);
  refreshGallery();
} else {
  mainCanvas.hidden = true;
  $('fallback').hidden = false;
  document.querySelector('.toolbar').hidden = true;
  $('model-help').hidden = true;
  $('compare-status').textContent = '点击查看尺寸和接口';
}
window.addEventListener('hashchange', () => {
  const model = models.get(decodeURIComponent(location.hash.slice(1)));
  if (model) select(model);
});
select(active);
