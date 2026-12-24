"""Replay the FUNCTION commands a recorded controller session sent for chosen scenes against `videlicet serve`.

The recorded transcript (renders/*/controller-transcript.jsonl, written by i2_rendercontrol_replay.py, a port of
TWC.RenderController) holds every command block. For each named scene this sends `SCENE*<scene> LOAD`, then the
recorded untimed commands that address that scene (in recorded order, renumbered), and prints the answer of every
FUNCTION ... INVOKE / GET / SET so the current build can be compared with the answers recorded back then.

usage: python viz_recorded_function_replay.py <transcript.jsonl> <scene> [<scene> ...] [--port 6100]
Start `videlicet serve <pool> --bind-localhost --port 6100 ...` first (and stop it afterwards).
"""
import json
import re
import socket
import sys

args = sys.argv[1:]
port = 6100
if '--port' in args:
    i = args.index('--port')
    port = int(args[i + 1])
    del args[i:i + 2]
transcript, scenes = args[0], args[1:]

commands = []
for line in open(transcript, encoding='utf-8'):
    d = json.loads(line)
    if d.get('k') == '>':
        commands += [c for c in d['x'].split('\0') if c]


def untimed(c):
    c = re.sub(r'^-?\d+ ', '', c)
    return None if re.match(r'^[TFV][\d:;.]+ ', c) else c


sock = socket.create_connection(('127.0.0.1', port), timeout=60)
number = 100


def send(text):
    global number
    number += 1
    sock.sendall(('%d %s\0' % (number, text)).encode('utf-8'))
    data = b''
    while not data.endswith(b'\0'):
        chunk = sock.recv(65536)
        if not chunk:
            break
        data += chunk
    return data.rstrip(b'\0').decode('utf-8', 'replace')


print(send('MAIN SWITCH_EXTERNAL')[:80])
summary = {}
for scene in scenes:
    print('== load', scene, '->', send('SCENE*%s LOAD' % scene)[:80])
    for c in commands:
        body = untimed(c)
        if not body or 'SCENE*%s*' % scene not in body or 'FUNCTION' not in body:
            continue
        answer = send(body)
        m = re.search(r'FUNCTION\*([^*]+)\*(\S+(?: \S+)?) (INVOKE|SET|GET)', body)
        key = (m.group(1), m.group(2).split(' ')[0], m.group(3)) if m else ('?', body[:60], '?')
        ok = not answer.split(' ', 1)[-1].startswith('ERROR')
        summary.setdefault(key, [0, 0, set()])
        summary[key][0 if ok else 1] += 1
        if not ok:
            summary[key][2].add(answer[answer.find(' : ') + 3:][:100] if ' : ' in answer else answer[:100])
    send('SCENE*%s CLOSE' % scene)
print('\nplugin\tparameter\tverb\tok\terror\tfirst error')
for key, (ok, bad, errs) in sorted(summary.items()):
    print('%s\t%s\t%s\t%d\t%d\t%s' % (key[0], key[1], key[2], ok, bad, ' | '.join(sorted(errs))[:160]))
sock.close()
