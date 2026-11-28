#!/usr/bin/env python3
"""Local DeepSeek balance endpoint for firmware request/parse validation."""

import argparse
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer


RESPONSE = {
    "is_available": True,
    "balance_infos": [
        {
            "currency": "CNY",
            "total_balance": "110.00",
            "granted_balance": "10.00",
            "topped_up_balance": "100.00",
        }
    ],
}


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        print(
            f"GET {self.path} Authorization={self.headers.get('Authorization', '')}",
            flush=True,
        )
        if self.path != "/user/balance":
            self.send_error(404)
            return
        if self.headers.get("Authorization") != "Bearer sk-test-mock":
            body = json.dumps(
                {
                    "error": {
                        "message": "mock authentication failed",
                        "type": "authentication_error",
                    }
                }
            ).encode()
            self.send_response(401)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        body = json.dumps(RESPONSE).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        print(fmt % args, flush=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=18088)
    args = parser.parse_args()
    server = ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"mock DeepSeek balance listening on http://{args.host}:{args.port}", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
