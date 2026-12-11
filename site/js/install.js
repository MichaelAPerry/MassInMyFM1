// SPDX-License-Identifier: GPL-3.0-only
// Update flow adapted from MIKU-FM1 and Felucca.
import { Updater } from "./fm1ota.js";
import { Package, logicalImage, sha256hex, validateStockPackage } from "./fm1pkg.js";

const byId = (id) => document.getElementById(id);
const status = byId("status");
const progress = byId("progress");
const messages = {
  start: "Starting",
  verify: "Checking flash",
  loader: "Switching to update mode",
  write: "Writing firmware",
  reboot: "Restarting",
  done: "Firmware installed",
};
const log = (line) => { byId("log").textContent += line + "\n"; };
const targets = ["release", "missa", "stock"].map((id) => ({
  id, file: byId(id + "-file"), button: byId(id + "-go"), package: null, revision: 0,
}));
const release = targets[0];
let writing = false;
function refresh() {
  for (const target of targets) {
    target.button.disabled = writing || !target.package || !navigator.requestMIDIAccess;
    if (target.file) target.file.disabled = writing;
  }
}
window.addEventListener("beforeunload", (event) => {
  if (writing) event.preventDefault();
});

async function missaPackage(bytes, expectedHash) {
  const sha256 = await sha256hex(bytes);
  if (expectedHash && sha256 !== expectedHash)
    throw new Error("The download failed its SHA-256 check.");
  const product = new Package(bytes).product;
  if (!/^FM-1_63\d{2,6}$/.test(product)) throw new Error("Choose a MISSA firmware package.");
  return {product, image: logicalImage(bytes), sha256};
}

async function fetchReleaseFile(name) {
  const response = await fetch(name, {cache: "no-cache"});
  if (!response.ok) throw new Error(`Download failed (HTTP ${response.status}).`);
  return response;
}

async function loadRelease() {
  const hint = byId("release-status");
  if (!navigator.requestMIDIAccess) {
    hint.textContent = "Open this page in Chrome or Edge over HTTPS.";
    return;
  }
  try {
    const [manifest, file] = await Promise.all([
      fetchReleaseFile("missa.fwsc.sha256"), fetchReleaseFile("missa.fwsc"),
    ]);
    const hash = (await manifest.text()).trim().match(/^([a-f0-9]{64})  missa\.fwsc$/);
    if (!hash) throw new Error("The published checksum is missing or invalid.");
    release.package = await missaPackage(new Uint8Array(await file.arrayBuffer()), hash[1]);
    hint.textContent = "";
  } catch (error) {
    hint.textContent = `${error.message} You can choose a local package below.`;
  }
  refresh();
}

for (const target of targets) {
  target.file?.addEventListener("change", async () => {
    const revision = ++target.revision;
    target.package = null;
    refresh();
    const file = target.file.files[0];
    if (!file) return;
    try {
      const bytes = new Uint8Array(await file.arrayBuffer());
      const pkg = target.id === "stock"
        ? await validateStockPackage(bytes)
        : await missaPackage(bytes);
      if (revision !== target.revision) return;
      target.package = pkg;
      status.textContent = navigator.requestMIDIAccess
        ? `${pkg.product} · SHA-256 ${pkg.sha256}`
        : "Open this page in Chrome or Edge over HTTPS.";
    } catch (error) {
      if (revision !== target.revision) return;
      status.textContent = error.message;
    }
    refresh();
  });

  target.button.addEventListener("click", async () => {
    if (writing || !target.package) return;
    const {product, image} = target.package;
    writing = true;
    progress.value = 0;
    refresh();
    try {
      const midi = await navigator.requestMIDIAccess({sysex: true});
      const updater = new Updater(midi, log);
      const step = (phase, block) => {
        if (messages[phase]) status.textContent = messages[phase];
        if (phase === "write") progress.value = Math.min(99, block * 51200 / image.length);
        if (phase === "done") progress.value = 100;
        log(`${phase} ${block ?? ""}`);
      };
      const model = product.split("_")[0];
      const loader = await updater.find((identity) => identity.model === "ota-" + model);
      if (loader) {
        loader.link.close();
        if (!await updater.resume(image, step, product))
          status.textContent = "Reconnect the FM-1 and try again.";
      } else {
        await updater.install(image, product, step);
      }
    } catch (error) {
      status.textContent = `Update stopped. ${error.message}`;
      log(String(error));
    } finally {
      writing = false;
      refresh();
    }
  });
}
refresh();
loadRelease();
