'''twin for batch185:hud_surface_note.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = 'hud_surface_note'
    C_FN = 'cc185_hud_note_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _v = set(fx['valid']) if fx.get('valid') is not None else None
        return mod.hud_surface_note(_v, frozenset(fx.get('deferred') or []))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
