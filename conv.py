import numpy as np
import matplotlib.pyplot as plt

data = np.fromfile("build/filtred_rx.pcm", dtype=np.int16)

i_filt = data[0::2]
q_filt = data[1::2]

n_samples = min(1000000, len(i_filt))

plt.figure(figsize=(12, 4))
plt.plot(i_filt[:n_samples], color="blue", linewidth=1.5, label="I(t) после свертки")
plt.plot(q_filt[:n_samples], color="red", linewidth=1.5, label="Q(t) после свертки")

plt.xlabel("Отсчеты")
plt.ylabel("Амплитуда")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()