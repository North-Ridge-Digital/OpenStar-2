"""MoViz commands of the i2 controller against `videlicet serve`, on a real VideoFrame scene.

VizMoViz.ExecuteLoadCommands sends `<scene>*TREE*<ref>*FUNCTION*MoViz*ClipURI SET <path>` and
VizMovie.SchedulePlayback sends `<scene>*TREE*<path>*FUNCTION*MoViz*ButtonPlayFromStart INVOKE`; the container
path 1/1/1/1/1/2/2/2/1/1/1 is the `path` of the Movie element in VideoFrame16x9_SceneLayout.xml.

usage: python viz_moviz_probe.py [scene] [port]   (serve the HD pool first)
"""
import socket
import sys

scene = sys.argv[1] if len(sys.argv) > 1 else 'domestic/Azul/Main/VideoFrame16x9'
port = int(sys.argv[2]) if len(sys.argv) > 2 else 6100
tree = 'SCENE*%s*TREE*1/1/1/1/1/2/2/2/1/1/1*FUNCTION*MoViz*' % scene
sock = socket.create_connection(('127.0.0.1', port), timeout=60)
number = 0


def send(text):
    global number
    number += 1
    sock.sendall(('%d %s\0' % (number, text)).encode())
    data = b''
    while not data.endswith(b'\0'):
        data += sock.recv(65536)
    return data.rstrip(b'\0').decode('utf-8', 'replace')


def show(text):
    answer = send(text)
    print('%-90s -> %s' % (text[len('SCENE*' + scene + '*TREE*'):] if text.startswith('SCENE*' + scene + '*TREE') else text, answer))
    return answer


show('MAIN SWITCH_EXTERNAL')
show('SCENE*%s LOAD' % scene)
show(tree + 'ClipURI GET')
show(tree + 'ClipURI SET E:\\TWC\\I2\\Movies\\clip_one.wmv')
show(tree + 'ClipURI GET')
for button in ('ButtonPlayFromStart', 'ButtonPlay', 'ButtonPause', 'ButtonStop', 'ButtonRewind', 'ButtonLoad', 'ButtonEject', 'ButtonClear'):
    show(tree + button + ' INVOKE')
show(tree + 'AutoPlay INVOKE')
show('SCENE*%s*TREE*1/1/1/1/1/2/2/2/1/1/1*FUNCTION*GeoPolygonManager*Rebuild INVOKE' % scene)
show('SCENE*%s CLOSE' % scene)
sock.close()
