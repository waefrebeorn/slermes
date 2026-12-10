'''twin for batch169:parse_frontmatter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'parse_frontmatter'
    C_FN = 'cc169_parse_frontmatter_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod.yaml_load
        def _fake(content):
            if fx.get('yaml_raises'):
                raise ValueError('bad yaml')
            return _copy.deepcopy(fx.get('parsed'))
        mod.yaml_load = _fake
        try:
            _fm, _body = mod.parse_frontmatter(fx.get('content'))
            return f"{_j.dumps(_fm, sort_keys=True)}|{_body}"
        finally:
            mod.yaml_load = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
