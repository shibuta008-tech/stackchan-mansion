// インストール用のページと同じ処理で、つないだ StackChan に書き込む試験。ブラウザの代わりに Node の serialport を使う
//   python3 tools/make_installer.py 出力先
//   npm install --no-save serialport@13.0.0
//   node test/install_test.mjs 出力先の絶対パス /dev/cu.usbmodemXXXX
import { SerialPort } from "serialport";
import fs from "node:fs";
const [,, dist, path] = process.argv;
const { install, PARTS } = await import(dist + "/install.js");
class Port {
  async open({ baudRate }) {
    this.sp = new SerialPort({ path, baudRate, autoOpen: false });
    await new Promise((ok, ng) => this.sp.open(e => e ? ng(e) : ok()));
    const sp = this.sp;
    this.readable = new ReadableStream({
      start(c) { sp.on("data", d => { try { c.enqueue(new Uint8Array(d)); } catch {} }); sp.on("close", () => { try { c.close(); } catch {} }); },
    });
    this.writable = new WritableStream({ write: d => new Promise((ok, ng) => sp.write(Buffer.from(d), e => e ? ng(e) : sp.drain(() => ok()))) });
  }
  async close() { await new Promise(ok => this.sp.close(() => ok())); this.readable = this.writable = null; }
  async setSignals(s) {
    this.sig = { dtr: true, rts: true, ...this.sig };
    if ("dataTerminalReady" in s) this.sig.dtr = s.dataTerminalReady;
    if ("requestToSend" in s) this.sig.rts = s.requestToSend;
    await new Promise((ok, ng) => this.sp.set(this.sig, e => e ? ng(e) : ok()));
  }
  getInfo() { return { usbVendorId: 0x303a, usbProductId: 0x1001 }; }
  addEventListener() {} removeEventListener() {}
}
const images = PARTS.map(p => new Uint8Array(fs.readFileSync(dist + "/" + p.file)));
let last = -1; const t = Date.now();
await install(new Port(), images, {
  onStep: s => console.log(((Date.now() - t) / 1000).toFixed(1) + "秒", s),
  onProgress: p => { const n = Math.floor(p * 4); if (n !== last) { last = n; console.log("  " + Math.round(p * 100) + "%"); } },
  terminal: { clean() {}, write() {}, writeLine(s) { if (!/Writing at/.test(s)) console.log("    | " + s); } },
});
console.log("完了", ((Date.now() - t) / 1000).toFixed(1) + "秒");
process.exit(0);
