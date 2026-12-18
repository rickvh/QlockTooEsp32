import { execSync } from "node:child_process";
import { writeFileSync } from "node:fs";

const version = execSync("git describe --always --dirty --tags").toString().trim();
writeFileSync("src/environments/version.ts", `export const FRONTEND_VERSION = "${version}";\n`);
