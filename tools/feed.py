from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import ssl
import time

class Feed(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path != "/quotes":
            self.send_error(404)
            return
        stamp = time.time_ns() // 1_000_000
        body = f"v1,AAA,100.01,100.03,{stamp}\n".encode("ascii")
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

server = HTTPServer(("127.0.0.1", 8443), Feed)
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain("meta-przestaw/recipes-trading/quote-collector/files/lab.pem",
                    Path.home() / "quote-lab/server.key")
server.socket = ctx.wrap_socket(server.socket, server_side=True)
server.serve_forever()
