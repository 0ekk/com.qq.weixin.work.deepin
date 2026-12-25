// Does the drive find what it stores with a file? WXDrive.exe is Node.js; run this with it in Wine, in an empty directory, with the output in a file: WXDrive.exe streams.js > log
// Reads and writes the way the drive does and prints which names and which change events programs see.
const fs = require('fs'), path = require('path'), keys = ['inode', 'fileid', 'filename', 'size', 'md5', 'mtime', 'fatherid'];
let failed = 0;
const check = (what, ok, more = '') => { console.log((ok ? 'ok   ' : 'FAIL ') + what + ' ' + more); if (!ok) failed = 1; };
const ea = (file, key) => file + ':com.tencent.wedrive.' + key;
const get = (file, key) => { try { return fs.existsSync(ea(file, key)) ? fs.readFileSync(ea(file, key), 'utf-8') : null; } catch (e) { return e.message; } };
const set = (file, key, value) => fs.writeFileSync(ea(file, key), value, 'utf-8');
const dir = path.resolve('drive'), file = path.join(dir, '\u6587\u4ef6 1.pdf'), moved = path.join(dir, 'sub', 'moved.pdf');
fs.mkdirSync(path.join(dir, 'sub'), {recursive: true});
fs.writeFileSync(file, 'content');
const before = fs.statSync(file), events = new Set();
const watcher = fs.watch(dir, {recursive: true}, (type, name) => events.add(type + ' ' + name));
setTimeout(() => {
  for (const key of keys) set(file, key, key === 'inode' ? String(before.ino) : key === 'md5' ? '' : 'value of ' + key);
  check('read back', keys.every(k => get(file, k) === (k === 'inode' ? String(before.ino) : k === 'md5' ? '' : 'value of ' + k)), JSON.stringify(get(file, 'size')));
  set(file, 'size', '7');
  check('replace with a shorter value', get(file, 'size') === '7');
  check('missing one', get(file, 'reported') === null);
  const now = fs.statSync(file), one = fs.statSync(ea(file, 'fileid'));
  check('file unchanged', now.size === 7 && now.mtimeMs === before.mtimeMs && now.ino === before.ino && fs.readFileSync(file, 'utf-8') === 'content');
  check('stat of a stream', one.isFile() && one.size === 15);
  check('no other names in the directory', fs.readdirSync(dir).length === 2, fs.readdirSync(dir).length - 2);
  fs.renameSync(file, moved);
  check('found after a move', get(moved, 'inode') === String(fs.statSync(moved).ino) && get(moved, 'fileid') === 'value of fileid', get(moved, 'fileid'));
  fs.renameSync(path.join(dir, 'sub'), path.join(dir, 'other'));
  check('found after a move of the directory', get(path.join(dir, 'other', 'moved.pdf'), 'filename') === 'value of filename');
  Promise.all(keys.map(k => fs.promises.writeFile(ea(path.join(dir, 'other', 'moved.pdf'), k), 'again ' + k))).then(() => {
    check('all at once', keys.every(k => get(path.join(dir, 'other', 'moved.pdf'), k) === 'again ' + k));
    setTimeout(() => { watcher.close(); console.log([...events].sort().join('\n')); process.exit(failed); }, 500);
  });
}, 500);
