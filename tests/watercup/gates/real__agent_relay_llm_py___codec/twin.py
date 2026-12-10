'''twin for batch176:_codec.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_codec'
    C_FN = 'cc176_codec_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        _o1 = mod._api_mode
        _o2 = mod._RELAY_PROTOCOL_BY_API_MODE
        mod._api_mode = lambda metadata: fx.get('api_mode')
        mod._RELAY_PROTOCOL_BY_API_MODE = _copy.deepcopy(fx.get('protocol_map') or {})
        _codecs = _types.SimpleNamespace()
        if fx.get('codec_kind') == 'ok':
            _codecs.codec_a = lambda: fx.get('codec_marker')
        elif fx.get('codec_kind') == 'noncallable':
            _codecs.codec_a = 42
        _relay = _types.SimpleNamespace(codecs=_codecs)
        try:
            _r = mod._codec(_relay, {})
            return str(_r)
        finally:
            mod._api_mode = _o1
            mod._RELAY_PROTOCOL_BY_API_MODE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
