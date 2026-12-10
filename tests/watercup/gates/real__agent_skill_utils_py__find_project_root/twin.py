'''twin for batch171:find_project_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'find_project_root'
    C_FN = 'cc171_project_root_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.runtime_cwd as _rc
        _o1 = _rc.resolve_agent_cwd
        _rc.resolve_agent_cwd = lambda: fx.get('cwd_path')
        _o2 = mod.Path
        _real = _o2
        class _FP(_real):
            def resolve(self):
                return _FP(str(self))
            def exists(self):
                return str(self) in (fx.get('git_paths') or [])
            @staticmethod
            def home():
                return _FP(fx.get('home') or '')
        # git_dirs are dirs containing .git; exists() is called on (cur/'.git')
        _git_paths = [str(d).rstrip('/' + chr(92)) + '/.git' for d in (fx.get('git_dirs') or [])]
        fx2 = dict(fx)
        fx2['git_paths'] = _git_paths
        class _FP2(_real):
            def resolve(self):
                return _FP2(str(self))
            def exists(self):
                return str(self).replace(chr(92), '/') in _git_paths
            @staticmethod
            def home():
                return _FP2(fx.get('home') or '')
        mod.Path = _FP2
        try:
            _start = fx.get('start_arg')
            _r = mod.find_project_root(_real(_start) if isinstance(_start, str) else None)
            return str(_r).replace(chr(92), '/') if _r is not None else 'None'
        finally:
            _rc.resolve_agent_cwd = _o1
            mod.Path = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
