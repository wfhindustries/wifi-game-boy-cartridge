"""LED bar graph VU meters with ballistic response and peak hold."""

import pygame
from config import (
    VU_GREEN, VU_GREEN_DIM, VU_YELLOW, VU_YELLOW_DIM,
    VU_RED, VU_RED_DIM, VU_SEGMENTS, BEZEL_SHADOW,
)

ATTACK_SPEED = 12.0   # segments per second (fast attack)
DECAY_SPEED = 3.0     # segments per second (slow decay)
PEAK_HOLD_TIME = 1.0  # seconds before peak starts falling
PEAK_DECAY_SPEED = 2.0

# Segment color mapping: index -> (lit_color, dim_color)
def _seg_colors(i):
    if i < 8:
        return VU_GREEN, VU_GREEN_DIM
    elif i < 10:
        return VU_YELLOW, VU_YELLOW_DIM
    else:
        return VU_RED, VU_RED_DIM


class VUMeter:
    def __init__(self, rect):
        self.rect = pygame.Rect(rect)
        self.level = 0.0        # current displayed level (0-1)
        self.peak = 0.0         # peak hold position (0-1)
        self.peak_timer = 0.0   # time since peak was set
        self._target = 0.0

    def set_level(self, value):
        self._target = max(0.0, min(1.0, value))

    def update(self, dt):
        # Ballistic response
        if self._target > self.level:
            self.level += ATTACK_SPEED * dt / VU_SEGMENTS
            if self.level > self._target:
                self.level = self._target
        else:
            self.level -= DECAY_SPEED * dt / VU_SEGMENTS
            if self.level < self._target:
                self.level = self._target
        self.level = max(0.0, min(1.0, self.level))

        # Peak hold
        if self.level > self.peak:
            self.peak = self.level
            self.peak_timer = 0.0
        else:
            self.peak_timer += dt
            if self.peak_timer > PEAK_HOLD_TIME:
                self.peak -= PEAK_DECAY_SPEED * dt / VU_SEGMENTS
                if self.peak < self.level:
                    self.peak = self.level

    def draw(self, surface):
        x, y, w, h = self.rect
        seg_gap = 3
        seg_h = (h - (VU_SEGMENTS + 1) * seg_gap) // VU_SEGMENTS
        seg_w = w - 8

        # Background bezel
        pygame.draw.rect(surface, BEZEL_SHADOW, self.rect, border_radius=3)

        lit_count = int(self.level * VU_SEGMENTS)
        peak_seg = int(self.peak * VU_SEGMENTS)

        for i in range(VU_SEGMENTS):
            seg_y = y + h - seg_gap - (i + 1) * (seg_h + seg_gap)
            seg_x = x + 4
            lit_col, dim_col = _seg_colors(i)

            if i < lit_count:
                color = lit_col
            elif i == peak_seg and self.peak > 0.01:
                color = lit_col
            else:
                color = dim_col

            pygame.draw.rect(surface, color, (seg_x, seg_y, seg_w, seg_h),
                             border_radius=1)
