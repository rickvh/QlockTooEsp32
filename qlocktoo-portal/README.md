# QlocktooPortal

Single-page control UI for the clock, in vanilla JS with [iro.js](https://iro.js.org) as color picker.

`npm ci && npm run build:prod` inlines `src/` and iro.js into one gzipped `dist/qlocktoo-portal/index.html.gz`,
which is PlatformIO's `data_dir` (flash with `pio run -t uploadfs`).
