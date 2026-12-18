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

function effectsPayload() {
  const effects = {};
  for (const effect of effectsPanel.querySelectorAll("[data-effect]")) {
    effects[effect.dataset.effect] = {};
    for (const input of effect.querySelectorAll("[data-field]")) {
      effects[effect.dataset.effect][input.dataset.field] = input.type === "checkbox" ? input.checked : Number(input.value);
    }
  }
  return effects;
}

function showEffects(effects) {
  for (const effect of effectsPanel.querySelectorAll("[data-effect]")) {
    for (const input of effect.querySelectorAll("[data-field]")) {
      const value = effects?.[effect.dataset.effect]?.[input.dataset.field];
      if (value === undefined) continue;
      if (input.type === "checkbox") input.checked = value;
      else input.value = value;
      if (input.nextElementSibling) input.nextElementSibling.textContent = value;
    }
  }
}

effectsPanel.addEventListener("input", (event) => {
  if (event.target.nextElementSibling?.tagName === "OUTPUT") event.target.nextElementSibling.textContent = event.target.value;
});
effectsPanel.addEventListener("change", () => saveClock({ effects: effectsPayload() }));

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
