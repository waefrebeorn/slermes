'''twin for batch426:_worktree_is_dirty.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/worktree_ops.py'
    PY_FN = '_worktree_is_dirty'
    C_FN = 'cc426_worktree_is_dirty_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, subprocess as _sp
        _env_mod = __import__('hermes_cli._subprocess_compat', fromlist=['noninteractive_repo_git_env'])
        _o_env = getattr(_env_mod, 'noninteractive_repo_git_env', None)
        _env_mod.noninteractive_repo_git_env = lambda p: {} if fx.get('env_ok') else None
        _o_git = getattr(mod, '_git', None)
        if _o_git is not None:
            def _fake_git(args, cwd, timeout=10, stdin=None, env=None):
                return _types.SimpleNamespace(returncode=int(fx.get('rc') or 0), stdout=fx.get('stdout') or '')
            mod._git = _fake_git
        _o_links = getattr(mod, '_include_symlink_paths', None)
        if _o_links is not None:
            mod._include_symlink_paths = lambda wt, root: list(fx.get('include_links') or [])
        _ret = __import__('hermes_cli.worktree_retention', fromlist=['hidden_index_edits'])
        _o_hidden = getattr(_ret, 'hidden_index_edits', None)
        _ret.hidden_index_edits = lambda p: bool(fx.get('hidden'))
        try:
            return str(mod._worktree_is_dirty('C:/wt', 'C:/root'))
        finally:
            if _o_env is not None:
                _env_mod.noninteractive_repo_git_env = _o_env
            if _o_git is not None:
                mod._git = _o_git
            if _o_links is not None:
                mod._include_symlink_paths = _o_links
            if _o_hidden is not None:
                _ret.hidden_index_edits = _o_hidden

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
