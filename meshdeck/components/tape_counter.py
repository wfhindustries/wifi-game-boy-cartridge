"""Digital tape counter display (MM:SS)."""

import os
import pygame
from config import (
    VFD_GREEN, VFD_GREEN_DIM, BEZEL_SHADOW,
    FONT_COUNTER, FONT_COUNTER_SIZE, COUNTER_RECT,
)


class TapeCounter:
    def __init__(self):
        self.rect = pygame.Rect(COUNTER_RECT)
        self._font = None
        self._load_font()

    def _load_font(self):
        base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        path = os.path.join(base, FONT_COUNTER)
        if os.path.exists(path):
            self._font = pygame.font.Font(path, FONT_COUNTER_SIZE)
        else:
            # Fallback to monospace
            self._font = pygame.font.SysFont('couriernew,courier,monospace',
                                              FONT_COUNTER_SIZE)

    def draw(self, surface, elapsed):
        minutes = int(elapsed) // 60
        seconds = int(elapsed) % 60
        text = f'{minutes:02d}:{seconds:02d}'

        # Background bezel
        pygame.draw.rect(surface, BEZEL_SHADOW, self.rect, border_radius=4)
        inner = self.rect.inflate(-4, -4)
        pygame.draw.rect(surface, (8, 8, 10), inner, border_radius=3)

        # Dim placeholder "88:88" for LCD ghost effect
        ghost = self._font.render('88:88', True, VFD_GREEN_DIM)
        ghost_rect = ghost.get_rect(center=self.rect.center)
        surface.blit(ghost, ghost_rect)

        # Active digits
        rendered = self._font.render(text, True, VFD_GREEN)
        text_rect = rendered.get_rect(center=self.rect.center)
        surface.blit(rendered, text_rect)
