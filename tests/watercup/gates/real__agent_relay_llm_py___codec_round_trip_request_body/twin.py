'''twin for batch176:_codec_round_trip_request_body.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_codec_round_trip_request_body'
    C_FN = 'cc176_codec_round_trip_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._codec
        _o2 = mod._provider_request_body
        _cap = []
        class _Codec:
            def decode(self, req):
                return req
            def encode(self, decoded, req):
                if fx.get('codec_kind') == 'raises':
                    raise RuntimeError('boom')
                return _types.SimpleNamespace(content=_copy.deepcopy(fx.get('encoded')))
        mod._codec = lambda relay, metadata: None if fx.get('codec_kind') == 'none' else _Codec()
        def _provider(content, metadata):
            _cap.append(_copy.deepcopy(content))
            return _copy.deepcopy(fx.get('provider_body'))
        mod._provider_request_body = _provider
        try:
            _r = mod._codec_round_trip_request_body(object(), object(), relay_request_body=_copy.deepcopy(fx.get('relay_request_body') or {}), metadata={})
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_cap[0] if _cap else None, sort_keys=True)}"
        finally:
            mod._codec = _o1
            mod._provider_request_body = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
