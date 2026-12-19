const COLOR_KEYS = ["colorItIs", "colorWords", "colorHour"];

const api = (path, method = "GET", body) =>
  fetch(`/api/${path}`, {
    method,
    headers: { "Content-Type": "application/json" },
    body: body && JSON.stringify(body),
  }).then((response) => response.json());

const setMode = (mode) => api("mode", "POST", { mode }).catch(console.error);

const showImage = (image) => api("image", "POST", { image }).catch(console.error);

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

function effectsPayload() {
  return Object.fromEntries([...effectsPanel.querySelectorAll("[data-effect]")].map((group) => [group.dataset.effect, readFields(group)]));
}

function showEffects(effects) {
  for (const group of effectsPanel.querySelectorAll("[data-effect]")) showFields(group, effects?.[group.dataset.effect]);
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
  return Object.fromEntries([...optionsPanel.querySelectorAll("[data-option]")].map((input) => [input.dataset.option, input.checked]));
}

function showOptions(options) {
  for (const input of optionsPanel.querySelectorAll("[data-option]")) input.checked = options?.[input.dataset.option] ?? input.checked;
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
    if (button.dataset.image) showImage(button.dataset.image);
    else setMode(button.dataset.mode);
  });
}

api("status")
  .then((status) => (document.getElementById("backend").textContent = status.version))
  .catch(() => {});
