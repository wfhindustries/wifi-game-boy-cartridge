#!/usr/bin/env python3
"""MeshDeck 3000 - Retro cassette deck UI for PiBoy DMG."""

import sys
import os
import math

# Ensure meshdeck/ is on the path when run directly
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import pygame
from config import *
from input_handler import InputHandler
from components.transport import Transport, State
from components.reel import Reel
from components.vu_meter import VUMeter
from components.fake_signal import FakeSignal
from components.tape_counter import TapeCounter
from components.track_info import TrackInfo


class MeshDeck:
    def __init__(self):
        pygame.init()

        # Try fullscreen, fall back to windowed
        flags = pygame.FULLSCREEN | pygame.HWSURFACE | pygame.DOUBLEBUF
        try:
            self.screen = pygame.display.set_mode(
                (SCREEN_WIDTH, SCREEN_HEIGHT), flags)
        except pygame.error:
            self.screen = pygame.display.set_mode(
                (SCREEN_WIDTH, SCREEN_HEIGHT))

        pygame.display.set_caption('MeshDeck 3000')
        pygame.mouse.set_visible(False)
        self.clock = pygame.time.Clock()

        # Components
        self.input = InputHandler()
        self.transport = Transport(PLAYLIST[0]['duration'])
        self.reel_left = Reel(REEL_LEFT_CENTER, is_supply=True)
        self.reel_right = Reel(REEL_RIGHT_CENTER, is_supply=False)
        self.vu_left = VUMeter(VU_LEFT_RECT)
        self.vu_right = VUMeter(VU_RIGHT_RECT)
        self.signal = FakeSignal()
        self.counter = TapeCounter()
        self.track_info = TrackInfo()

        # State
        self.current_track = 0
        self.volume = VOLUME_DEFAULT
        self.volume_display_timer = 0.0
        self.running = True

        # Fonts for labels/header
        self._load_ui_fonts()

        # Pre-render static background
        self.bg_surface = self._render_background()

        # Set initial track
        self._apply_track()

    def _load_ui_fonts(self):
        base = os.path.dirname(os.path.abspath(__file__))
        title_path = os.path.join(base, FONT_TITLE)
        if os.path.exists(title_path):
            self.font_header = pygame.font.Font(title_path, FONT_HEADER_SIZE)
            self.font_label = pygame.font.Font(title_path, FONT_LABEL_SIZE)
        else:
            self.font_header = pygame.font.SysFont(
                'couriernew,courier,monospace', FONT_HEADER_SIZE)
            self.font_label = pygame.font.SysFont(
                'couriernew,courier,monospace', FONT_LABEL_SIZE)

    def _render_background(self):
        """Pre-render the static faceplate background."""
        bg = pygame.Surface((SCREEN_WIDTH, SCREEN_HEIGHT))
        bg.fill(BG_COLOR)

        # Brushed metal texture (subtle horizontal lines)
        for y in range(0, SCREEN_HEIGHT, 2):
            brightness = 28 + (y % 4)
            pygame.draw.line(bg, (brightness, brightness, brightness + 4),
                             (0, y), (SCREEN_WIDTH, y))

        # Top strip
        pygame.draw.rect(bg, FACEPLATE_DARK, (0, 0, SCREEN_WIDTH, 44))
        pygame.draw.line(bg, BEZEL_HIGHLIGHT, (0, 44), (SCREEN_WIDTH, 44))

        # Header text
        header = self.font_header.render('MESHDECK 3000', True, LABEL_COLOR)
        bg.blit(header, (30, HEADER_Y))

        # Badges
        for i, text in enumerate(['STEREO', 'DBX', 'CrO\u2082']):
            bx = SCREEN_WIDTH - 30 - (len(['STEREO', 'DBX', 'CrO\u2082']) - i) * 70
            badge_rect = pygame.Rect(bx, BADGE_Y - 2, 58, 18)
            pygame.draw.rect(bg, BEZEL_COLOR, badge_rect, border_radius=2)
            pygame.draw.rect(bg, BEZEL_HIGHLIGHT, badge_rect, 1, border_radius=2)
            badge_text = self.font_label.render(text, True, VFD_AMBER)
            bt_rect = badge_text.get_rect(center=badge_rect.center)
            bg.blit(badge_text, bt_rect)

        # Cassette window bezel
        cw = pygame.Rect(CASSETTE_WINDOW)
        pygame.draw.rect(bg, BEZEL_SHADOW, cw.inflate(6, 6), border_radius=6)
        pygame.draw.rect(bg, BEZEL_COLOR, cw.inflate(3, 3), 1, border_radius=5)

        # Cassette window interior
        pygame.draw.rect(bg, REEL_WINDOW_BG, cw, border_radius=4)

        # Tape path guides (decorative bumps)
        for gx in [cw.left + 50, cw.right - 50]:
            pygame.draw.circle(bg, BEZEL_COLOR, (gx, cw.bottom - 15), 5)
            pygame.draw.circle(bg, BEZEL_HIGHLIGHT, (gx, cw.bottom - 15), 5, 1)

        # Head assembly in center
        head_x = (REEL_LEFT_CENTER[0] + REEL_RIGHT_CENTER[0]) // 2
        head_y = cw.bottom - 18
        pygame.draw.rect(bg, BEZEL_COLOR,
                         (head_x - 12, head_y - 8, 24, 16), border_radius=2)
        pygame.draw.rect(bg, BEZEL_HIGHLIGHT,
                         (head_x - 12, head_y - 8, 24, 16), 1, border_radius=2)

        # VU meter labels
        vu_l_rect = pygame.Rect(VU_LEFT_RECT)
        vu_r_rect = pygame.Rect(VU_RIGHT_RECT)
        for label_text, rect in [('L', vu_l_rect), ('R', vu_r_rect)]:
            lbl = self.font_label.render(label_text, True, LABEL_COLOR)
            bg.blit(lbl, (rect.centerx - lbl.get_width() // 2, VU_LABEL_Y))

        # Counter label
        counter_lbl = self.font_label.render('COUNTER', True, LABEL_COLOR)
        cr = pygame.Rect(COUNTER_RECT)
        bg.blit(counter_lbl, (cr.centerx - counter_lbl.get_width() // 2,
                              COUNTER_LABEL_Y))

        # Bottom transport area
        pygame.draw.line(bg, BEZEL_HIGHLIGHT,
                         (20, TRANSPORT_Y - 10), (SCREEN_WIDTH - 20, TRANSPORT_Y - 10))

        return bg

    def _apply_track(self):
        track = PLAYLIST[self.current_track]
        self.transport.set_track(track['duration'])
        self.track_info.set_track(track['title'], track['artist'])

    def _next_track(self):
        self.current_track = (self.current_track + 1) % len(PLAYLIST)
        self._apply_track()
        self.transport.handle('play_pause')  # auto-play next

    def run(self):
        while self.running:
            dt = self.clock.tick(FPS) / 1000.0

            # Input
            events = pygame.event.get()
            actions = self.input.process_events(events)

            for action, _ in actions:
                if action == 'quit':
                    self.running = False
                elif action == 'vol_up':
                    self.volume = min(VOLUME_MAX, self.volume + VOLUME_STEP)
                    self.volume_display_timer = VOLUME_DISPLAY_TIME
                elif action == 'vol_down':
                    self.volume = max(VOLUME_MIN, self.volume - VOLUME_STEP)
                    self.volume_display_timer = VOLUME_DISPLAY_TIME
                else:
                    self.transport.handle(action)

            # Update
            track_ended = self.transport.update(dt)
            if track_ended:
                self._next_track()

            self.signal.update(dt, self.transport.is_active)
            level_l, level_r = self.signal.get_levels(self.transport.is_active)
            # Scale by volume
            vol_scale = self.volume / 100.0
            self.vu_left.set_level(level_l * vol_scale)
            self.vu_right.set_level(level_r * vol_scale)
            self.vu_left.update(dt)
            self.vu_right.update(dt)

            speed = self.transport.reel_speed
            progress = self.transport.progress
            self.reel_left.update(dt, speed, progress)
            self.reel_right.update(dt, speed, progress)

            if self.volume_display_timer > 0:
                self.volume_display_timer -= dt

            # Draw
            self.screen.blit(self.bg_surface, (0, 0))
            self._draw_tape_path()
            self.reel_left.draw(self.screen)
            self.reel_right.draw(self.screen)
            self.track_info.draw(self.screen)
            self.vu_left.draw(self.screen)
            self.vu_right.draw(self.screen)
            self.counter.draw(self.screen, self.transport.elapsed)
            self._draw_transport_indicators()

            if self.volume_display_timer > 0:
                self._draw_volume_overlay()

            pygame.display.flip()

        pygame.quit()

    def _draw_tape_path(self):
        """Draw the tape ribbon between reels."""
        cw = pygame.Rect(CASSETTE_WINDOW)
        left_c = REEL_LEFT_CENTER
        right_c = REEL_RIGHT_CENTER

        # Tape path: left reel -> guide -> head -> guide -> right reel
        guide_l = (cw.left + 50, cw.bottom - 15)
        guide_r = (cw.right - 50, cw.bottom - 15)
        head = ((left_c[0] + right_c[0]) // 2, cw.bottom - 18)

        # Draw tape segments
        points = [
            (left_c[0], left_c[1] + int(self.reel_left.tape_radius)),
            guide_l,
            (head[0] - 10, head[1]),
            (head[0] + 10, head[1]),
            guide_r,
            (right_c[0], right_c[1] + int(self.reel_right.tape_radius)),
        ]
        pygame.draw.lines(self.screen, TAPE_PATH_COLOR, False, points, 2)

    def _draw_transport_indicators(self):
        """Draw transport state indicators at bottom."""
        symbols = [
            ('\u25C0\u25C0', State.REWIND),   # <<
            ('\u25B6',       State.PLAYING),   # >
            ('\u2759\u2759', State.PAUSED),    # ||
            ('\u25B6\u25B6', State.FFWD),      # >>
            ('\u25A0',       State.STOPPED),   # stop square
        ]

        total_w = len(symbols) * 80
        start_x = (SCREEN_WIDTH - total_w) // 2

        for i, (sym, state) in enumerate(symbols):
            x = start_x + i * 80 + 40
            active = self.transport.state == state
            color = TRANSPORT_ACTIVE if active else TRANSPORT_INACTIVE

            # Draw indicator box
            box = pygame.Rect(x - 28, TRANSPORT_Y, 56, 28)
            if active:
                pygame.draw.rect(self.screen, (0, 40, 20), box, border_radius=3)
            pygame.draw.rect(self.screen, color, box, 1, border_radius=3)

            text = self.font_label.render(sym, True, color)
            text_rect = text.get_rect(center=box.center)
            self.screen.blit(text, text_rect)

    def _draw_volume_overlay(self):
        """Draw temporary volume display overlay."""
        overlay = pygame.Surface((160, 50), pygame.SRCALPHA)
        overlay.fill((0, 0, 0, 160))

        vol_text = self.font_header.render(f'VOL {self.volume}', True, VFD_AMBER)
        vr = vol_text.get_rect(center=(80, 16))
        overlay.blit(vol_text, vr)

        # Volume bar
        bar_x, bar_y, bar_w, bar_h = 15, 32, 130, 8
        pygame.draw.rect(overlay, (40, 40, 46), (bar_x, bar_y, bar_w, bar_h),
                         border_radius=2)
        fill_w = int(bar_w * self.volume / 100)
        if fill_w > 0:
            pygame.draw.rect(overlay, VFD_AMBER,
                             (bar_x, bar_y, fill_w, bar_h), border_radius=2)

        self.screen.blit(overlay, (SCREEN_WIDTH // 2 - 80, SCREEN_HEIGHT // 2 - 25))


def main():
    app = MeshDeck()
    app.run()


if __name__ == '__main__':
    main()
