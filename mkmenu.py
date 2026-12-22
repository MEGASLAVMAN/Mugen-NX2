# Gera data/menu.sff (SFF v2, PNG32) a partir das telas do Main_Menu.sff do pacote.
import io, os, struct, sys
from PIL import Image, ImageDraw, ImageFont
src, outp, prev = sys.argv[1], sys.argv[2], sys.argv[3]   # pasta com os .pam, saida, png de conferencia
EN = len(sys.argv) > 4 and sys.argv[4] == 'en'            # menu_en.sff
def load(p):
    b = open(p, 'rb').read(); i = b.index(b'ENDHDR\n') + 7
    h = dict(l.split(' ', 1) for l in b[:i].decode().split('\n') if ' ' in l)
    return Image.frombytes('RGBA', (int(h['WIDTH']), int(h['HEIGHT'])), b[i:])
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
B = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def overlay(S=2):
    o = Image.new('RGBA', (1280 * S, 720 * S), (0, 0, 0, 0)); d = ImageDraw.Draw(o)
    P = lambda pts: [(x * S, y * S) for x, y in pts]
    # faixa do nome (cobre o logo do pacote)
    d.polygon(P([(800, 556), (1280, 556), (1280, 720), (740, 720)]), fill=(16, 18, 40, 255))
    d.line(P([(1280, 556), (800, 556), (740, 720)]), fill=(214, 150, 40, 255), width=5 * S)
    d.text((1020 * S, 622 * S), 'MUGEN-NX2', font=ImageFont.truetype(F, 66 * S), anchor='mm', fill=(255, 255, 255, 255), stroke_width=4 * S, stroke_fill=(40, 60, 200, 255))
    d.text((1020 * S, 680 * S), 'SWITCH 2', font=ImageFont.truetype(F, 28 * S), anchor='mm', fill=(255, 200, 60, 255))
    # comandos do Switch 2 (cobre W A S D / P / ESC)
    d.rounded_rectangle(P([(226, 570), (594, 700)]), radius=16 * S, fill=(16, 18, 40, 255), outline=(214, 150, 40, 255), width=3 * S)
    W = (255, 255, 255, 255); K = (16, 18, 40, 255)
    # analogico
    cx, cy = 298, 620
    d.ellipse(P([(cx - 30, cy - 30), (cx + 30, cy + 30)]), outline=W, width=3 * S)
    d.ellipse(P([(cx - 15, cy - 15), (cx + 15, cy + 15)]), fill=W)
    d.text((cx * S, cy * S), 'L', font=ImageFont.truetype(B, 18 * S), anchor='mm', fill=K)
    for tri in ([(cx - 5, cy - 34), (cx + 5, cy - 34), (cx, cy - 42)], [(cx - 5, cy + 34), (cx + 5, cy + 34), (cx, cy + 42)],
                [(cx - 34, cy - 5), (cx - 34, cy + 5), (cx - 42, cy)], [(cx + 34, cy - 5), (cx + 34, cy + 5), (cx + 42, cy)]):
        d.polygon(P(tri), fill=W)
    for x, letter in ((420, 'A'), (532, 'B')):
        d.ellipse(P([(x - 28, cy - 28), (x + 28, cy + 28)]), fill=W)
        d.text((x * S, cy * S), letter, font=ImageFont.truetype(B, 34 * S), anchor='mm', fill=K)
    for x, t in ((298, 'CONTROLS' if EN else 'COMANDOS'), (420, 'CONFIRM' if EN else 'CONFIRMAR'), (532, 'BACK' if EN else 'VOLTAR')):
        d.text((x * S, 678 * S), t, font=ImageFont.truetype(F, 16 * S), anchor='mm', fill=W)
    return o.resize((1280, 720), Image.LANCZOS)
ov = overlay(); imgs = []
for c in (65, 68, 70, 66, 69, 71, 72):   # arcade, survival, watch, versus, treino, options, exit
    im = load(os.path.join(src, 'm_0_%d.pam' % c)); bg = Image.new('RGBA', im.size, (0, 0, 0, 255)); bg.alpha_composite(im); bg.alpha_composite(ov); imgs.append(bg)
data = []
for im in imgs:
    s = io.BytesIO(); im.save(s, 'PNG'); data.append(struct.pack('<I', 1280 * 720 * 4) + s.getvalue())
sofs = 512; lofs = sofs + 28 * len(data)
nodes = b''; ofs = 0
for i, b in enumerate(data):
    nodes += struct.pack('<HHHHhhHBBIIHH', 0, i, 1280, 720, 0, 0, 0, 12, 32, ofs, len(b), 0, 0); ofs += len(b)
h = bytearray(512); h[:12] = b'ElecbyteSpr\0'; h[12:16] = bytes([0, 1, 0, 2])
struct.pack_into('<IIIIIIII', h, 36, sofs, len(data), sofs, 0, lofs, ofs, lofs + ofs, 0)
open(outp, 'wb').write(bytes(h) + nodes + b''.join(data))
imgs[0].convert('RGB').save(prev)
print('ok', os.path.getsize(outp))
