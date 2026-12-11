import numpy as np
from scipy.io import wavfile

FS, data = wavfile.read("inputdata.wav")

data = ((data - np.mean(data)) * np.hamming(len(data)))
R0 = np.dot(data, data)
Rk = np.array([np.dot(data[:-k], data[k:]) for k in range(20, 161)])
max_k = Rk.argmax() + 20

lag = 0.0
if Rk[max_k - 20] > 0:
    lag = float(max_k)
    corr_norm = Rk[max_k - 20] / R0
    if 0 < (max_k - 20) < (len(Rk) - 1):
        l, c, r = Rk[(max_k - 20 - 1):(max_k - 20 + 2)]
        denom = 2 * (l - (2 * c) + r)
        if denom < 0:
            lag += (l - r) / denom

print(f"Zpoždění: {lag:.3f} samples")
print(f"Perioda: {1000 * lag / FS:.3f} ms")
print(f"Kmitočet: {FS / lag if lag else 0:.3f} Hz")
print(f"Normalizovaná hodnota korelace: {FS / lag if lag else 0:.3f} Hz")
