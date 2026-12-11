import numpy as np
from scipy.io import wavfile

N = 768
FS, data = wavfile.read("inputdata.wav")
OFFSET = (len(data) - N) // 2
data = data[OFFSET:OFFSET + N]

data = ((data - np.mean(data)) * np.hamming(len(data)))
R0 = np.dot(data, data)
Rk = np.array([np.dot(data[:-k], data[k:]) for k in range(20, 161)])
max_k = Rk.argmax() + 20

lag = 0
corr_norm = 0
if Rk[max_k - 20] > 0:
    lag = float(max_k)
    peak = Rk[max_k - 20]
    if 0 < (max_k - 20) < (len(Rk) - 1):
        l, c, r = Rk[(max_k - 20 - 1):(max_k - 20 + 2)]
        curve = (l - c) + (r - c)
        if curve < 0:
            delta = (l - r) / (2 * curve)
            lag += delta
            peak = c + ((r - l) * delta) / 4
    corr_norm = peak / R0

print(f"""Zpoždění:                           {lag:.3f} vzorků
Perioda:                            {1000 * lag / FS:.3f} ms
Kmitočet:                           {FS / lag if lag else 0:.3f} Hz
Normalizovaná hodnota autokorelace: {corr_norm:.3f}""")
