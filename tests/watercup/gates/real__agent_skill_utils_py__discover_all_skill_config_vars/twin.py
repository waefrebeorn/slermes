'''twin for batch174:discover_all_skill_config_vars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'discover_all_skill_config_vars'
    C_FN = 'cc174_discover_vars_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        class _FakePath(str):
            def __new__(cls, p=''):
                return str.__new__(cls, str(p))
            def is_dir(self):
                return str(self) in (fx.get('existing_dirs') or [])
            @property
            def parent(self):
                _s = str(self)
                _i = max(_s.rfind('/'), _s.rfind(chr(92)))
                return _FakePath(_s[:_i] if _i > 0 else _s)
            @property
            def name(self):
                _s = str(self)
                _i = max(_s.rfind('/'), _s.rfind(chr(92)))
                return _s[_i + 1:] if _i >= 0 else _s
            def read_text(self, encoding='utf-8-sig'):
                _c = (fx.get('contents') or {}).get(str(self))
                if _c is None:
                    raise OSError('missing')
                return _c
        _o1 = mod.get_disabled_skill_names
        _o2 = mod.get_all_skills_dirs
        _o3 = mod.iter_skill_index_files
        _o4 = mod.parse_frontmatter
        _o5 = mod.skill_matches_platform
        mod.get_disabled_skill_names = lambda platform=None: set(fx.get('disabled') or [])
        mod.get_all_skills_dirs = lambda: [_FakePath(d.get('path')) for d in (fx.get('dirs') or [])]
        def _iter(d, name):
            return iter([_FakePath(p) for p in (fx.get('files_map') or {}).get(str(d), [])])
        mod.iter_skill_index_files = _iter
        def _parse(content):
            raise RuntimeError('unused')
        def _parse2(content):
            return ({}, '')
        # frontmatter lookup keyed by file path is unavailable via content; patch parse to key by content marker
        _by_content = {}
        for _fp, _fm in (fx.get('frontmatters') or {}).items():
            _by_content[(fx.get('contents') or {}).get(_fp, '')] = _fm
        def _pf(content):
            if content in (fx.get('parse_raises') or {}):
                raise ValueError('bad')
            return (_copy.deepcopy(_by_content.get(content, {})), '')
        mod.parse_frontmatter = _pf
        mod.skill_matches_platform = lambda fm: bool((fx.get('platform_map') or {}).get(fm.get('__id'), True))
        try:
            _r = mod.discover_all_skill_config_vars()
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod.get_disabled_skill_names = _o1
            mod.get_all_skills_dirs = _o2
            mod.iter_skill_index_files = _o3
            mod.parse_frontmatter = _o4
            mod.skill_matches_platform = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
