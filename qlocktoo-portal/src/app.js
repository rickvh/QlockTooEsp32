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
let dirty = false;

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

// Only one request in flight; changes made meanwhile are sent afterwards.
async function saveColors() {
  if (saving) {
    dirty = true;
    return;
  }
  saving = true;
  do {
    dirty = false;
    await api("clock", "POST", colorPayload()).catch(console.error);
  } while (dirty);
  saving = false;
}

async function loadColors() {
  const config = await api("clock");
  for (const key of COLOR_KEYS) {
    pickers[key].color.hsv = { h: config[key].h * 360, s: config[key].s * 100, v: config[key].v * 100 };
  }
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
    loadColors().catch(console.error);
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

for (const button of document.querySelectorAll(".choices button")) {
  button.addEventListener("click", () => {
    for (const other of document.querySelectorAll(".choices button")) other.classList.toggle("active", other === button);
    if (button.dataset.image) showImage(button.dataset.image);
    else setMode(button.dataset.mode);
  });
}

api("status")
  .then((status) => (document.getElementById("backend").textContent = status.version))
  .catch(() => {});
