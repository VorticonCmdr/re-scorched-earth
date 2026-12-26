// Serves dist/ to the local network. Browsers give shared memory only to HTTPS pages (or localhost), so this makes a certificate
// of its own in target/lan; each device warns once about it.
import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync } from 'node:fs';
import { hostname, networkInterfaces } from 'node:os';
import { fileURLToPath } from 'node:url';
import { preview } from 'vite';

const root = fileURLToPath(new URL('..', import.meta.url)), dir = `${root}target/lan`, port = 8443;
const ips = Object.values(networkInterfaces()).flat().filter((a) => a?.family === 'IPv4' && !a.internal).map((a) => a.address);
const name = `${hostname().replace(/\..*$/, '')}.local`;
mkdirSync(dir, { recursive: true });
execFileSync('openssl', ['req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '365', '-subj', '/CN=Scorched Earth (local)',
  '-addext', `subjectAltName=DNS:localhost,DNS:${name},${['127.0.0.1', ...ips].map((ip) => `IP:${ip}`).join(',')}`,
  '-addext', 'extendedKeyUsage=serverAuth', '-keyout', `${dir}/key.pem`, '-out', `${dir}/cert.pem`], { stdio: 'pipe' });
await preview({
  root,
  preview: {
    host: true, port, strictPort: true, allowedHosts: [name],
    https: { key: readFileSync(`${dir}/key.pem`), cert: readFileSync(`${dir}/cert.pem`) },
  },
});
console.log([...ips, name].map((h) => `https://${h}:${port}/`).join('\n'));
