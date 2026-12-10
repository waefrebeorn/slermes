'''twin for batch173:get_external_skills_dirs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_external_skills_dirs'
    C_FN = 'cc173_external_dirs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __str__(self):
                return self._p.replace(chr(92), '/')
            def resolve(self):
                return _FakePath((fx.get('resolve_map') or {}).get(self._p, self._p))
            def is_dir(self):
                return self._p in (fx.get('existing_dirs') or [])
            def __eq__(self, other):
                return str(self) == str(other)
            def __hash__(self):
                return hash(str(self))
        _o1 = mod.get_config_path
        _o2 = mod._config_cache_key
        _o3 = mod._skills_cfg
        _o4 = mod.get_skills_dir
        _o5 = mod._config_str_list
        _o6 = mod._expand_path
        _o7 = mod._home_relative
        _o8 = mod._EXTERNAL_DIRS_CACHE
        _o9 = mod.Path
        import hermes_cli.config_backend as _cb
        _o10 = _cb.config_exists
        _cb.config_exists = lambda path: bool(fx.get('config_exists'))
        mod.get_config_path = lambda: '/cfg.yaml'
        mod._config_cache_key = lambda path: fx.get('cache_key')
        mod._EXTERNAL_DIRS_CACHE = {k: [_FakePath(x) for x in v] for k, v in (fx.get('cache_in') or {}).items()}
        mod._skills_cfg = lambda: _copy.deepcopy(fx.get('cfg'))
        mod.get_skills_dir = lambda: _FakePath(fx.get('local_skills') or '')
        mod._config_str_list = lambda v: list(fx.get('entries') or [])
        mod._expand_path = lambda entry: _FakePath((fx.get('expanded_map') or {}).get(str(entry), str(entry)))
        mod._home_relative = lambda p: _FakePath((fx.get('home_map') or {}).get(str(p), str(p)))
        mod.Path = _FakePath
        try:
            _r = mod.get_external_skills_dirs()
            _cache = {k: [str(x) for x in v] for k, v in mod._EXTERNAL_DIRS_CACHE.items()}
            return f"{_j.dumps([str(d) for d in _r], sort_keys=True)}|{_j.dumps(_cache, sort_keys=True)}"
        finally:
            mod.get_config_path = _o1
            mod._config_cache_key = _o2
            mod._skills_cfg = _o3
            mod.get_skills_dir = _o4
            mod._config_str_list = _o5
            mod._expand_path = _o6
            mod._home_relative = _o7
            mod._EXTERNAL_DIRS_CACHE = _o8
            mod.Path = _o9
            _cb.config_exists = _o10

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
