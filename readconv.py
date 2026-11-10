import numpy as np
import matplotlib.pyplot as plt

samples = np.fromfile("", dtype=np.int16)

i_samples = samples[0::2]
q_samples = samples[1::2]

n_samples = len(i_samples)



time = np.linspace(0, n_samples-1, n_samples)

plt.plot(time, i_samples, color="red")
plt.plot(time, q_samples, color="blue")

plt.show()