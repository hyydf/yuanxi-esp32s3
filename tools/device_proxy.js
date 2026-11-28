// Local-only QA proxy that injects HTTP Basic Auth for the device Web UI.
// Usage: node tools/device_proxy.js [deviceIp] [listenPort]
const http = require('http');

const upstreamHost = process.argv[2] || '192.168.1.100';
const listenPort = Number(process.argv[3] || 8088);
const authorization = 'Basic ' + Buffer.from(process.env.YUANXI_AUTH || 'admin:yuanxi').toString('base64');

const server = http.createServer((request, response) => {
  const headers = {...request.headers, authorization, host: upstreamHost};
  const upstream = http.request({
    hostname: upstreamHost,
    port: 80,
    method: request.method,
    path: request.url,
    headers
  }, upstreamResponse => {
    response.writeHead(upstreamResponse.statusCode || 502, upstreamResponse.headers);
    upstreamResponse.pipe(response);
  });
  upstream.on('error', error => {
    response.writeHead(502, {'Content-Type': 'text/plain; charset=utf-8'});
    response.end('Device proxy error: ' + error.message);
  });
  request.pipe(upstream);
});

server.listen(listenPort, '127.0.0.1', () => {
  console.log(`QA proxy: http://127.0.0.1:${listenPort}/ -> http://${upstreamHost}/`);
});
