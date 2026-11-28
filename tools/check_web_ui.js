const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const header = fs.readFileSync(path.join(root, 'src', 'web_ui.h'), 'utf8');
const startToken = 'R"rawliteral(';
const endToken = ')rawliteral"';
const start = header.indexOf(startToken);
const end = header.lastIndexOf(endToken);
if (start < 0 || end <= start) {
  throw new Error('web_ui.h does not contain an R"rawliteral" HTML block');
}
const html = header.slice(start + startToken.length, end);
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m => m[1]);
if (!scripts.length) throw new Error('No script blocks found');
scripts.forEach((script, index) => {
  try {
    new Function(script);
  } catch (error) {
    throw new Error(`JavaScript block ${index + 1}: ${error.message}`);
  }
});

const source = fs.readFileSync(path.join(root, 'src', 'web_console.cpp'), 'utf8');
const routes = new Set([...source.matchAll(/server\.on\("([^"]+)"/g)].map(m => m[1]));
const referenced = new Set([...html.matchAll(/['"`](\/api\/[A-Za-z0-9_?=&\/.-]*)/g)]
  .map(m => m[1].split('?')[0]));
const missing = [...referenced].filter(route => !routes.has(route));
if (missing.length) {
  throw new Error(`HTML references unregistered API routes: ${missing.join(', ')}`);
}

console.log(`web UI OK: ${html.length} HTML bytes, ${scripts.length} scripts, ${referenced.size} API routes`);
