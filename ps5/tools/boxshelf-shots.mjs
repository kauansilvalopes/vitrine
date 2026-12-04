// Vitrine (Boxshelf PS5) - captures the original Boxshelf (this repository's renderer/, with renderer/mock.js
// standing in for the desktop app) in headless Chromium at 1920x1080, to compare Vitrine's PC preview against it.
// SPDX-License-Identifier: GPL-3.0-or-later
//
//   node ps5/tools/boxshelf-shots.mjs <out dir> '<steps json>' [query]
//
// query: renderer/mock.js switches. Default "shelf=1&retro=1&x360=1" opens straight on the shelf (setup done) with
// the retro and Xbox 360 shelves; "" shows the first-run setup. Others: big=<n> (n made-up games per shelf),
// sw2=1, pcx=1, wave2=1, platform=windows|android.
//
// Steps run in order: {"wait": ms}, {"key": "ArrowRight"} (also "Enter", "Escape", "Tab", " ", or one letter such as
// "g"), {"shot": "name"} (writes <out dir>/name.png), {"eval": "js expression", "print": 1}.
// Example (Boxshelf needs about 9 s to settle after loading):
//   node ps5/tools/boxshelf-shots.mjs ps5/.local/ref '[{"wait":9000},{"shot":"bs-start"},{"key":"ArrowRight"},{"wait":1500},{"shot":"bs-next"}]'
// Chromium: $CHROME, else the newest Playwright headless shell in ~/.cache/ms-playwright.
import { spawn } from "node:child_process";
import { createServer } from "node:http";
import { existsSync, mkdirSync, readdirSync, readFile, writeFileSync } from "node:fs";
import { homedir } from "node:os";
import { dirname, extname, join, normalize, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const [outdir, stepsJson, query = "shelf=1&retro=1&x360=1"] = process.argv.slice(2);
if (!outdir || !stepsJson) {
  console.error("usage: node ps5/tools/boxshelf-shots.mjs <out dir> '<steps json>' [query]");
  process.exit(2);
}
const steps = JSON.parse(stepsJson);
mkdirSync(outdir, { recursive: true });

function findChrome() {
  if (process.env.CHROME) return process.env.CHROME;
  const base = join(homedir(), ".cache", "ms-playwright");
  if (!existsSync(base)) return null;
  const shells = readdirSync(base).filter((d) => d.startsWith("chromium_headless_shell-")).sort().reverse();
  for (const d of shells) {
    const p = join(base, d, "chrome-headless-shell-linux64", "chrome-headless-shell");
    if (existsSync(p)) return p;
  }
  return null;
}
const CHROME = findChrome();
if (!CHROME) {
  console.error("no Chromium: set CHROME, or run `npx playwright install chromium-headless-shell`");
  process.exit(2);
}

// Serve renderer/ on localhost (a file:// page cannot load its modules).
const root = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..", "renderer");
const types = { ".html": "text/html", ".js": "text/javascript", ".mjs": "text/javascript", ".css": "text/css",
  ".json": "application/json", ".png": "image/png", ".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".svg": "image/svg+xml",
  ".webp": "image/webp", ".gif": "image/gif", ".woff2": "font/woff2", ".woff": "font/woff", ".ttf": "font/ttf",
  ".mp3": "audio/mpeg", ".ogg": "audio/ogg", ".wav": "audio/wav", ".glb": "model/gltf-binary" };
const server = createServer((req, res) => {
  const path = normalize(join(root, decodeURIComponent(new URL(req.url, "http://x").pathname)));
  if (!path.startsWith(root + sep)) { res.writeHead(403); res.end(); return; }
  readFile(path, (err, data) => {
    if (err) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { "content-type": types[extname(path).toLowerCase()] || "application/octet-stream" });
    res.end(data);
  });
});
await new Promise((r) => server.listen(0, "127.0.0.1", r));
const url = `http://127.0.0.1:${server.address().port}/index.html${query ? "?" + query : ""}`;

const port = 9300 + Math.floor(Math.random() * 500);
const chrome = spawn(CHROME, [
  `--remote-debugging-port=${port}`, "--headless", "--no-sandbox", "--hide-scrollbars",
  "--window-size=1920,1080", "--force-device-scale-factor=1", "--use-gl=swiftshader", "--enable-unsafe-swiftshader",
  "--autoplay-policy=no-user-gesture-required", "about:blank",
], { stdio: ["ignore", "ignore", "pipe"] });
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let wsUrl;
for (let i = 0; i < 50 && !wsUrl; i++) {
  await sleep(200);
  try {
    const list = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
    const page = list.find((t) => t.type === "page");
    if (page) wsUrl = page.webSocketDebuggerUrl;
  } catch {}
}
if (!wsUrl) {
  console.error("Chromium did not start");
  chrome.kill();
  process.exit(1);
}
const ws = new WebSocket(wsUrl);
await new Promise((r) => (ws.onopen = r));
let id = 0;
const pending = new Map();
const logs = [];
ws.onmessage = (m) => {
  const d = JSON.parse(m.data);
  if (d.id && pending.has(d.id)) { pending.get(d.id)(d); pending.delete(d.id); }
  else if (d.method === "Runtime.exceptionThrown") logs.push("EXC " + JSON.stringify(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text).slice(0, 300));
  else if (d.method === "Runtime.consoleAPICalled" && d.params.type === "error") logs.push("ERR " + d.params.args.map((a) => a.value ?? a.description).join(" ").slice(0, 300));
};
const send = (method, params = {}) => new Promise((r) => { const i = ++id; pending.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
await send("Runtime.enable");
await send("Page.enable");
await send("Emulation.setDeviceMetricsOverride", { width: 1920, height: 1080, deviceScaleFactor: 1, mobile: false });
await send("Page.navigate", { url });
const keyCodes = { ArrowRight: 39, ArrowLeft: 37, ArrowUp: 38, ArrowDown: 40, Enter: 13, Escape: 27, Tab: 9, " ": 32 };
for (const s of steps) {
  if (s.wait) await sleep(s.wait);
  if (s.key) {
    const k = s.key, code = keyCodes[k] || k.toUpperCase().charCodeAt(0);
    const base = { key: k, code: k.length === 1 ? "Key" + k.toUpperCase() : k, windowsVirtualKeyCode: code, nativeVirtualKeyCode: code };
    await send("Input.dispatchKeyEvent", { type: "rawKeyDown", ...base });
    if (k.length === 1) await send("Input.dispatchKeyEvent", { type: "char", text: k, key: k });
    await send("Input.dispatchKeyEvent", { type: "keyUp", ...base });
  }
  if (s.eval) {
    const r = await send("Runtime.evaluate", { expression: s.eval, returnByValue: true });
    if (s.print) console.log(JSON.stringify(r.result?.result?.value));
  }
  if (s.shot) {
    const r = await send("Page.captureScreenshot", { format: "png" });
    writeFileSync(join(outdir, `${s.shot}.png`), Buffer.from(r.result.data, "base64"));
    console.log("shot", join(outdir, `${s.shot}.png`));
  }
}
if (logs.length) console.log(logs.slice(0, 15).join("\n"));
ws.close();
chrome.kill();
server.close();
process.exit(0);
