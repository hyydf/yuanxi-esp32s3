"""Build the standalone web demo from the embedded UI and sanitised sample data.

Usage: python tools/make_web_demo.py
Writes docs/demo/yuanxi-web-demo.html. The demo needs no device or credentials;
all /api and Open-Meteo requests are answered from tools/demo/data/.
"""

import base64
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UI_PATH = os.path.join(ROOT, "src", "web_ui.h")
DATA_DIR = os.path.join(ROOT, "tools", "demo", "data")
OUT_DIR = os.path.join(ROOT, "docs", "demo")
OUT_PATH = os.path.join(OUT_DIR, "yuanxi-web-demo.html")


def load(name):
    with open(os.path.join(DATA_DIR, name + ".json"), "r", encoding="utf-8") as f:
        return json.load(f)


def main():
    with open(UI_PATH, "r", encoding="utf-8") as f:
        source = f.read()
    start_marker = 'R"rawliteral('
    end_marker = ')rawliteral"'
    start = source.index(start_marker) + len(start_marker)
    end = source.index(end_marker, start)
    html = source[start:end]

    data = {
        "status": load("status"),
        "events": load("events"),
        "scan": load("scan"),
        "ai": load("ai"),
        "publicIp": load("publicip"),
        "media": load("media"),
        "calendar": load("calendar"),
        "weather": load("weather"),
        "air": load("air"),
        "geo": load("geo"),
    }
    with open(os.path.join(DATA_DIR, "frame.nsr"), "rb") as f:
        frame_b64 = base64.b64encode(f.read()).decode("ascii")

    mock = """<style>
#demoThemeBar{position:fixed;left:14px;bottom:12px;z-index:9999;display:flex;align-items:center;
  gap:3px;background:rgba(30,41,59,.84);color:#fff;padding:5px 7px;border-radius:10px;
  font:12px/1.3 system-ui,sans-serif;box-shadow:0 6px 18px rgba(0,0,0,.22)}
#demoThemeBar span{opacity:.72;margin:0 4px 0 2px;white-space:nowrap}
#demoThemeBar button{border:0;border-radius:6px;background:transparent;color:#e2e8f0;
  font:inherit;padding:4px 7px;cursor:pointer}
#demoThemeBar button:hover{background:rgba(255,255,255,.12)}
#demoThemeBar button.on{background:#f8fafc;color:#1e293b;font-weight:700}
</style>
<script>
(() => {
  // Deterministic demo clock: the screenshots and calendar always match the
  // sample data instead of the viewer's wall clock.
  const FIXED_NOW = new Date('2026-11-28T12:00:00+08:00').getTime();
  const RealDate = Date;
  class DemoDate extends RealDate {
    constructor(...args) { if (args.length === 0) super(FIXED_NOW); else super(...args); }
    static now() { return FIXED_NOW; }
  }
  window.Date = DemoDate;

  const DEMO = %s;
  const DEMO_FRAME = "%s";
  const json = (value, code = 200) => new Response(JSON.stringify(value), {
    status: code, headers: {'Content-Type': 'application/json; charset=utf-8'}
  });
  const frame = () => {
    const raw = atob(DEMO_FRAME);
    const bytes = new Uint8Array(raw.length);
    for (let i = 0; i < raw.length; i++) bytes[i] = raw.charCodeAt(i);
    return new Response(bytes, {status: 200, headers: {
      'Content-Type': 'application/octet-stream',
      'X-Yuanxi-Page': '1',
      'X-Yuanxi-Refreshes': '6'
    }});
  };
  const realFetch = window.fetch.bind(window);
  window.fetch = (input, init) => {
    const opts = init || {};
    let url;
    try {
      url = new URL(typeof input === 'string' ? input : input.url, location.href);
    } catch (e) {
      return realFetch(input, init);
    }
    const path = url.pathname.replace(/^\\/[A-Za-z]:/, '');
    const method = (opts.method || (input && input.method) || 'GET').toUpperCase();
    if (url.hostname.endsWith('open-meteo.com')) {
      if (path.includes('/v1/forecast')) return Promise.resolve(json(DEMO.weather));
      if (path.includes('/v1/air-quality')) return Promise.resolve(json(DEMO.air));
      if (path.includes('/v1/search')) return Promise.resolve(json(DEMO.geo));
    }
    if (path === '/api/status') return Promise.resolve(json(DEMO.status));
    if (path === '/api/events') return Promise.resolve(json(DEMO.events));
    if (path === '/api/scan') return Promise.resolve(json(DEMO.scan));
    if (path === '/api/ai/quota') return Promise.resolve(json(DEMO.ai));
    if (path === '/api/public-ip') return Promise.resolve(json(DEMO.publicIp));
    if (path === '/api/media' && method === 'GET') return Promise.resolve(json(DEMO.media));
    if (path === '/api/calendar') return Promise.resolve(json(DEMO.calendar));
    if (path === '/api/panel/frame') return Promise.resolve(frame());
    if (path === '/api/tool') return Promise.resolve(json({
      dnsOk: true, dnsMs: 5, tcpOk: true, latency: 23, ip: '203.0.113.10',
      host: 'www.baidu.com', port: 80
    }));
    if (path === '/api/monitor' && method === 'POST') return Promise.resolve(json({
      ok: true, monitorSeconds: DEMO.status.monitorSeconds,
      externalIntervalSeconds: DEMO.status.externalIntervalSeconds
    }));
    if (path === '/api/power' && method === 'POST') return Promise.resolve(json({
      ok: true, enabled: !!DEMO.status.powerEnabled,
      lightIdleSeconds: DEMO.status.powerLightIdleSeconds,
      deepIdleSeconds: DEMO.status.powerDeepIdleSeconds,
      intervalSeconds: DEMO.status.powerIntervalSeconds,
      monitorSeconds: DEMO.status.monitorSeconds
    }));
    if (path === '/api/page' && method === 'POST') return Promise.resolve(json({
      ok: true, queued: false, page: 0, epoch: 1
    }));
    if (path.startsWith('/api/')) return Promise.resolve(json({ok: true}));
    return realFetch(input, init);
  };

  window.addEventListener('DOMContentLoaded', () => {
    const badge = document.createElement('div');
    badge.textContent = '演示数据 · 非真实设备';
    badge.style.cssText = 'position:fixed;right:14px;bottom:12px;z-index:9999;' +
      'background:rgba(30,41,59,.82);color:#fff;font:12px/1.4 system-ui,sans-serif;' +
      'padding:6px 10px;border-radius:8px;pointer-events:none';
    document.body.appendChild(badge);

    const themeBar = document.createElement('div');
    themeBar.id = 'demoThemeBar';
    themeBar.title = '仅演示页可用；固件网页自动跟随天气';
    const themeOptions = [
      ['rain','雨',0], ['snow','雪',0], ['wind','风',0],
      ['sunny','晴',0], ['cloudy','阴',0], ['sunny','晴夜',1]
    ];
    themeBar.innerHTML = '<span>演示主题</span>' + themeOptions.map(([theme, label, night]) =>
      `<button type="button" data-theme="${theme}" data-night="${night}"` +
      ` class="${theme === 'sunny' && night === 0 ? 'on' : ''}">${label}</button>`).join('');
    document.body.appendChild(themeBar);
    themeBar.addEventListener('click', event => {
      const btn = event.target.closest('button[data-theme]');
      if(!btn) return;
      const scene = btn.dataset.theme === 'sunny' && btn.dataset.night === '1'
        ? 'night' : btn.dataset.theme;
      setWeatherMode(scene, false);
      weatherThemeFromBrowser = true;
      themeBar.querySelectorAll('button').forEach(b => b.classList.toggle('on', b === btn));
    });

    document.addEventListener('click', event => {
      const link = event.target.closest && event.target.closest('a[href="/api/backup"]');
      if (link) {
        event.preventDefault();
        alert('演示页面不生成配置备份文件');
      }
    }, true);
  });
})();
</script>
""" % (json.dumps(data, ensure_ascii=False), frame_b64)

    marker = "<script>"
    index = html.find(marker)
    if index < 0:
        raise SystemExit("main script tag not found")
    html = html[:index] + mock + "\n" + html[index:]

    os.makedirs(OUT_DIR, exist_ok=True)
    with open(OUT_PATH, "w", encoding="utf-8") as f:
        f.write(html)
    print("demo written:", OUT_PATH, len(html), "bytes")


if __name__ == "__main__":
    main()