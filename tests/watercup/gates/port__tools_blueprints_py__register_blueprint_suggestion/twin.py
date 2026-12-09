"""twin for tools/blueprints.py:register_blueprint_suggestion (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
_SPECS = [('out', 'int', 'registered_out')]
_LENY = __import__('re').compile(
    '(count|len|num|size|length|total|^n$)')


def _outvals(result):
    n = len(_SPECS)
    if isinstance(result, tuple):
        if len(result) == n:
            return list(result)
        if len(result) == n + 1:
            return list(result[1:])
        raise ValueError('arity:' + str(len(result)))
    if n == 1:
        kind, ct, name = _SPECS[0]
        if kind == 'buf':
            return [result]
        if (isinstance(result, (str, bytes, list, dict, set,
                tuple)) and _LENY.search(name or '')):
            return [len(result)]
        return [result]
    raise ValueError('arity:non-tuple')


def _enc_out(sp, v):
    kind, ct, name = sp
    if kind == 'buf':
        if isinstance(v, bytes):
            return v.decode('utf-8', 'replace')
        return v if isinstance(v, str) else str(v)
    if ct == 'bool':
        return 'true' if v else 'false'
    if ct in ('double', 'float'):
        return '%.17g' % float(v)
    return str(int(v))

def _strtol(s):
    m = __import__('re').match('[+-]?[0-9]+', str(s))
    return int(m.group()) if m else 0


def _strtod(s):
    m = __import__('re').match(
        '[+-]?([0-9]+([.][0-9]*)?|[.][0-9]+)([eE][+-]?[0-9]+)?',
        str(s))
    return float(m.group()) if m else 0.0


def _cvt(p, v):
    a = str(p.annotation) if p.annotation is not p.empty else ''
    al = a.lower()
    if 'path' in al:
        from pathlib import Path
        return Path(v) if isinstance(v, str) else v
    if 'bytes' in al and 'str' not in al:
        return (v.encode('utf-8', 'surrogateescape')
                if isinstance(v, str) else v)
    if 'bool' in al and 'str' not in al:
        # A fixture bool arrives as a real bool (JSON true/false), and
        # str(True) == "True" does not match _strtol's number pattern, so this
        # returned 0: EVERY boolean parameter was False. The C side was told
        # "True" and the twin answered False, and for gates where the C also
        # mis-read the text both sides agreed on "false" -- agreement for the
        # wrong reason, which no cup can detect.
        if isinstance(v, bool):
            return v
        _t = str(v).strip().lower()
        if _t in ('true', 'false'):
            return _t == 'true'
        return _strtol(v) != 0
    if ('int' in al and 'point' not in al and 'print' not in al
            and 'interface' not in al):
        return _strtol(v)
    if 'float' in al or 'double' in al:
        return _strtod(v)
    if ('dict' in al or 'list' in al or 'map' in al or 'seq' in al
            or 'tuple' in al or 'set' in al or 'json' in al):
        try:
            import json as _j
            return _j.loads(v)
        except Exception:
            return None
    return v


class _Twin(TwinBase):
    PY_MODULE = "cron/skill_blueprints.py"
    PY_FN = "register_blueprint_suggestion"
    C_FN = "cli_tools_blueprints_register_blueprint_suggestion"

    def call(self, inp, inputs, idx=0):
        # Temp HERMES_HOME with optional seeded suggestions
        # store; real register_blueprint_suggestion runs
        # add_suggestion for real. Projection excludes
        # id/created_at/job_spec (nondeterministic /
        # port-supplied fields), mirroring the harness.
        import json as _json
        import os as _os
        import tempfile
        from pathlib import Path as _P
        fx = _json.loads(inp)
        home = _P(tempfile.mkdtemp(prefix="wc_bp_"))
        cdir = home / "cron"
        cdir.mkdir(parents=True, exist_ok=True)
        hx = fx.get("store_hex")
        if hx:
            (cdir / "suggestions.json").write_bytes(bytes.fromhex(hx))
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = str(home)
        _os.environ["SLERMES_HOME"] = str(home)
        try:
            spec = self._mod.BlueprintSpec(
                skill_name=fx.get("skill") or "",
                schedule=fx.get("schedule") or "",
                deliver=fx.get("deliver") or "origin",
                prompt="P",
            )
            return self._fn(spec)
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is None:
                _os.environ.pop("SLERMES_HOME", None)
            else:
                _os.environ["SLERMES_HOME"] = old_shome

    def norm(self, c, result):
        if isinstance(result, dict):
            c.valstr("%s|%s|%s|%s|%s" % (
                result.get("title", ""), result.get("description", ""),
                result.get("source", ""), result.get("dedup_key", ""),
                result.get("status", "")))
        else:
            c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
