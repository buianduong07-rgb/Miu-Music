const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');

const keyPath = path.join(__dirname, 'key.h');
try {
    fs.writeFileSync(keyPath, `static const char syncKey[] = "${crypto.randomBytes(32).toString('hex')}";\n`, { flag: 'wx', mode: 0o600 });
    console.log('Created a local pairing key.');
} catch (error) {
    if (error.code !== 'EEXIST') throw error;
    console.log('The existing pairing key was kept.');
}
