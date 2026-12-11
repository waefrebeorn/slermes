'''twin for batch407:is_agent_created.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = 'is_agent_created'
    C_FN = 'cc407_is_agent_created_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_find_skill_dir', None)
        _o2 = getattr(mod, '_find_external_skill_dir', None)
        _o3 = getattr(mod, 'is_bundled', None)
        _o4 = getattr(mod, 'is_hub_installed', None)
        if _o1 is not None:
            mod._find_skill_dir = lambda name: object() if fx.get('find_local') else None
        if _o2 is not None:
            mod._find_external_skill_dir = lambda name: object() if fx.get('find_ext') else None
        if _o3 is not None:
            mod.is_bundled = lambda name: bool(fx.get('bundled'))
        if _o4 is not None:
            mod.is_hub_installed = lambda name: bool(fx.get('hub'))
        try:
            return str(mod.is_agent_created(fx.get('skill_name') or ''))
        finally:
            if _o1 is not None:
                mod._find_skill_dir = _o1
            if _o2 is not None:
                mod._find_external_skill_dir = _o2
            if _o3 is not None:
                mod.is_bundled = _o3
            if _o4 is not None:
                mod.is_hub_installed = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
