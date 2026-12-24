#!/usr/bin/env python3
"""watercup_twin_runtime — shared live-Python twin engine.

Thin twins declare only their identity (py_module, py_fn, c_fn) and a result
normalization expression; ALL machinery lives here and resolves paths through
watercup_paths rules, so the gate tree works on any OS without regeneration.

The normalization expression is evaluated with `result` bound to the live
return value. It is generator-produced code (trusted), and keeps the exact
per-gate cup semantics the C harness mirrors.
"""
import importlib
import importlib.util as ilu
import json
import re
import inspect
import asyncio
import os
import sys
import types
from pathlib import Path

from watercup_paths import ensure_sys_path, quarry_root
from watercup_py import Cup, UnstableRender

QUARRY = ensure_sys_path()

# Third-party modules the LIVE code imports (croniter, yaml, ...) live in the
# quarry's own venv, not in this interpreter. Without this, a gate over such a
# module dies with "No module named croniter" inside load_live -- which reads like
# a broken twin rather than a missing path.
import sys as _sys
for _cand in (os.path.join(str(QUARRY), ".venv", "Lib", "site-packages"),
              os.path.join(str(QUARRY), ".venv", "lib", "python3.12", "site-packages")):
    if os.path.isdir(_cand) and _cand not in _sys.path:
        _sys.path.append(_cand)

# Windows CPython has no time.tzset(); a live module that calls it (timezone
# handling in cron/datetime paths) then dies with AttributeError, which reads as a
# twin failure rather than a platform fact. The no-op keeps the twin runnable; the
# platform difference is recorded here, not hidden in a gate.
import time as _time
if not hasattr(_time, "tzset"):
    _time.tzset = lambda: None

# hermes_bootstrap (imported by agent modules) resolves Path.home() at import
# time and sys.exit(1)s when no home resolves. In a stripped-env twin server
# that kills every gate whose module graph touches it -- surfacing far away
# as TWIN ERROR SystemExit: 1, or PY TARGET GONE once an earlier gate in the
# chunk happened to set HOME itself. When Path.home() cannot resolve, fall
# back to the sandbox home the caller already chose (SLERMES_HOME /
# HERMES_HOME) as USERPROFILE/HOME. Same recording-the-difference pattern as
# the tzset shim above.
try:
    Path.home()
except Exception:
    _sandbox_home = os.environ.get("SLERMES_HOME") or os.environ.get("HERMES_HOME")
    if not _sandbox_home:
        # No caller-chosen sandbox either: give the import a disposable home
        # rather than letting hermes_bootstrap sys.exit(1) the chunk (the
        # chunk-state flip recorded above; measured on
        # port__agent_auxiliary_client_py___coerce_positive_timeout, whose
        # module graph resolves Path.home() at import).
        import tempfile as _tempfile
        _sandbox_home = _tempfile.mkdtemp(prefix="slermes-wc-home-")
    os.environ.setdefault("USERPROFILE", _sandbox_home)
    os.environ.setdefault("HOME", _sandbox_home)

# Same import-time trap, next layer: hermes_bootstrap's activate_dependencies
# reads the COMMITTED environment selection from <HERMES_HOME>/installs/<key>.
# The twin sandbox home accumulates a half-repaired installs/ tree (bootstrap
# repair attempts during twin imports), after which every module touching
# hermes_bootstrap exits SystemExit(1) on a phantom venv -- chunk-state
# dependent, so the same gate flips between answers run to run. Upstream's
# own contract for "a launcher prepared this interpreter" is
# HERMES_INSTALL_STATE_DIR: with it named, start-up repairs nothing and
# selects no recorded environment (pm.environments.named_install_state_dir).
# The twin interpreter IS the quarry venv the runner named, so name the
# sandbox as its install state when the caller did not.
_sandbox_home = os.environ.get("SLERMES_HOME") or os.environ.get("HERMES_HOME") or os.environ.get("USERPROFILE") or os.environ.get("HOME")
if _sandbox_home and not os.environ.get("HERMES_INSTALL_STATE_DIR"):
    os.environ["HERMES_INSTALL_STATE_DIR"] = str(Path(_sandbox_home).resolve())


def _under_quarry(path: str) -> bool:
    try:
        p = os.path.abspath(path)
        q = os.path.abspath(str(QUARRY))
        return os.path.commonpath([p, q]) == q
    except (ValueError, OSError):
        return False


def _evict_foreign_package(top: str) -> list:
    """Drop cached modules of package `top` that were imported from outside the quarry.

    Returns the evicted names (for the record). A module with no __file__ (namespace
    package) is judged by __path__; when neither can be read it is left alone.
    """
    evicted = []
    for name in [n for n in list(sys.modules) if n == top or n.startswith(top + ".")]:
        mod = sys.modules.get(name)
        if mod is None:
            continue
        f = getattr(mod, "__file__", None)
        paths = list(getattr(mod, "__path__", []) or [])
        if f:
            if _under_quarry(f):
                continue
        elif paths:
            if all(_under_quarry(str(p)) for p in paths):
                continue
        else:
            continue
        del sys.modules[name]
        evicted.append(name)
    return evicted


def load_live(py_module: str, root=None):
    """Load a quarry module inside its real package context.

    root: base directory for py_module (defaults to the quarry). When set,
    py_module is resolved under root instead of the quarry, so a gate can
    point its Python fn at slermes's port (where it matches the C fn)."""
    """Load a quarry module inside its real package context.

    Relative imports (from .config import ...) need ancestor packages
    registered; prefer the REAL package (__init__.py exports) and fall back
    to a namespace-style module only when the real import fails.
    """
    # The quarry deleted the file. Without this check the twin dies with
    # FileNotFoundError, the server answers {"error": ...}, and the runner prints a
    # twin failure for a gate whose target no longer exists at all -- measured on
    # hermes_cli/claw.py and tools/browser_camofox.py, which are gone from the tree.
    # .../<repo>/tests/watercup/this file -> four levels up is the repo's parent,
    # where the quarry sits beside slermes.
    _q = root or os.environ.get("HERMES_QUARRY") or os.path.join(
        os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
            os.path.abspath(__file__))))),
        "hermes-agent")
    # slermes fallback: when the quarry lacks the module but slermes has it (a
    # DEAD_PATH whose py_fn was ported into slermes), load from slermes so the
    # gate measures slermes C against slermes Python instead of an absent ref.
    _s = os.environ.get("SLERMES_ROOT") or os.path.dirname(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # slermes root
    if py_module.endswith(".py") and not os.path.exists(os.path.join(_q, py_module.replace("/", os.sep))):
        if os.path.exists(os.path.join(_s, py_module.replace("/", os.sep))):
            _q = _s
        else:
            raise PyTargetGone(py_module, None)

    # A BARE name ("croniter") is a third-party module, not a path inside the
    # quarry: spec_from_file_location then looked for <quarry>/croniter.py and died
    # with FileNotFoundError. Import it by name first.
    if "/" not in py_module and not py_module.endswith(".py"):
        try:
            return importlib.import_module(py_module)
        except Exception:
            pass
    parts = py_module[:-3].split("/") if py_module.endswith(".py") else py_module.split("/")
    mod_name = ".".join(parts)

    # sys.modules is consulted BEFORE sys.path (Python import reference: "The first
    # place checked during import search is sys.modules"), and a twin runs inside a
    # process that may already hold `hermes_cli.*` / `agent.*` from a DIFFERENT tree
    # (an installed Hermes under AppData, a worktree, a build sandbox). A cached
    # foreign module then shadows the quarry for the rest of the run: measured on
    # hermes_cli/models.py, whose quarry table maps google->gemini while the twin
    # answered "google" because the alias dict came from an installed copy. Evict
    # every foreign module of the top package before importing anything of it.
    _evict_foreign_package(parts[0])

    if mod_name in sys.modules:
        return sys.modules[mod_name]
    for i in range(1, len(parts)):
        anc = ".".join(parts[:i])
        if anc in sys.modules:
            continue
        try:
            __import__(anc)
        except Exception:
            m = types.ModuleType(anc)
            m.__path__ = [os.path.join(str(_q), *parts[:i])]
            m.__package__ = anc
            sys.modules[anc] = m
    _py_path = os.path.join(str(_q), *parts)
    if not _py_path.endswith(".py"):
        _py_path += ".py"
    spec = ilu.spec_from_file_location(mod_name, _py_path)
    if spec is None or spec.loader is None:
        raise ImportError(f"watercup twin: cannot load {py_module} from {_q}")
    mod = ilu.module_from_spec(spec)
    mod.__package__ = ".".join(parts[:-1])
    sys.modules[mod_name] = mod
    spec.loader.exec_module(mod)
    return mod


class _DummySelf:
    """Permissive stand-in for self: any attribute yields another _DummySelf,
    so pure methods run. Methods needing real instance state raise and are
    reported as an ERROR cup — honest, not a false MATCH."""

    def __getattr__(self, name):
        return _DummySelf()

    def __call__(self, *a, **k):
        return _DummySelf()


def _unwrap(obj):
    """A property is not callable but its getter is: gates name properties."""
    if isinstance(obj, property):
        return obj.fget
    return obj


def _dotted(mod, path: str):
    """Walk "Class.attr" / "a.b.c" through getattr. None if any hop is missing."""
    obj = mod
    for part in path.split("."):
        if obj is None:
            return None
        obj = getattr(obj, part, None)
    return obj


class PyTargetGone(Exception):
    """The quarry no longer has the function this gate names.

    Without this, resolve_fn returns None, call_fn(None) raises TypeError and every
    input answers the same ERROR:TypeError cup -- which reads as a port defect and
    sends you looking for a bug in C. The Python target being deleted is not a port
    defect: the gate is obsolete. The twin says so and the runners report it as
    PY TARGET GONE instead of a mismatch.
    """

    def __init__(self, module, fn):
        if fn in (None, "<module>"):
            super().__init__("%s is gone from the quarry" % module)
        else:
            super().__init__("%s has no %s" % (module, fn))
        self.module = module
        self.fn = fn


class PyNotComparable(Exception):
    """The target returns something a cup cannot describe.

    `connect_closing` is a contextmanager: calling it yields a generator, and
    comparing `str(generator)` against the C stub's printed text measures nothing --
    the cups only varied because the input path appeared in both. A gate like that is
    broken, not red, and MISMATCH sends you to the port.
    """


def resolve_fn(mod, py_fn: str):
    """Module-level fn, dotted attribute path, else a method on a class in the module.

    A dotted name used to resolve to NOTHING (getattr(mod, "Class.attr") is None and
    hasattr(cls, "Class.attr") is False), so the twin answered ERROR:TypeError for
    every input -- one constant cup, which reads like a port defect. Dotted paths are
    now walked, and a property resolves to its getter.
    """
    if "." in py_fn:
        f = _unwrap(_dotted(mod, py_fn))
        if callable(f):
            return f
        return None
    f = _unwrap(getattr(mod, py_fn, None))
    if callable(f):
        return f
    for _n, obj in vars(mod).items():
        if inspect.isclass(obj) and hasattr(obj, py_fn):
            raw = inspect.getattr_static(obj, py_fn)
            if isinstance(raw, staticmethod):
                return _unwrap(raw.__func__)
            if isinstance(raw, classmethod):
                return _unwrap(raw.__func__.__get__(obj, obj))
            m = _unwrap(getattr(obj, py_fn))
            if callable(m):
                return m.__get__(_DummySelf(), obj)
    return None


def _strtol(s):
    m = re.match(r"[+-]?[0-9]+", str(s))
    return int(m.group()) if m else 0


def _strtod(s):
    """strtod: a leading number, else 0.0 ("" and "hello" both read as zero, as in C)."""
    if s is None:
        return None
    m = re.match(r"\s*[+-]?([0-9]+([.][0-9]*)?|[.][0-9]+)([eE][+-]?[0-9]+)?", str(s))
    return float(m.group()) if m else 0.0


def _coerce_param(p, v):
    """Convert the walk's text to the type the live fn annotates.

    call_fn handed every parameter the raw string, so a fn taking a float answered TypeError for
    every input -- an ERROR cup that made the gate look like a port gap. The generated twins carry
    their own _cvt for outputs; this is the same rule for arguments.
    """
    # Harness convention: the text "NULL" is the null pointer, not the four characters. Passing it
    # through as a string made a twin answer "Null" where the C port answered "".
    if isinstance(v, str) and v == "NULL":
        return None
    a = str(p.annotation) if p.annotation is not p.empty else ""
    al = a.lower()
    if not al or "any" in al or al.endswith("str") or al == "str":
        return v
    if "path" in al:
        from pathlib import Path
        return Path(v) if isinstance(v, str) else v
    if "bytes" in al and "str" not in al:
        return v.encode("utf-8", "surrogateescape") if isinstance(v, str) else v
    if al.endswith("bool") or al == "bool":
        # A fixture bool arrives as a real bool (JSON true/false). str(True) is
        # "True", which _strtol does not match, so every boolean parameter was
        # coerced to False -- the C side was told "True" and the twin answered
        # False, and on gates where the C also mis-read the text both sides
        # agreed on "false": agreement for the wrong reason.
        if isinstance(v, bool):
            return v
        if isinstance(v, str) and v.strip().lower() in ("true", "false"):
            return v.strip().lower() == "true"
        return _strtol(v) != 0
    # Container annotations FIRST: "list[int]" contains "int", so the int branch
    # below turned every list/dict/tuple parameter into _strtol(text) -- for a
    # JSON fixture that is 0 (or the first number in it). _move_filtered_cursor
    # received 0 instead of the list for every row and answered the same cup.
    if any(k in al for k in ("dict", "list", "map", "seq", "tuple", "set", "json")):
        try:
            return json.loads(v)
        except Exception:
            return None
    if ("int" in al and "point" not in al and "print" not in al
            and not any(k in al for k in ("dict", "list", "tuple", "set"))):
        # strtol semantics, which is what the C harness does with the same text: "hello" is 0, not
        # None. Answering None made one side read "$0.00" and the other "".
        return _strtol(v)
    if "float" in al or "double" in al or "decimal" in al:
        return _strtod(v)
    if any(k in al for k in ("dict", "list", "map", "seq", "tuple", "set", "json")):
        try:
            return json.loads(v)
        except Exception:
            return None
    return v


def _resolve_coroutine(value, timeout=10.0):
    """Drive a coroutine to completion.

    Half of the quarry's helpers are `async def`. A twin that hands a coroutine back to the
    comparison layer renders it as `<coroutine object ... at 0x...>`, which the cup rejects as an
    unstable render -- so every fixture reports ERROR and the gate measures nothing at all. The
    reference's own callers await these, so awaiting here is what "call the function" means; the
    timeout keeps an endless loop (`_idle_reaper_loop`) from hanging the whole sweep.
    """
    if not inspect.iscoroutine(value):
        return value

    async def _drive():
        return await asyncio.wait_for(value, timeout)
    return asyncio.run(_drive())


def call_fn(fn, inp, inputs, idx=0):
    """Call the LIVE fn with as many inputs as its signature accepts.

    Param 0 gets the current input; param j>0 gets walk position idx+j
    (wrapping) — the SAME position the C harness feeds via
    argv[2 + (i - 2 + j) % n]. A param annotated Path receives Path(inp).
    """
    try:
        sig = inspect.signature(fn)
    except Exception:
        sig = None
    if sig is not None:
        pos = [p for p in sig.parameters.values()
               if p.kind in (p.POSITIONAL_ONLY, p.POSITIONAL_OR_KEYWORD)]
        # KEYWORD-ONLY parameters with no default must be bound too, or the call raises TypeError for every input
        # and every cup becomes the same error rendering -- a gate that looks like it ran and measured nothing.
        # (_digest(value, *, field: str) is exactly this shape.) Parameters WITH defaults are left alone: the
        # function's own default is the behaviour under test for them.
        kw = [p for p in sig.parameters.values()
              if p.kind == p.KEYWORD_ONLY and p.default is p.empty]
        np = len(pos) + len(kw)
        wrap = pos and "Path" in str(pos[0].annotation)
        a0 = Path(inp) if (wrap and isinstance(inp, str)) else inp
        n = len(inputs)
        vals = [inp] + [inputs[(idx + j) % n] for j in range(1, np)]
        args = [_coerce_param(pos[j], vals[j]) for j in range(len(pos))]
        kwargs = {p.name: _coerce_param(p, vals[len(pos) + i]) for i, p in enumerate(kw)}
        try:
            return _resolve_coroutine(fn(*args, **kwargs))
        except TypeError as exc:
            # A POSITIONAL parameter WITH a default (tz=None, limit=..., flags=...) is the function's own
            # policy, not an input. Filling it from the walk hands the function the NEXT FIXTURE as that
            # argument -- format_message_timestamp(ts, tz=None) received a str as tz and raised
            # "tzinfo argument must be None or of a tzinfo subclass" on every input, so every Python cup
            # was the same ERROR:TypeError and the gate measured nothing. If a required-only call succeeds,
            # that IS the reference's behaviour for a 1-argument call (what the C harness makes).
            _EMPTY = pos[0].empty
            if any(q.default is not _EMPTY for q in pos):
                k = 0
                while k < len(pos) and pos[k].default is _EMPTY:
                    k += 1
                if k < len(pos):
                    try:
                        return _resolve_coroutine(fn(*args[:k], **kwargs))
                    except TypeError:
                        pass
            raise exc
    try:
        return _resolve_coroutine(fn(inp))
    except TypeError:
        return _resolve_coroutine(fn())


def stable_render(text: str) -> str:
    """Reject a rendering that cannot be a cup.

    A value printed by Python's default object repr ("<sqlite3.Connection object at
    0x000001F2...>") carries a memory address: the address differs between the twin's
    process and every other run, so no C port can ever agree and the gate would report
    MISMATCH forever -- a comparison of memory layouts dressed up as a behaviour test.
    The honest verdict is GATE DEFECT (PyNotComparable), not a port divergence.
    """
    if " at 0x" in text:
        head = text.split(" at 0x")[0].lstrip("<")
        raise PyNotComparable(
            "value has no stable rendering (default object repr with an address): %s" % head)
    return text


class TwinBase:
    """Subclass declares PY_MODULE / PY_FN / C_FN and overrides norm(c, result).

    trace() reproduces the legacy twin contract exactly: a missing live fn
    flows through call_fn(None) -> TypeError -> ERROR:TypeError cup (honest,
    not a false MATCH)."""

    PY_MODULE = ""
    PY_ROOT = ""
    PY_FN = ""
    C_FN = ""

    def __init__(self):
        self._root = type(self).PY_ROOT or os.environ.get("HERMES_QUARRY")
        self._mod = load_live(self.PY_MODULE, self._root)
        self._fn = resolve_fn(self._mod, self.PY_FN)
        # Only a twin that relies on the shared walker needs a resolved function.
        # A twin that overrides call() reaches its target its own way (building the
        # receiver from the input text); for those, resolve_fn returning None is not
        # evidence of anything, and claiming PY TARGET GONE would retire a gate that
        # was matching perfectly.
        if self._fn is None and type(self).call is TwinBase.call:
            raise PyTargetGone(self.PY_MODULE, self.PY_FN)
        if self._fn is not None and type(self).call is TwinBase.call:
            import inspect as _ic
            # @contextlib.contextmanager wraps the generator and returns a plain
            # function, so isgeneratorfunction() is False on the object the module
            # exports -- follow __wrapped__ to the real one.
            _probe = getattr(self._fn, "__wrapped__", self._fn)
            if (_ic.isgeneratorfunction(self._fn) or _ic.isasyncgenfunction(self._fn)
                    or _ic.isgeneratorfunction(_probe) or _ic.isasyncgenfunction(_probe)):
                raise PyNotComparable(
                    "%s.%s is a generator/contextmanager; its value cannot be compared"
                    % (self.PY_MODULE, self.PY_FN))
        # (idx, exception-name, message) for every input the LIVE function raised
        # on. The cup is the hash of "ERROR:<name>", so the runner cannot tell a
        # raise from an answer once the hash is computed -- and a fixture that does
        # not fit the signature raises on EVERY input, which used to be reported as
        # N port divergences. The driver ships this list alongside the cups.
        self.last_case_errors = []
        # Type of the first answer, so the runner can tell "the port returns a different
        # SHAPE" (a tuple in Python, a scalar in C) from "the port computes a different
        # value". 690 gates in this tree are the former and were reported as plain
        # MISMATCH, sending readers into the C body for a structural difference.
        self.last_value_type = None

    def norm(self, c, result):
        c.valstr(stable_render(str(result)))

    def call(self, inp, inputs, idx=0):
        """Override when the fn needs a real receiver/argument objects.

        The shared walker hands the fn the raw input text, which is right for a
        module-level `f(text)`. A method on a snapshot/config object needs the
        object built from the text first -- otherwise `self` is a permissive dummy
        and every input answers the same cup. Gates whose twin overrides this build
        the receiver with the SAME parse the C harness uses.
        """
        # A fixture that is a JSON OBJECT carries one value per parameter, keyed by
        # name -- the harnesses parse those fixtures with json_obj_get(field). The
        # shared walker instead hands the fn the raw text and pads further parameters
        # from neighbouring inputs, which is why ARITY gates could never line up.
        fn = self._fn
        if isinstance(inp, str) and inp.lstrip().startswith("{"):
            try:
                import inspect as _ic
                import json as _json
                sig = _ic.signature(fn)
                params = [x for x in sig.parameters.values()
                          if x.kind in (_ic.Parameter.POSITIONAL_OR_KEYWORD,
                                        _ic.Parameter.KEYWORD_ONLY)]
                if len(params) >= 2:
                    obj = _json.loads(inp)
                    if isinstance(obj, dict) and all(x.name in obj for x in params):
                        return fn(**{x.name: obj[x.name] for x in params})
            except (TypeError, ValueError):
                pass
        # A fixture that is a JSON STRING is still JSON: gate.json stores every fixture as a
        # serialised value, so the value the harness feeds is the string INSIDE the quotes.
        # Passing the raw text made f(session_id) see the quoted form and the twin answered
        # __HERMES_CWD_"sess-1"__ -- a systematic two-character divergence. Raw text still
        # falls through unchanged.
        if isinstance(inp, str) and inp[:1] == chr(34):
            try:
                import json as _json2
                _v2 = _json2.loads(inp)
            except ValueError:
                _v2 = None
            if isinstance(_v2, str):
                import inspect as _ic2
                try:
                    _s2 = _ic2.signature(self._fn)
                    _p2 = [x for x in _s2.parameters.values()
                           if x.kind in (_ic2.Parameter.POSITIONAL_ONLY,
                                         _ic2.Parameter.POSITIONAL_OR_KEYWORD)]
                except (TypeError, ValueError):
                    _p2 = []
                if len(_p2) == 1:
                    return call_fn(self._fn, _v2, [_v2], 0)
        return call_fn(self._fn, inp, inputs, idx)

    def trace(self, inp, inputs, idx=0):
        # The cup seed is folded into the hash, so it MUST be the label the harness passes to
        # WCUP_BEGIN. Generated twins carry a C_FN that often differs from it ("numeric" for a
        # harness that begins "account_usage_is_finite_num"), and then every case mismatched no
        # matter what the port returned. wc_run sets _cup_label from the harness source.
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        # WCUP_BRANCH(n) folds "B<depth>:<0|1>" into the cup. A harness that branches and a twin
        # that does not can never agree, whatever the port answers -- wc_run reads the harness's
        # literal branch and hands it over the same way it hands over the label.
        _b = getattr(self, "_branch", None)
        if _b is not None:
            c.branch(bool(_b))
        try:
            result = self.call(inp, inputs, idx)
            if idx == 0 and self.last_value_type is None:
                self.last_value_type = type(result).__name__
            if result is None and not getattr(self, "NORM_NONE", False):
                # C writes `result ? result : ""`, so a None answer is the empty string on that
                # side. Rendering None as the four letters "None" mismatched every gate that can
                # return None. A twin that wants its own rendering sets NORM_NONE = True.
                c.valstr("")
            else:
                self.norm(c, result)
        except PyNotComparable:
            # A rendering that cannot be a cup is a defect of the GATE, and it must not be
            # laundered into an ERROR cup (which reads as a port divergence or as a fixture
            # that does not fit). Let it reach the driver, which answers {"defect": ...}.
            raise
        except UnstableRender as u:
            raise PyNotComparable(str(u))
        except Exception as e:
            self.last_case_errors.append((idx, type(e).__name__, str(e)[:160]))
            # A twin may render a raise itself when the C side models the failure as a value (a port that returns
            # NULL and prints "ERR"). Without the hook every such gate mismatches on the error cases alone, no
            # matter what the port does -- which is how _b64decode reported 2 mismatches over the one case where
            # Python raises and C returns a sentinel.
            hook = getattr(self, "on_error", None)
            if hook is not None:
                hook(c, e)
            else:
                c.valstr(f"ERROR:{type(e).__name__}")
        return c.finalize()

    def run(self, inputs):
        self.last_case_errors = []
        return [self.trace(inp, inputs, i) for i, inp in enumerate(inputs)]


class Twin(TwinBase):
    """Expression-driven twin (simple normalization only)."""

    def __init__(self, py_module: str, py_fn: str, c_fn: str, valstr_expr: str):
        self.PY_MODULE = py_module
        self.PY_FN = py_fn
        self.C_FN = c_fn
        self.valstr_expr = valstr_expr
        super().__init__()

    def norm(self, c, result):
        c.valstr(stable_render(eval(self.valstr_expr, {"__builtins__": {}},
                      {"result": result, "str": str, "int": int,
                       "isinstance": isinstance, "bool": bool})))


def make_twin(py_module: str, py_fn: str, c_fn: str, valstr_expr: str) -> Twin:
    return Twin(py_module, py_fn, c_fn, valstr_expr)
