'''twin for batch112:format_capabilities.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = 'format_capabilities'
    C_FN = 'cc112_format_capabilities_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _info = mod.ModelInfo(id='m', name='m', family='', provider_id='p',
                              reasoning=bool(fx.get('reasoning')), tool_call=bool(fx.get('tool_call')),
                              attachment=bool(fx.get('attachment')), structured_output=bool(fx.get('structured_output')),
                              open_weights=bool(fx.get('open_weights')),
                              input_modalities=tuple(fx.get('input_modalities') or ()))
        return _info.format_capabilities()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
