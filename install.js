// StackChan への書き込み。画面（index.html）と、実機での試験（test/install_test.mjs）の両方から使う
import { ESPLoader, Transport } from "./esptool.js";

// 書き込む場所。記録（言語、音量、続き）のある 0x9000〜0xDFFF には触れない
export const PARTS = [
  { file: "firmware/bootloader.bin", address: 0x0 },
  { file: "firmware/partitions.bin", address: 0x8000 },
  { file: "firmware/boot_app0.bin", address: 0xe000 },
  { file: "firmware/firmware.bin", address: 0x10000 },
];
const RECORDS = { address: 0x9000, size: 0x5000 };
const quiet = { clean() {}, writeLine() {}, write() {} };

// kind: busy=ほかのソフトが使っている connect=つながらない chip=StackChan ではない lost=途中で切れた
export class InstallError extends Error {
  constructor(kind, cause) {
    super(kind + ": " + (cause?.message ?? cause ?? ""));
    this.kind = kind;
  }
}

// images は PARTS と同じ順の Uint8Array。erase なら、記録も消して初めての状態にする。
// onStep("connect" | "write" | "restart")、onProgress(0〜1)
export async function install(port, images, { erase = false, onStep = () => {}, onProgress = () => {}, terminal = quiet } = {}) {
  const transport = new Transport(port, false);
  let step = "connect";
  onStep(step);
  try {
    const loader = new ESPLoader({ transport, baudrate: 921600, romBaudrate: 115200, terminal });
    try {
      await loader.main();
    } catch (e) {
      throw new InstallError(/open/i.test(e?.message ?? "") ? "busy" : "connect", e);
    }
    const flash = await loader.detectFlashSize();
    if (loader.chip.CHIP_NAME !== "ESP32-S3" || flash !== "16MB") {
      throw new InstallError("chip", `${loader.chip.CHIP_NAME} ${flash}`);
    }
    const files = PARTS.map((p, i) => ({ address: p.address, data: images[i] }));
    if (erase) files.unshift({ address: RECORDS.address, data: new Uint8Array(RECORDS.size).fill(0xff) });
    const total = files.reduce((n, f) => n + f.data.length, 0);
    const before = files.map((_, i) => files.slice(0, i).reduce((n, f) => n + f.data.length, 0));
    onStep((step = "write"));
    // 書いたあと、1つずつ中身を照合する（合わなければ例外になる）
    await loader.writeFlash({
      fileArray: files,
      flashMode: "keep",
      flashFreq: "keep",
      flashSize: "keep",
      eraseAll: false,
      compress: true,
      reportProgress: (i, written) => onProgress((before[i] + written) / total),
    });
    onStep((step = "restart"));
    await loader.after("hard_reset");
  } catch (e) {
    throw e instanceof InstallError ? e : new InstallError(step === "connect" ? "connect" : "lost", e);
  } finally {
    await transport.disconnect().catch(() => {});
  }
}
