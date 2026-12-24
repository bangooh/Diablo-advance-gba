"""Retail table parser from the pinned diablo-gba port tools/pack_difficulty.py."""
import re
def retail(text):
    """Strictly process the conditional forms used by the pinned tables."""
    stack, enabled, output = [], True, []
    for line in text.splitlines():
        match = re.match(r'\s*#(ifdef|ifndef)\s+(\w+)\s*$', line)
        if match:
            op, name = match.groups()
            assert name in ('HELLFIRE', 'SPAWN'), name
            condition = op == 'ifndef'  # Neither build flag is defined.
            stack.append((enabled, condition, False))
            enabled = enabled and condition
        elif re.match(r'\s*#else\s*$', line):
            parent, condition, seen_else = stack[-1]
            assert not seen_else
            stack[-1] = (parent, condition, True)
            enabled = parent and not condition
        elif re.match(r'\s*#endif\s*$', line):
            enabled, _, _ = stack.pop()
        elif re.match(r'\s*#', line):
            assert re.match(r'\s*#(?:include|define)\b', line), line
        elif enabled:
            output.append(line)
    assert not stack
    return '\n'.join(output)


def fields(text):
    result, start, depth, quoted, escaped = [], 0, 0, False, False
    for i, c in enumerate(text):
        if quoted:
            if escaped:
                escaped = False
            elif c == '\\':
                escaped = True
            elif c == '"':
                quoted = False
        elif c == '"':
            quoted = True
        elif c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        elif c == ',' and not depth:
            result.append(text[start:i].strip())
            start = i + 1
    result.append(text[start:].strip())
    return result


def table(source, declaration):
    body = source.split(declaration, 1)[1].split('\n};', 1)[0]
    return [fields(line[line.index('{') + 1:line.rindex('}')])
            for line in body.splitlines() if re.match(r'\s*\{\s*(?:\d+|MT_)', line)]




def recipe_tables(root):
    """Expand only fields needed by roster, translation and AI generators."""
    import json
    spec = json.loads((root/'roster.json').read_text())
    rows = {}
    for i, uid, enabled, *values in spec['actors']:
        if i in rows and uid is not None:
            continue
        rows[i] = dict(zip(spec['fields'], values))
        rows[i].update(zip(spec['extra_fields'], spec['extras'][str(i)]))
    unique = {int(k):v for k,v in spec['uniques'].items()}
    unique.update({i:[None,None,t] for i,t in enumerate(spec['translations'])})
    return rows, unique
