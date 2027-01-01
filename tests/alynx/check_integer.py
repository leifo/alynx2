"""Host tests for the actual integer helpers in the expanded ALynx 2 tree.
Run with an expanded, patched Lynx tree and optionally a host compiler.
"""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]) / 'src'
cc = sys.argv[2] if len(sys.argv) > 2 else 'cc'
strings = (root / 'LYStrings.c').read_text(encoding='latin1')
progress = (root / 'HTAlert.c').read_text(encoding='latin1')
code = '#include <stdio.h>\n#include <assert.h>\n#include "LYFixed.h"\n'
code += strings[strings.index('int LYdecimal('):strings.index("/*\n * A replacement for 'strsep")]
code += progress[progress.index('static long integer_rate('):progress.index('static const char *sprint_bytes(')]
code += r'''
#include <string.h>
int main(void)
{
    char b[32];
    int v;
    char *end;
    const char *p = "0.5 3 2.5e-6";
    assert(LYscanFixed2(&p, &v) && v == 500000);
    assert(LYscanFixed2(&p, &v) && v == 3000000);
    assert(LYscanFixed2(&p, &v) && v == 2 && !*p);
    assert(!LYscanFixed(" .", &v));
    assert(!LYscanFixed("foo", &v));
    p = "abc";
    assert(!LYscanFixed2(&p, &v) && *p == 'a');
    assert(LYdecimal("12.34e+xyz", &end, 3) == 12340 && *end == 'e');
    assert(LYdecimal(".125;param", &end, 6) == 125000 && *end == ';');
    assert(LYscanFixed("-0.0000009", &v) && v == 0);
    assert(LYscanFixed(" +1.25E+2", &v) && v == 125000000);
    assert(LYscanFixed("0.00000123e2", &v) && v == 123);
    assert(LYscanFixed(".001", &v) && v == 1000);
    assert(LYscanFixed("001.000001", &v) && v == 1000001);
    assert(LYscanFixed("  -1.500", &v) && v == -1500000);
    assert(LYscanFixed("1e-3", &v) && v == 1000);
    assert(LYscanFixed("999", &v) && v == LY_UNIT(999));
    assert(LYscanFixed("1e99999999999999", &v) && v == 2147483647);
    assert(LYscanFixed("1e-99999999999999", &v) && v == 0);
    assert(LYscanMillis("0.001", &v) && v == 1);
    assert(LYscanMillis("1.234", &v) && v == 1234);
    assert(LYscanMillis("1.2349", &v) && v == 1234);
    assert(LYscanMillis("2147483.647", &v) && v == 2147483647);
    assert(LYscanMillis("-2147483.999", &v) && v == -2147483647);
    assert(integer_rate(0,200000) == 0);
    assert(integer_rate(-1,200000) == 0);
    assert(integer_rate(1,0) == 0);
    assert(integer_rate(1,1) == 1000000);
    assert(integer_rate(2000,200000) == 10000);
    assert(integer_rate(2147483647,1) == 2147483647);
    assert(integer_rate(2147483647,1000000) == 2147483647);
    assert(integer_rate(2147483647,10000000000ULL) == 214748);
    small_kib(b,1000); assert(!strcmp(b,"0.98"));
    small_kib(b,1023); assert(!strcmp(b,"1"));
    small_kib(b,1024); assert(!strcmp(b,"1"));
    small_kib(b,1536); assert(!strcmp(b,"1.5"));
    small_kib(b,10239); assert(!strcmp(b,"10"));
    return 0;
}
'''
with tempfile.TemporaryDirectory() as work:
    exe = Path(work) / 'check'
    subprocess.run([cc, '-std=c99', '-Wall', '-Wextra', '-Werror',
                    '-I', str(root), '-x', 'c', '-', '-o', str(exe)], input=code,
                   text=True, check=True)
    subprocess.run([str(exe)], check=True)
print('PASS: fixed point, millisecond delays, rates and KiB display')
