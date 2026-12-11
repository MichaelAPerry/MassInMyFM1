#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Build the pinned FM-1 emulator for the package served by the installer.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
site="$(cd "${1:?pass the assembled site directory}" && pwd)"
emu="${FM1_EMU_SOURCE:-$root/build/site-emu-source}"
revision=9de1ef053a3c4bf56f16f05b5f0de193f4608a1d

(cd "$site" && sha256sum -c missa.fwsc.sha256)
if [[ ! -d "$emu/.git" ]]; then
    git clone --quiet https://github.com/joakimeriksson/fm1-emu "$emu"
fi
git -C "$emu" checkout --quiet --detach "$revision"
patch="$root/tools/browser-audio-pll.patch"
if git -C "$emu" apply --check "$patch" 2>/dev/null; then
    git -C "$emu" apply "$patch"
else
    git -C "$emu" apply --check --reverse "$patch"
fi

bash "$emu/web/build.sh" "$site/fm1-emu"
cp "$emu/LICENSE" "$site/fm1-emu/LICENSE"
python3 - "$site/fm1-emu" <<'PY'
from pathlib import Path
import json
import sys

out = Path(sys.argv[1])
catalog = {
    "default": "missa",
    "firmwares": [{
        "id": "missa",
        "name": "MISSA",
        "version": "",
        "author": "Michael Perry",
        "license": "MIT",
        "repo": "https://github.com/MichaelAPerry/MassInMyFM1",
        "about": "A Roman Catholic calendar, chant, hymns and the Rosary.",
        "package": "../missa.fwsc",
    }],
}
(out / "firmwares.json").write_text(json.dumps(catalog, indent=2) + "\n")
page = out / "index.html"
html = page.read_text().replace("<title>FM-1 Emulator</title>", "<title>MISSA on the FM-1</title>")
html = html.replace('<span id="status">click Start to boot</span>', '<span id="status" role="status"></span>')
html = html.replace('</head>', '<link rel="stylesheet" href="../emulator.css">\n</head>')
page.write_text(html)
script = out / "main.js"
js = script.read_text().replace(
    'status.textContent = (tryOutError',
    'status.textContent = EMBED && !m.halted && !tryOutError ? "" : (tryOutError',
)
start = '''  await ac.audioWorklet.addModule("worklet.js");
  node = new AudioWorkletNode(ac, "fm1", { numberOfInputs: 0, outputChannelCount: [2] });'''
assert js.count(start) == 1
js = js.replace(start, "  node = await createEmulatorAudio(ac);")
js = js.replace(
    'startBtn.addEventListener("click", () => start());',
    '''startBtn.addEventListener("click", () => start().catch(() => {
  startBtn.disabled = false;
  status.textContent = "Audio could not start. Select Start to try again.";
}));''',
)
script.write_text('import { createEmulatorAudio } from "../js/emulator-audio.js";\n' + js)

# Run the same processor and preserve its boot, save and input messages.
worklet = (out / "worklet.js").read_text()
assert worklet.count('registerProcessor("fm1", Fm1);') == 1
assert worklet.count("constructor() {\n    super();") == 1
worklet = worklet.replace("constructor() {\n    super();", "constructor(port) {\n    super(port);")
worklet = worklet.replace('registerProcessor("fm1", Fm1);', '')
shim = '''let sampleRate;
class AudioWorkletProcessor {
  constructor(port) { this.port = port; }
}
'''
adapter = '''
export function createBufferedAudio(context) {
  sampleRate = context.sampleRate;
  const channel = new MessageChannel();
  const processor = new Fm1(channel.port1);
  const node = context.createScriptProcessor(1024, 0, 2);
  node.port = channel.port2;
  node.onaudioprocess = ({outputBuffer}) => {
    const left = outputBuffer.getChannelData(0);
    const right = outputBuffer.getChannelData(1);
    // Keep the processor on its usual 128-frame schedule.
    for (let i = 0; i < left.length; i += 128) {
      processor.process([], [[left.subarray(i, i + 128), right.subarray(i, i + 128)]]);
    }
  };
  return node;
}
'''
(out / "buffered-audio.js").write_text(shim + worklet + adapter)
PY
