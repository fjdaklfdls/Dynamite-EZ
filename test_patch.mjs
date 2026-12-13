// Run the exact local patch engine without opening a browser (Node 22+).
// Read code from the trusted source template, only data from the built page.
import assert from 'node:assert/strict';
import { readFile, writeFile } from 'node:fs/promises';
const [page, ipa, output] = process.argv.slice(2);
if (!page || !ipa) throw new Error('node test_patch.mjs Dynamite-EZ.html Dynamite_filesharing.ipa [new-test-output.ipa]');
const template = await readFile(new URL('patcher.html',import.meta.url),'utf8');
const html = await readFile(page,'utf8');
const [before,after] = template.split('/*PATCH_DATA*/null');
assert.ok(html.startsWith(before) && html.endsWith(after));
const spec = JSON.parse(html.slice(before.length,html.length-after.length));
const source = template.match(/<script id="engine">([\s\S]+?)<\/script>/)[1];
const build = Function(source+'\nreturn buildEZ;')();
const input = new Uint8Array(await readFile(ipa)), events=[];
await assert.rejects(build(input.subarray(1),spec),/wrong/);
input[321]^=1;
await assert.rejects(build(input,spec),/wrong/);
input[321]^=1;
const blob=await build(input,spec,x=>events.push(x));
assert.equal(blob.size,spec.resultSize);
assert.deepEqual(events,[12,26,40,54,68,82,90,100]);
const corrupted={...spec,tail:(spec.tail[0]==='A'?'B':'A')+spec.tail.slice(1)};
await assert.rejects(build(input,corrupted),/bad/);
if(output)await writeFile(output,new Uint8Array(await blob.arrayBuffer()),{flag:'wx'});
console.log('PASS local patch, wrong size, corrupted input and damaged patch. SHA-256',spec.target);
