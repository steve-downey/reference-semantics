#!/usr/bin/env python3
"""Reflow Markdown prose to one sentence per line.

Paragraphs and list items are joined and split at sentence ends. Fenced
code, indented code, tables, headings, HTML blocks, front matter, link
reference definitions and lines with hard breaks are left alone.

Usage: reflow.py [--check] FILE...
With --check, renders before and after with markdown-it and reports any
file whose rendering differs; such files are not written.
"""
import re
import sys

ABBREV = re.compile(
    r"(?:\b(?:e\.g|i\.e|cf|vs|etc|viz|approx|resp|Dr|Mr|Mrs|Ms|Prof|St|No|Fig|Sec|Ch|pp|p|ed|eds|vol|al)\.|\b[A-Z]\.)$"
)
FENCE = re.compile(r"^(\s*)(`{3,}|~{3,})")
MARKER = re.compile(r"^(\s*)((?:[-+*]|\d+[.)])\s+(?:\[[ xX]\]\s+)?)")
QUOTE = re.compile(r"^(\s*(?:>\s?)+)")
SPECIAL = re.compile(
    r"^\s*(?:#{1,6}(?:\s|$)|\||<|\[[^\]]+\]:\s|(?:[-*_]\s*){3,}$|={3,}\s*$|-{2,}\s*$|:::|\$\$|!\[|\[![A-Za-z]+\]\s*$)"
)
REFDEF = re.compile(r"^\s*\[[^\]]+\]:\s")
BLOCKSTART = re.compile(r"^(?:[-+*>#|]|\d+[.)])(?:\s|$)|^(?:=+|-+)\s*$|^<|^`{3,}|^~{3,}")


def mask(text):
    """Replace code spans, links and autolinks with placeholders."""
    held = []

    def keep(m):
        held.append(m.group(0))
        return "\x00%d\x00" % (len(held) - 1)

    text = re.sub(r"(`+)(?:(?!\1).)+?\1", keep, text)
    text = re.sub(r"!?\[(?:[^\[\]]|\[[^\[\]]*\])*\]\((?:[^()\s]|\([^()]*\))*(?:\s+\"[^\"]*\")?\)", keep, text)
    text = re.sub(r"!?\[(?:[^\[\]]|\[[^\[\]]*\])*\]\[[^\]]*\]", keep, text)
    text = re.sub(r"<[^>\s]+>", keep, text)
    return text, held


def unmask(text, held):
    while "\x00" in text:
        text = re.sub(r"\x00(\d+)\x00", lambda m: held[int(m.group(1))], text)
    return text


SPLIT = re.compile(r"([.!?][\"')\]*_]*)\s+(?=[\"'(\[*_`A-Z0-9\x00])")


LABEL = re.compile(r"\s+(?=(?:\*\*|__)[^*_]+[.:](?:\*\*|__)(?:\s|$))")
LEADIN = re.compile(r"\s*(?:(\*\*|__|\*|_)[^*_]+\1|\d{4}-\d{2}-\d{2}\.)")


def sentences(text):
    masked, held = mask(text)
    out = []
    # a bold label such as **Status.** starts a line of its own
    for seg in LABEL.split(masked):
        first, start = True, 0
        for m in SPLIT.finditer(seg):
            head = seg[start:m.end(1)]
            rest = seg[m.end():]
            bare = re.sub(r"[\"')\]*_]+$", "", head)
            if ABBREV.search(bare):
                continue
            if BLOCKSTART.match(unmask(rest, held)):
                continue
            # keep a bold label or a date with the sentence it introduces
            if first and LEADIN.fullmatch(head):
                continue
            if head.endswith("..."):
                continue
            out.append(head)
            first = False
            start = m.end()
        out.append(seg[start:])
    res = [unmask(x.strip(), held) for x in out if x.strip()]
    # never begin a continuation line with something Markdown reads as a block
    merged = []
    for x in res:
        if merged and BLOCKSTART.match(x):
            merged[-1] += " " + x
        else:
            merged.append(x)
    return merged


def reflow(src):
    lines = src.split("\n")
    out = []
    i, n = 0, len(lines)
    # front matter
    if lines and lines[0].strip() == "---":
        j = 1
        while j < n and lines[j].strip() not in ("---", "..."):
            j += 1
        if j < n:
            out.extend(lines[: j + 1])
            i = j + 1
    in_html = False
    while i < n:
        line = lines[i]
        m = FENCE.match(line)
        if m:
            fence = m.group(2)
            out.append(line)
            i += 1
            while i < n:
                out.append(lines[i])
                c = FENCE.match(lines[i])
                i += 1
                if c and c.group(2)[0] == fence[0] and len(c.group(2)) >= len(fence) and lines[i - 1].strip() == c.group(2):
                    break
            continue
        if not line.strip():
            out.append(line)
            in_html = False
            i += 1
            continue
        if in_html:
            out.append(line)
            i += 1
            continue
        q = QUOTE.match(line)
        qprefix = q.group(1) if q else ""
        body = line[len(qprefix):]
        if not body.strip():
            out.append(line)
            i += 1
            continue
        if SPECIAL.match(body):
            if body.lstrip().startswith("<"):
                in_html = True
            out.append(line)
            i += 1
            continue
        mk = MARKER.match(body)
        if mk:
            first_prefix = qprefix + mk.group(1) + mk.group(2)
            cont_prefix = qprefix + mk.group(1) + " " * len(mk.group(2))
            text = [body[mk.end():]]
        else:
            indent = re.match(r"^\s*", body).group(0)
            if len(indent) >= 4 and not _in_list(out):
                # indented code block
                out.append(line)
                i += 1
                continue
            first_prefix = cont_prefix = qprefix + indent
            text = [body.strip()]
        hard = line.endswith("  ") or line.endswith("\\")
        i += 1
        while i < n and not hard:
            nxt = lines[i]
            if not nxt.strip():
                break
            nq = QUOTE.match(nxt)
            nqp = nq.group(1) if nq else ""
            if nqp.strip() != qprefix.strip():
                break
            nbody = nxt[len(nqp):]
            if not nbody.strip():
                break
            if FENCE.match(nbody) or MARKER.match(nbody):
                break
            # a link reference definition cannot interrupt a paragraph
            if SPECIAL.match(nbody) and not REFDEF.match(nbody):
                break
            text.append(nbody.strip())
            hard = nxt.endswith("  ") or nxt.endswith("\\")
            i += 1
        if hard:
            # leave blocks with hard breaks exactly as written
            start = i - len(text)
            out.extend(lines[start:i])
            continue
        joined = " ".join(t for t in text if t)
        sents = sentences(joined)
        if not sents:
            out.append(first_prefix.rstrip())
            continue
        out.append(first_prefix + sents[0])
        for s in sents[1:]:
            out.append(cont_prefix + s)
    return "\n".join(out)


def _in_list(out):
    """True if the nearest preceding non-blank block is a list item or its continuation."""
    for prev in reversed(out):
        if not prev.strip():
            continue
        return bool(MARKER.match(prev)) or prev.startswith(" ")
    return False


def render(text):
    from markdown_it import MarkdownIt

    md = MarkdownIt("commonmark").enable("table")
    html = md.render(text)
    return re.sub(r"\s+", " ", html).strip()


def main():
    args = sys.argv[1:]
    check = "--check" in args
    files = [a for a in args if not a.startswith("--")]
    bad = 0
    for f in files:
        src = open(f, encoding="utf-8").read()
        new = reflow(src)
        if check and render(src) != render(new):
            a, b = render(src), render(new)
            k = next((x for x in range(min(len(a), len(b))) if a[x] != b[x]), min(len(a), len(b)))
            print("DIFFERS %s\n  before: %r\n  after:  %r" % (f, a[max(0, k - 80):k + 80], b[max(0, k - 80):k + 80]))
            bad += 1
            continue
        if new != src:
            open(f, "w", encoding="utf-8").write(new)
            print("reflowed", f)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
