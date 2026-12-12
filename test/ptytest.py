#!/usr/bin/env python3
"""Drive uim-fep -u rime in a pty. usage: ptytest.py 'keys' ['keys2' ...]
Each arg is sent as one chunk; \\r etc are interpreted. Prints screen text after each chunk."""
import os, pty, sys, time, re, select

def strip(s):
    s = re.sub(r'\x1b\[[0-9;?]*[A-Za-z]', '', s)
    s = re.sub(r'\x1b[()][0-9A-Za-z]', '', s)
    s = re.sub(r'\x1b[=>78]', '', s)
    return s

def read_all(fd, t=0.6):
    out = b''
    end = time.time() + t
    while time.time() < end:
        r, _, _ = select.select([fd], [], [], 0.05)
        if r:
            try:
                d = os.read(fd, 65536)
            except OSError:
                break
            if not d: break
            out += d
    return out.decode('utf-8', 'replace')

env = dict(os.environ)
env.pop('UIM_FEP_PID', None)
env['TERM'] = 'xterm'
env['LANG'] = 'C.UTF-8'
im = os.environ.get('IM', 'rime')
pid, fd = pty.fork()
if pid == 0:
    import fcntl, termios, struct
    fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack('HHHH', int(os.environ.get('ROWS', 24)), int(os.environ.get('COLS', 80)), 0, 0))
    os.execvpe('uim-fep', ['uim-fep', '-u', im, '-s', 'lastline', '-e', 'cat'], env)
time.sleep(float(os.environ.get('WAIT', '3')))
print('INIT:', repr(strip(read_all(fd, 1))))
for chunk in sys.argv[1:]:
    keys = chunk.encode().decode('unicode_escape').encode('latin1')
    for b in keys:
        os.write(fd, bytes([b])); time.sleep(0.05)
    print('SEND', repr(chunk), '->', repr(strip(read_all(fd))))
os.write(fd, b'\x04'); time.sleep(0.3)
os.kill(pid, 9)
