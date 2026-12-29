// Builds FortniteGame-WindowsClient_p.pak for OT6.5. The backend can be a local host:port or a public
// HTTP(S) URL. URL paths are intentionally rejected: the game's MCP client expects the API at the domain root.
//
//   node build-patch-pak.js [host:port | http(s)://host[:port]] [output pak]
//   node build-patch-pak.js --address <file>   prints host:port for Limbo's DLL
//   node build-patch-pak.js --protocol <file>  prints http or https
//   node build-patch-pak.js --if-needed <endpoint>
//
// The DLL's out/backend.txt format remains host:port for backwards compatibility. The protocol is stored in the
// generated game config (DefaultEngine.ini). XMPP and mission networking still require their own reachable ports.
const fs = require('fs');
const path = require('path');
const pak = require('./pak');

const kBuildDir = path.resolve(__dirname, '../../Fortnite (2252016-3240987)');
const kPaksDir = path.join(kBuildDir, 'FortniteGame/Content/Paks');
const kMainPak = path.join(kPaksDir, 'FortniteGame-WindowsClient.pak');
const ifNeeded = process.argv[2] === '--if-needed';
const args = ifNeeded ? process.argv.slice(3) : process.argv.slice(2);
const kPatchPak = args[1] ? path.resolve(args[1]) : path.join(kPaksDir, 'FortniteGame-WindowsClient_p.pak');
const kIniPath = 'FortniteGame/Config/DefaultEngine.ini';
const kConfigDir = path.resolve(__dirname, '../config');

function parseEndpoint(input) {
    let value = String(input || '').replace(/^\uFEFF/, '').trim().split(/\s+/)[0] || '';
    if (!value) value = '127.0.0.1:3551';
    const explicitScheme = /^https?:\/\//i.test(value);
    if (!explicitScheme) value = `http://${value.includes(':') ? value : `${value}:3551`}`;
    let url;
    try { url = new URL(value); } catch { throw new Error('Invalid server address. Use host:port or an http(s):// URL.'); }
    if (!['http:', 'https:'].includes(url.protocol) || !url.hostname || url.username || url.password)
        throw new Error('Server URL must use http:// or https:// and must not contain credentials.');
    if (url.pathname !== '/' || url.search || url.hash)
        throw new Error('Server URL must point to the domain root (no path, query or fragment).');
    return { protocol: url.protocol.slice(0, -1), host: url.host, hostname: url.hostname };
}

if (process.argv[2] === '--address' || process.argv[2] === '--protocol') {
    let text = '';
    try { text = fs.readFileSync(process.argv[3], 'utf8'); } catch {}
    try {
        const endpoint = parseEndpoint(text);
        console.log(process.argv[2] === '--address' ? endpoint.host : endpoint.protocol);
    } catch (error) {
        console.error(error.message);
        process.exit(1);
    }
    process.exit(0);
}

let endpoint;
try { endpoint = parseEndpoint(args[0]); }
catch (error) { console.error(error.message); process.exit(1); }
const backend = endpoint.host;

// The ini in a pak built before, or ''.
function builtIni() {
    try {
        const fd = fs.openSync(kPatchPak, 'r');
        const entry = pak.readIndex(fd).entries.find((e) => e.name === kIniPath);
        const text = entry ? pak.readEntry(fd, entry).toString('latin1') : '';
        fs.closeSync(fd);
        return text;
    } catch { return ''; }
}

if (ifNeeded) {
    const ini = builtIni();
    if (ini.includes(`Domain="${backend}"`) &&
        ini.includes(`Protocol="${endpoint.protocol}"`) &&
        ini.includes(`ServerAddr="${endpoint.hostname}"`)) {
        console.log(`The patch pak points at ${endpoint.protocol}://${backend}.`);
        process.exit(0);
    }
    console.log(`Building the patch pak for ${endpoint.protocol}://${backend}...`);
}
const settings = [
    ['OnlineSubsystemMcp.BaseServiceMcp', 'Protocol', `"${endpoint.protocol}"`],
    ['OnlineSubsystemMcp.BaseServiceMcp', 'Domain', `"${backend}"`],
    ['/Script/Engine.NetworkSettings', 'n.VerifyPeer', 'false'],
    ...['OnlineSubsystemMcp.XMPP', 'OnlineSubsystemMcp.XMPP Prod'].flatMap((section) => [
        [section, 'ServerAddr', `"${endpoint.hostname}"`],
        [section, 'ServerPort', '5222'],
        [section, 'bUseSSL', 'false'],
        [section, 'Domain', '"prod.ol.epicgames.com"'],
    ]),
    ['Core.Log', 'LogXmpp', 'verbose'],
    ['Core.Log', 'LogOnline', 'verbose'],
    ['Core.Log', 'LogOnlineGame', 'verbose'],
    ['Core.Log', 'LogFort', 'verbose'],
];

function setKey(lines, section, key, value) {
    const header = lines.findIndex((l) => l.trim() === `[${section}]`);
    if (header < 0) { lines.push('', `[${section}]`, `${key}=${value}`); return; }
    let end = header + 1;
    while (end < lines.length && !lines[end].startsWith('[')) end++;
    for (let i = header + 1; i < end; i++) {
        if (lines[i].split('=')[0].trim() === key) { lines[i] = `${key}=${value}`; return; }
    }
    lines.splice(header + 1, 0, `${key}=${value}`);
}

const fd = fs.openSync(kMainPak, 'r');
const entry = pak.readIndex(fd).entries.find((e) => e.name === kIniPath);
if (!entry) { fs.closeSync(fd); console.error(`Missing ${kIniPath} in the OT6.5 main pak.`); process.exit(1); }
const original = pak.readEntry(fd, entry).toString('latin1');
fs.closeSync(fd);
const lines = original.split('\r\n');
for (const [section, key, value] of settings) setKey(lines, section, key, value);
const patched = Buffer.from(lines.join('\r\n'), 'latin1');
fs.mkdirSync(kConfigDir, { recursive: true });
fs.writeFileSync(path.join(kConfigDir, 'DefaultEngine.patched.ini'), patched);
fs.mkdirSync(path.dirname(kPatchPak), { recursive: true });
pak.create(kPatchPak, [{ pakPath: kIniPath, data: patched }]);
console.log(`wrote ${kPatchPak}`);
if (!ifNeeded) for (const [section, key, value] of settings) console.log(`  [${section}] ${key}=${value}`);
