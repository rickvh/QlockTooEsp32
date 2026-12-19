const COLOR_KEYS = ["colorItIs", "colorWords", "colorHour"];

const api = (path, method = "GET", body) =>
  fetch(`/api/${path}`, {
    method,
    headers: { "Content-Type": "application/json" },
    body: body && JSON.stringify(body),
  }).then((response) => response.json());

const setMode = (mode) => api("mode", "POST", { mode }).catch(console.error);

const showImage = (id) => api("image", "POST", { id }).catch(console.error);

const pickers = {};
let saving = false;
let pending = null;

function createPickers() {
  for (const details of document.querySelectorAll("[data-color]")) {
    const holder = document.createElement("div");
    holder.className = "picker";
    details.append(holder);
    const swatch = document.createElement("i");
    swatch.className = "swatch";
    details.querySelector("summary").append(swatch);
    const picker = new iro.ColorPicker(holder, { width: 240, wheelLightness: false });
    picker.on("color:change", (color) => (swatch.style.background = color.hexString));
    picker.on("input:change", saveColors);
    pickers[details.dataset.color] = picker;
  }
}

function colorPayload() {
  return Object.fromEntries(
    COLOR_KEYS.map((key) => [key, { h: pickers[key].color.hsv.h / 360, s: 1, v: pickers[key].color.hsv.v / 100 }])
  );
}

const effectsPanel = document.getElementById("effects");
const ambientPanel = document.getElementById("ambient");

function readFields(group) {
  return Object.fromEntries(
    [...group.querySelectorAll("[data-field]")].map((input) => [
      input.dataset.field,
      input.type === "checkbox" ? input.checked : Number(input.value),
    ])
  );
}

function showFields(group, values) {
  for (const input of group.querySelectorAll("[data-field]")) {
    const value = values?.[input.dataset.field];
    if (value === undefined) continue;
    if (input.type === "checkbox") input.checked = value;
    else input.value = value;
    if (input.nextElementSibling) input.nextElementSibling.textContent = value;
  }
}

const imageChoices = document.getElementById("image-choices");

function effectsPayload() {
  const effects = Object.fromEntries([...effectsPanel.querySelectorAll("[data-effect]")].map((group) => [group.dataset.effect, readFields(group)]));
  effects.image.ids = [...imageChoices.querySelectorAll("input:checked")].map((input) => input.value);
  return effects;
}

async function showImageChoices(selectedIds = []) {
  const images = await api("images");
  imageChoices.replaceChildren();
  for (const { id, image } of images) {
    const label = document.createElement("label");
    const input = document.createElement("input");
    input.type = "checkbox";
    input.value = id;
    input.checked = selectedIds.includes(id);
    label.append(input, ` ${image.name || id}`);
    imageChoices.append(label);
  }
}

function showEffects(effects) {
  for (const group of effectsPanel.querySelectorAll("[data-effect]")) showFields(group, effects?.[group.dataset.effect]);
  showImageChoices(effects?.image?.ids).catch(console.error);
}

function ambientPayload() {
  const ambient = { mode: ambientPanel.querySelector("[name=ambient]:checked")?.value };
  for (const group of ambientPanel.querySelectorAll("[data-ambient]")) {
    const fields = readFields(group);
    if (Object.keys(fields).length) ambient[group.dataset.ambient] = fields;
  }
  return ambient;
}

function showAmbient(ambient) {
  const selected = ambientPanel.querySelector(`[name=ambient][value="${ambient?.mode}"]`);
  if (selected) selected.checked = true;
  for (const group of ambientPanel.querySelectorAll("[data-ambient]")) showFields(group, ambient?.[group.dataset.ambient]);
}

for (const panel of [effectsPanel, ambientPanel]) {
  panel.addEventListener("input", (event) => {
    if (event.target.nextElementSibling?.tagName === "OUTPUT") event.target.nextElementSibling.textContent = event.target.value;
  });
}
effectsPanel.addEventListener("change", () => saveClock({ effects: effectsPayload() }));
ambientPanel.addEventListener("change", () => saveClock({ ambient: ambientPayload() }));

const optionsPanel = document.getElementById("options");

function optionsPayload() {
  return Object.fromEntries([...optionsPanel.querySelectorAll("[data-option]")].map((input) => [input.dataset.option, input.type === "number" ? Number(input.value) : input.checked]));
}

function showOptions(options) {
  for (const input of optionsPanel.querySelectorAll("[data-option]")) {
    const value = options?.[input.dataset.option];
    if (input.type === "number") input.value = value ?? input.value;
    else input.checked = value ?? input.checked;
  }
}

optionsPanel.addEventListener("change", () => saveClock({ options: optionsPayload() }));

// Only one request in flight; changes made meanwhile are merged and sent afterwards.
async function saveClock(changes) {
  pending = { ...pending, ...changes };
  if (saving) return;
  saving = true;
  while (pending) {
    const body = pending;
    pending = null;
    await api("clock", "POST", body).catch(console.error);
  }
  saving = false;
}

const saveColors = () => saveClock(colorPayload());

async function loadClock() {
  const config = await api("clock");
  for (const key of COLOR_KEYS) {
    pickers[key].color.hsv = { h: config[key].h * 360, s: config[key].s * 100, v: config[key].v * 100 };
  }
  showEffects(config.effects);
  showAmbient(config.ambient);
  showOptions(config.options);
}

const networkForm = document.querySelector("#settings form");
const submitButton = networkForm.querySelector("button");

networkForm.addEventListener("input", () => {
  submitButton.disabled = !networkForm.checkValidity();
});

networkForm.addEventListener("submit", async (event) => {
  event.preventDefault();
  await api("network", "POST", Object.fromEntries(new FormData(networkForm))).catch(console.error);
  submitButton.disabled = true;
});

async function loadNetwork() {
  const config = await api("network");
  for (const name of ["ssid", "password", "hostname"]) {
    networkForm.elements[name].value = config[name] ?? "";
  }
  submitButton.disabled = true;
}

const screens = {
  clock: () => {
    if (!pickers.colorItIs) createPickers();
    setMode("clock");
    loadClock().catch(console.error);
  },
  images: () => showGallery().catch(console.error),
  fun: () => {},
  settings: () => loadNetwork().catch(console.error),
};

for (const button of document.querySelectorAll("nav button")) {
  button.addEventListener("click", () => {
    const mode = button.dataset.mode;
    document.getElementById("hint").hidden = true;
    for (const other of document.querySelectorAll("nav button")) other.classList.toggle("active", other === button);
    for (const section of document.querySelectorAll("section")) section.hidden = section.id !== mode;
    screens[mode]();
  });
}

for (const button of document.querySelectorAll("[data-simulate]")) {
  button.addEventListener("click", async () => {
    await setMode("clock");
    api("transition", "POST", { effect: button.dataset.simulate }).catch(console.error);
  });
}

for (const button of document.querySelectorAll(".choices button:not([data-simulate])")) {
  button.addEventListener("click", () => {
    for (const other of document.querySelectorAll(".choices button")) other.classList.toggle("active", other === button);
    setMode(button.dataset.mode);
  });
}

const GRID_WIDTH = 11;
const GRID_HEIGHT = 10;
const BLACK = "000000";
const CELL = 40;
const GRID_LINE = "#9aa3b2";

const galleryView = document.getElementById("gallery-view");
const gallery = document.getElementById("gallery");
const editor = document.getElementById("editor");
const grid = document.getElementById("grid");
const nameInput = document.getElementById("image-name");
const eraserButton = document.getElementById("eraser");

let editing = null;
let editorPicker = null;
let erasing = false;

function drawPixels(canvas, px, cell, gap, lineColor = "#000") {
  const ctx = canvas.getContext("2d");
  ctx.fillStyle = lineColor;
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  px.forEach((hex, i) => {
    ctx.fillStyle = `#${hex}`;
    ctx.fillRect((i % GRID_WIDTH) * cell + gap, Math.floor(i / GRID_WIDTH) * cell + gap, cell - 2 * gap, cell - 2 * gap);
  });
}

function addButton(parent, label, onClick) {
  const button = document.createElement("button");
  button.textContent = label;
  button.addEventListener("click", onClick);
  parent.append(button);
  return button;
}

async function showGallery() {
  editor.hidden = true;
  galleryView.hidden = false;
  const [images, config] = await Promise.all([api("images"), api("clock")]);
  const idsInUse = config.effects?.image?.ids ?? [];
  gallery.replaceChildren();
  for (const { id, image } of images) {
    const card = document.createElement("div");
    card.className = "card";
    const canvas = document.createElement("canvas");
    canvas.width = GRID_WIDTH * 8;
    canvas.height = GRID_HEIGHT * 8;
    drawPixels(canvas, image.px, 8, 1);
    canvas.addEventListener("click", () => showImage(id));
    const title = document.createElement("span");
    title.textContent = image.name || id;
    const actions = document.createElement("div");
    addButton(actions, "Wijzig", () => openEditor(id, image));
    const remove = addButton(actions, "Wis", async () => {
      if (!confirm(`'${image.name || id}' verwijderen?`)) return;
      const result = await api(`images?id=${id}`, "DELETE").catch(console.error);
      if (result?.status !== "success") alert("Verwijderen mislukt");
      showGallery().catch(console.error);
    });
    if (idsInUse.includes(id)) {
      remove.disabled = true;
      remove.title = "In gebruik bij de overgang Plaatje";
    }
    card.append(canvas, title, actions);
    gallery.append(card);
  }
}

function openEditor(id, image) {
  const px = image?.px ?? Array(GRID_WIDTH * GRID_HEIGHT).fill(BLACK);
  editing = { id, name: image?.name ?? "", saved: [...px], px: [...px] };
  nameInput.value = editing.name;
  galleryView.hidden = true;
  editor.hidden = false;
  if (!editorPicker) {
    editorPicker = new iro.ColorPicker(document.getElementById("image-picker"), { width: 220, wheelLightness: false });
    editorPicker.on("input:change", () => setErasing(false));
  }
  setErasing(false);
  drawPixels(grid, editing.px, CELL, 1, GRID_LINE);
}

function setErasing(value) {
  erasing = value;
  eraserButton.classList.toggle("active", value);
}

function paint(event) {
  const rect = grid.getBoundingClientRect();
  const x = Math.floor(((event.clientX - rect.left) / rect.width) * GRID_WIDTH);
  const y = Math.floor(((event.clientY - rect.top) / rect.height) * GRID_HEIGHT);
  if (x < 0 || y < 0 || x >= GRID_WIDTH || y >= GRID_HEIGHT) return;
  editing.px[y * GRID_WIDTH + x] = erasing ? BLACK : editorPicker.color.hexString.slice(1);
  drawPixels(grid, editing.px, CELL, 1, GRID_LINE);
}

grid.addEventListener("pointerdown", (event) => {
  grid.setPointerCapture(event.pointerId);
  paint(event);
});
grid.addEventListener("pointermove", (event) => {
  if (grid.hasPointerCapture(event.pointerId)) paint(event);
});

eraserButton.addEventListener("click", () => setErasing(!erasing));
document.getElementById("new-image").addEventListener("click", () => openEditor(null));
document.getElementById("close-editor").addEventListener("click", () => showGallery().catch(console.error));
document.getElementById("reset-image").addEventListener("click", () => {
  editing.px = [...editing.saved];
  nameInput.value = editing.name;
  drawPixels(grid, editing.px, CELL, 1, GRID_LINE);
});
document.getElementById("save-image").addEventListener("click", async () => {
  const id = editing.id ?? Date.now().toString(36);
  const result = await api(`images?id=${id}`, "PUT", { name: nameInput.value.trim(), px: editing.px }).catch(console.error);
  if (result?.status !== "success") return alert("Opslaan mislukt");
  showImage(id);
  showGallery().catch(console.error);
});

api("status")
  .then((status) => (document.getElementById("backend").textContent = status.version))
  .catch(() => {});
