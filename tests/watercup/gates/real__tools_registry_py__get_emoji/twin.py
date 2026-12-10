'''twin for batch315:get_emoji.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'get_emoji'
    C_FN = 'cc315_get_emoji_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ToolRegistry):
            def _attr(self, name, field):
                return fx.get('emoji')
        _self = _Self.__new__(_Self)
        return _self.get_emoji('toolx', fx.get('default') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
