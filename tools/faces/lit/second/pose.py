from grip import *
from scenes import spot
import math
Fo, C = 900, (480, 344)
def clasp_hand(S, wrist, elbow, Fo, C, s=1.0):
    y, z = A(.93, .24, .24), A(.30, .10, -.95); M = frame(y, z); long = 1.16; f = [(3, 34, 44, 24), (-1, 40, 38, 22), (-7, 46, 40, 22), (-16, 42, 36, 20)]
    o, _ = bend(*f[0], 0, long); tip = o[-1]; R = 31; c = tip + A(31, -11, -2); D = A([1,0,0],[0,1,0],[0,0,-1]) @ M; th = thumb_on(c + A(14, -30, 0), (-.3, .9, .2), long, [(c, R + 6)], start=(35, 25, 60, 15, 10))
    h = hand(S, f, th, slim=.96, long=long, nail=1.1, arm=D.T @ (elbow - wrist) / s); w = place(S, 0, M, wrist, s); return w, h, c, R
if __name__ == '__main__':
    S = Solid(); w, h, c, R = clasp_hand(S, spot(290, 560, 560, Fo, C), spot(90, 800, 700, Fo, C), Fo, C); S.group(4); S.add('E', w(c), frame(A(0,1,0), A(0,0,1)), (R, R, 6), 0); clay(S, Fo, C, 'clay.png', k=1)
