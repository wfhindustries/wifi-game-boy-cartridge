"""Spinning tape reel with pre-cached rotation frames."""

import math
import pygame
from config import (
    REEL_HUB_COLOR, REEL_SPOKE_COLOR, REEL_TAPE_COLOR,
    REEL_MAX_RADIUS, REEL_HUB_RADIUS, REEL_MIN_TAPE_RADIUS,
    REEL_WINDOW_BG,
)

NUM_FRAMES = 72  # 5-degree steps
NUM_SPOKES = 3


class Reel:
    def __init__(self, center, is_supply=True):
        self.center = center
        self.is_supply = is_supply
        self.angle = 0.0  # radians
        self.tape_radius = REEL_MAX_RADIUS if is_supply else REEL_MIN_TAPE_RADIUS
        self._cache = {}  # keyed by quantized tape_radius
        self._build_cache(self.tape_radius)

    def _build_cache(self, tape_r):
        """Pre-render rotation frames for a given tape radius."""
        tape_r_int = int(tape_r)
        if tape_r_int in self._cache:
            return
        size = (REEL_MAX_RADIUS + 4) * 2
        frames = []
        for i in range(NUM_FRAMES):
            angle = i * (2 * math.pi / NUM_FRAMES)
            surf = pygame.Surface((size, size), pygame.SRCALPHA)
            cx, cy = size // 2, size // 2

            # Tape spool (brown ring)
            if tape_r_int > REEL_HUB_RADIUS + 2:
                pygame.draw.circle(surf, REEL_TAPE_COLOR, (cx, cy), tape_r_int)

            # Hub (dark metal circle)
            pygame.draw.circle(surf, REEL_HUB_COLOR, (cx, cy), REEL_HUB_RADIUS)

            # Center hole
            pygame.draw.circle(surf, REEL_WINDOW_BG, (cx, cy), 5)

            # Spokes
            for s in range(NUM_SPOKES):
                spoke_angle = angle + s * (2 * math.pi / NUM_SPOKES)
                x1 = cx + int(6 * math.cos(spoke_angle))
                y1 = cy + int(6 * math.sin(spoke_angle))
                x2 = cx + int((REEL_HUB_RADIUS - 2) * math.cos(spoke_angle))
                y2 = cy + int((REEL_HUB_RADIUS - 2) * math.sin(spoke_angle))
                pygame.draw.line(surf, REEL_SPOKE_COLOR, (x1, y1), (x2, y2), 3)

            # Hub rim highlight
            pygame.draw.circle(surf, REEL_SPOKE_COLOR, (cx, cy), REEL_HUB_RADIUS, 2)

            frames.append(surf)
        self._cache[tape_r_int] = frames

    def update(self, dt, reel_speed, progress):
        """Update angle and tape radius based on transport state."""
        # Supply reel shrinks as tape plays, take-up grows
        tape_range = REEL_MAX_RADIUS - REEL_MIN_TAPE_RADIUS
        if self.is_supply:
            self.tape_radius = REEL_MAX_RADIUS - progress * tape_range
        else:
            self.tape_radius = REEL_MIN_TAPE_RADIUS + progress * tape_range

        # Angular velocity inversely proportional to tape radius
        # (outer tape = slower rotation for same linear tape speed)
        if self.tape_radius > 0 and reel_speed != 0:
            angular_v = reel_speed * (REEL_MAX_RADIUS / self.tape_radius) * 2.0
            self.angle += angular_v * dt
            self.angle %= 2 * math.pi

        # Ensure cache exists for current radius
        self._build_cache(self.tape_radius)

    def draw(self, surface):
        tape_r_int = int(self.tape_radius)
        if tape_r_int not in self._cache:
            self._build_cache(tape_r_int)

        frames = self._cache[tape_r_int]
        frame_idx = int((self.angle / (2 * math.pi)) * NUM_FRAMES) % NUM_FRAMES
        sprite = frames[frame_idx]

        rect = sprite.get_rect(center=self.center)
        surface.blit(sprite, rect)
