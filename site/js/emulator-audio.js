// SPDX-License-Identifier: MIT
// Prefer the upstream worklet. Some browser environments supply Web Audio
// but leave worklet modules pending, so retain a buffered playback path.
export async function createEmulatorAudio(context) {
  let timer;
  try {
    await Promise.race([
      context.audioWorklet.addModule("worklet.js"),
      new Promise((_, reject) => {
        timer = setTimeout(() => reject(new Error("Audio worklet did not start")), 4000);
      }),
    ]);
    return new AudioWorkletNode(context, "fm1", {numberOfInputs: 0, outputChannelCount: [2]});
  } catch {
    const {createBufferedAudio} = await import("../fm1-emu/buffered-audio.js");
    return createBufferedAudio(context);
  } finally {
    clearTimeout(timer);
  }
}
