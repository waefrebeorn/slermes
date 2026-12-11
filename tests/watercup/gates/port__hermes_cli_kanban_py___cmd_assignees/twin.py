'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban.py'
    PY_FN='_cmd_assignees'
    C_FN='cc1106_cmd_assignees_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w, contextlib as _cl
        _w.filterwarnings('ignore')
        mod.kb.known_assignees=lambda conn: []
        mod._json_out=lambda a,d: False
        @_cl.contextmanager
        def _fake_close():
            yield object()
        mod.kbc.connect_closing=_fake_close
        _r=mod._cmd_assignees(_types.SimpleNamespace())
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
