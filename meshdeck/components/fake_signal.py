"""Fake audio level generator for VU meters."""

import math
import random


class FakeSignal:
    def __init__(self):
        self.time = 0.0
        self._beat_freq_l = 1.8   # Hz
        self._beat_freq_r = 2.1   # Hz - slightly offset for stereo feel
        self._drift_freq = 0.15   # slow volume drift

    def update(self, dt, is_playing):
        if is_playing:
            self.time += dt

    def get_levels(self, is_playing):
        if not is_playing:
            return 0.0, 0.0

        t = self.time

        # Base beat pulse (sine wave)
        beat_l = (math.sin(2 * math.pi * self._beat_freq_l * t) + 1) * 0.3
        beat_r = (math.sin(2 * math.pi * self._beat_freq_r * t) + 1) * 0.3

        # Sub-beat accent (faster harmonic)
        accent_l = (math.sin(2 * math.pi * 3.7 * t) + 1) * 0.1
        accent_r = (math.sin(2 * math.pi * 4.1 * t) + 1) * 0.1

        # Slow drift (overall volume envelope)
        drift = (math.sin(2 * math.pi * self._drift_freq * t) + 1) * 0.15 + 0.4

        # Gaussian noise for texture
        noise_l = random.gauss(0, 0.05)
        noise_r = random.gauss(0, 0.05)

        level_l = (beat_l + accent_l + noise_l) * drift
        level_r = (beat_r + accent_r + noise_r) * drift

        return max(0.0, min(1.0, level_l)), max(0.0, min(1.0, level_r))
