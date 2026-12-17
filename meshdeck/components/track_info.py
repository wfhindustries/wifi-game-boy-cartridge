"""Track title and artist display with VFD glow effect."""

import os
import pygame
from config import (
    VFD_GREEN, VFD_GREEN_DIM, LABEL_COLOR,
    FONT_TITLE, FONT_TITLE_SIZE, FONT_ARTIST_SIZE, FONT_LABEL_SIZE,
    TRACK_LABEL_Y, TRACK_TITLE_Y, TRACK_ARTIST_Y,
    SCREEN_WIDTH,
)


class TrackInfo:
    def __init__(self):
        self._title_font = None
        self._artist_font = None
        self._label_font = None
        self._load_fonts()
        self.title = ''
        self.artist = ''

    def _load_fonts(self):
        base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        path = os.path.join(base, FONT_TITLE)
        if os.path.exists(path):
            self._title_font = pygame.font.Font(path, FONT_TITLE_SIZE)
            self._artist_font = pygame.font.Font(path, FONT_ARTIST_SIZE)
            self._label_font = pygame.font.Font(path, FONT_LABEL_SIZE)
        else:
            self._title_font = pygame.font.SysFont('couriernew,courier,monospace',
                                                    FONT_TITLE_SIZE)
            self._artist_font = pygame.font.SysFont('couriernew,courier,monospace',
                                                     FONT_ARTIST_SIZE)
            self._label_font = pygame.font.SysFont('couriernew,courier,monospace',
                                                    FONT_LABEL_SIZE)

    def set_track(self, title, artist):
        self.title = title
        self.artist = artist

    def draw(self, surface):
        x_center = SCREEN_WIDTH // 2

        # "NOW PLAYING" label
        label = self._label_font.render('NOW PLAYING', True, LABEL_COLOR)
        label_rect = label.get_rect(center=(x_center, TRACK_LABEL_Y))
        surface.blit(label, label_rect)

        # Title with VFD glow
        if self.title:
            self._draw_glow_text(surface, self._title_font, self.title,
                                 x_center, TRACK_TITLE_Y)

        # Artist
        if self.artist:
            artist_surf = self._artist_font.render(self.artist, True, VFD_GREEN_DIM)
            artist_rect = artist_surf.get_rect(center=(x_center, TRACK_ARTIST_Y))
            surface.blit(artist_surf, artist_rect)

    def _draw_glow_text(self, surface, font, text, cx, cy):
        # Glow layer: slightly larger, blurred via alpha
        glow_color = (0, 255, 136)
        glow_surf = font.render(text, True, glow_color)
        # Scale up slightly for bloom
        gw, gh = glow_surf.get_size()
        glow_big = pygame.transform.smoothscale(glow_surf,
                                                 (int(gw * 1.08), int(gh * 1.15)))
        glow_big.set_alpha(50)
        glow_rect = glow_big.get_rect(center=(cx, cy))
        surface.blit(glow_big, glow_rect)

        # Crisp text on top
        text_surf = font.render(text, True, VFD_GREEN)
        text_rect = text_surf.get_rect(center=(cx, cy))
        surface.blit(text_surf, text_rect)
