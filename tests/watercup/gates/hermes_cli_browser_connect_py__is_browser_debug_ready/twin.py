'''twin for hermes_cli/browser_connect.py:is_browser_debug_ready (closed-port fixtures).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "is_browser_debug_ready"
    C_FN = "bc_is_browser_debug_ready_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.browser_connect")
        kw = {}
        if fx.get("timeout") is not None:
            kw["timeout"] = fx["timeout"]
        server = None
        if fx.get('listen_port'):
            import http.server as _hs
            import threading as _th
            class _H(_hs.BaseHTTPRequestHandler):
                def do_GET(self):
                    body = b'{}'
                    self.send_response(200)
                    self.send_header('Content-Length', str(len(body)))
                    self.end_headers()
                    self.wfile.write(body)
                def log_message(self, *a):
                    pass
            server = _hs.HTTPServer(('127.0.0.1', fx['listen_port']), _H)
            _th.Thread(target=server.serve_forever, daemon=True).start()
        try:
            return 'true' if mod.is_browser_debug_ready(fx.get('url') or '', **kw) else 'false'
        finally:
            if server is not None:
                server.shutdown()
                server.server_close()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
