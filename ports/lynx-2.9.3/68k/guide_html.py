"""Build the standalone HTML manual from the English AmigaGuide."""
from html import escape
from pathlib import Path
import re
import sys

NODE = re.compile(r'^@node (\w+) "([^"]+)"\n(.*?)^@endnode', re.M | re.S)
LINK = re.compile(r'@\{"([^"]+)" LINK (\w+)\}')
NAV = re.compile(r'^@(toc|prev|next) (\w+)$', re.M)


def markup(text):
    text = escape(text, quote=False)
    text = LINK.sub(r'<a href="#\2">\1</a>', text)
    return text.replace('@{b}', '<strong>').replace('@{ub}', '</strong>')


def paragraphs(body):
    for block in NAV.sub('', body).strip('\n').split('\n\n'):
        if not block:
            continue
        if block.startswith('@{b}'):
            title, _, block = block.partition('\n')
            yield '<h3>' + markup(title) + '</h3>'
        if not block:
            continue
        if block.startswith('  ') or re.match(r'^1\. ', block):
            yield '<pre>' + markup(block) + '</pre>'
        else:
            yield '<p>' + markup(block).replace('\n', ' ') + '</p>'


def manual(source):
    nodes = NODE.findall(source)
    names = {name for name, _, _ in nodes}
    if not nodes or nodes[0][0] != 'MAIN' or len(names) != len(nodes):
        raise ValueError('Missing MAIN or duplicate AmigaGuide node')
    for _, target in LINK.findall(source) + NAV.findall(source):
        if target not in names:
            raise ValueError('Unresolved AmigaGuide link to ' + target)
    title = escape(nodes[0][1])
    yield f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<style>
*{{box-sizing:border-box}}
body{{margin:0;background:#edf1f7;color:#182b44;font:1rem/1.6 system-ui,sans-serif}}
main{{margin:auto;max-width:51rem;padding:1rem}}
section{{margin:0 0 1.2rem;padding:clamp(1rem,4vw,2.4rem);background:white;
border:1px solid #d5dfed;border-radius:.6rem;overflow-wrap:anywhere}}
h1,h2,h3{{line-height:1.28;margin:0 0 .7rem}}
h1{{font-size:clamp(1.7rem,5vw,2.6rem)}}
h2{{color:#943b31}}
h3{{font-size:1.1rem;margin-top:1.4rem}}
a{{color:#104c9e;text-underline-offset:.2em}}
a:hover,a:focus{{background:#ffe5cb}}
pre{{white-space:pre-wrap;overflow-wrap:anywhere;background:#f1f5fa;
padding:.9rem;font: .94rem/1.65 ui-monospace,monospace}}
nav{{border-top:1px solid #d5dfed;display:flex;gap:1.5rem;padding-top:1rem}}
#MAIN{{border-top:.5rem solid #285da1}}
#MAIN pre,#INDEX pre{{background:none;padding:0;white-space:normal}}
#MAIN a,#INDEX a{{display:inline-block;margin:.25rem .7rem .25rem 0}}
#MAIN pre:first-of-type a{{display:block}}
section:target{{border-color:#285da1}}
@media print{{nav{{display:none}}section{{border:0}}body{{background:white}}}}
</style></head>
<body><main>'''
    for name, heading, body in nodes:
        level = 1 if name == 'MAIN' else 2
        yield f'<section id="{name}"><h{level}>{escape(heading)}</h{level}>'
        yield from paragraphs(body)
        if name != 'MAIN':
            labels = {'toc': 'Contents', 'prev': 'Previous', 'next': 'Next'}
            yield '<nav>'
            for action, target in NAV.findall(body):
                yield f'<a href="#{target}">{labels[action]}</a>'
            yield '</nav>'
        yield '</section>'
    yield '</main></body></html>'


if __name__ == '__main__':
    source = Path(sys.argv[1]).read_text(encoding='ascii')
    page = '\n'.join(manual(source)) + '\n'
    if '@{' in page:
        raise ValueError('Unconverted AmigaGuide command')
    Path(sys.argv[2]).write_text(page, encoding='utf-8')
