import { execSync } from "node:child_process";
import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { gzipSync } from "node:zlib";

const outDir = "dist/qlocktoo-portal";
const version = execSync("git describe --always --dirty --tags").toString().trim();
const read = (path) => readFileSync(path, "utf8");

const html = read("src/index.html")
  .replace("/*STYLE*/", () => read("src/style.css"))
  .replace("/*IRO*/", () => read("node_modules/@jaames/iro/dist/iro.min.js"))
  .replace("/*APP*/", () => read("src/app.js"))
  .replace("__VERSION__", version);

rmSync(outDir, { recursive: true, force: true });
mkdirSync(outDir, { recursive: true });
writeFileSync(`${outDir}/index.html.gz`, gzipSync(html, { level: 9 }));
