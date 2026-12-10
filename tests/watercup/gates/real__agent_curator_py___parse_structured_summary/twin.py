'''twin for batch219:_parse_structured_summary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_parse_structured_summary'
    C_FN = 'cc219_parse_summary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import hermes_yaml as _hy
        _o1 = _hy.safe_load
        def _safe_load(text):
            if fx.get('yaml_raises'):
                raise ValueError('bad yaml')
            return _copy.deepcopy(fx.get('yaml_data'))
        _hy.safe_load = _safe_load
        try:
            return _j.dumps(mod._parse_structured_summary(fx.get('llm_final')), sort_keys=True)
        finally:
            _hy.safe_load = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
