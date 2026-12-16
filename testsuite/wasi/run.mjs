// Runs a statically linked wasm32-wasi program that uses libffi under Node:
//   node run.mjs program.wasm [arguments]
import { readFile } from 'node:fs/promises';
import { WASI } from 'node:wasi';
import { ffiHost } from './ffi-host.mjs';

const wasi = new WASI({ version: 'preview1', args: process.argv.slice(2) });
const module = await WebAssembly.compile(await readFile(process.argv[2]));
const instance = await WebAssembly.instantiate(module, {
  ...wasi.getImportObject(),
  env: ffiHost(() => instance.exports),
});
process.exitCode = wasi.start(instance);
