"""Dynamic runner kept for the interactive console."""


def run_dynamic():
    return eval("__import__('base64').b64decode('aWQ=')")


def run_compiled():
    code = compile("print('hi')", "<plugin>", "exec")
    return exec(code)


def run_builtin():
    return getattr(__builtins__, "eval")
