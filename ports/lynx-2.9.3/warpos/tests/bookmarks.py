"""Run the linked PPC bookmark commands with an in-memory AmigaDOS volume."""
from emu import *
import io

files, handles, alerts = {}, {}, []
home = 0
fail_replace = False
task = alloc(512)
wr(task + 8, b'\x0d')


def open_file(fp, ptr, mode):
    path = cstr(ptr)
    if mode == 0 and path not in files:
        return 0
    assert mode in (0, 1), mode
    h = len(handles) + 10
    handles[h] = (path, io.BytesIO(files[path] if mode == 0 else b''), mode)
    wr(fp, p(h))
    return h


def close_file(h):
    name, f, mode = handles[h]
    if mode:
        files[name] = f.getvalue()
    return 1


def read_file(h, addr, count):
    data = handles[h][1].read(count)
    wr(addr, data)
    return len(data)


def seek_file(h, offset, mode):
    f = handles[h][1]
    old = f.tell()
    f.seek(offset if offset < 2**31 else offset - 2**32, (mode + 1) & 0xffffffff)
    return old


def rename_file(src, dst):
    a, b = cstr(src), cstr(dst)
    if a not in files or b in files or (fail_replace and a.endswith(b'.tmp')):
        return 1
    files[b] = files.pop(a)
    return 0


def resolve(name, out, size):
    path = cstr(name)
    if path not in files:
        return 0
    resolved = path.replace(b'PROGDIR:', b'DH0:ALynx/')
    wr(out, b'/' + resolved.replace(b':', b'/') + b'\0')
    return 1


hook('_getenv', lambda name: home if cstr(name) == b'HOME' else 0, 1)
hook('_FindTask', lambda: task)
hook('_NativePath', resolve, 3)
hook('_stat', lambda ptr: 0 if cstr(ptr) in files else -1, 1)
hook('___open', open_file, 3)
hook('___close', close_file, 1)
hook('___read', read_file, 3)
hook('___write', lambda h, addr, n: handles[h][1].write(rd(addr, n)), 3)
hook('___seek', seek_file, 3)
hook('_rename', rename_file, 2)
hook('_remove', lambda ptr: int(files.pop(cstr(ptr), None) is None), 1)
hook('_HTAlert', lambda msg: alerts.append(cstr(msg)), 1)
# Accept the default title without an Intuition window.
for name in ('__chkabort', '_statusline', '_LYgetBString', '_LYMBM_statusline', '_LYSleepMsg', '_LYSleepAlert'):
    hook(name, lambda: 0)

page = buf('lynx_bookmarks.html')
call('_set_default_bookmark_page', page)
for value, drawer in [(None, b'PROGDIR:'), ('DH1:Prefs', b'DH1:Prefs/'),
                      ('DH1:', b'DH1:'), ('/DH2/Data', b'DH2:Data/')]:
    home = buf(value) if value else 0
    path = drawer + cstr(page)
    call('_save_bookmark_link', buf('http://example.test/1'), buf('One'))
    assert not alerts and path in files, (alerts, list(files))
    call('_save_bookmark_link', buf('http://example.test/2?a=1&b=2'), buf('Two & Three'))
    data = files[path]
    assert not alerts and data.count(b'<li>') == 2, (alerts, data)
    assert b'>One</a>' in data and b'Two &amp; Three' in data and b'?a=1&amp;b=2' in data
    assert data.count(b'</ol>') == 1 and data.index(b'>One</a>') < data.index(b'Two &amp;')
    url = alloc(4)
    assert cstr(call('_get_bookmark_filename', url)) == path
    assert cstr(u(rd(url, 4))).startswith(b'file://localhost/')
    # Exercise a prefix spanning several blocks and an existing footer.
    files[path] = data = data.replace(b'<ol>', b'<!--' + b'x' * 9000 + b'-->\n<ol>')
    fail_replace = True
    call('_save_bookmark_link', buf('http://example.test/3'), buf('Three'))
    assert alerts and files[path] == data
    alerts.clear()
    call('_remove_bookmark_link', 0, page)
    assert alerts and files[path] == data
    alerts.clear()
    fail_replace = False
    call('_save_bookmark_link', buf('http://example.test/3'), buf('Three'))
    assert not alerts and files[path].startswith(data.split(b'</ol>')[0])
    assert files[path].count(b'<li>') == 3 and files[path].count(b'</ol>') == 1
    call('_remove_bookmark_link', 0, page)
    assert not alerts and b'>One</a>' not in files[path] and b'Two &amp; Three' in files[path]
    assert all(n.endswith(b'.html') for n in files)

print('PASS ALynxPPC bookmark paths, add, append, view, failed rename rollback and delete')
