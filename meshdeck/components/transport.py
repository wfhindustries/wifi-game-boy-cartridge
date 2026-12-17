"""Transport state machine - STOPPED/PLAYING/PAUSED/FFWD/REWIND."""

from enum import Enum, auto


class State(Enum):
    STOPPED = auto()
    PLAYING = auto()
    PAUSED = auto()
    FFWD = auto()
    REWIND = auto()


class Transport:
    def __init__(self, track_duration=234):
        self.state = State.STOPPED
        self.elapsed = 0.0
        self.track_duration = track_duration
        self.progress = 0.0  # 0.0 to 1.0
        self._pre_seek_state = None  # state before FF/REW

    def handle(self, action):
        if action == 'play_pause':
            if self.state == State.STOPPED:
                self.state = State.PLAYING
            elif self.state == State.PLAYING:
                self.state = State.PAUSED
            elif self.state == State.PAUSED:
                self.state = State.PLAYING
            elif self.state in (State.FFWD, State.REWIND):
                self._end_seek()
                self.state = State.PLAYING

        elif action == 'stop':
            self.state = State.STOPPED
            self.elapsed = 0.0
            self.progress = 0.0
            self._pre_seek_state = None

        elif action == 'ffwd_start':
            if self.state != State.STOPPED:
                if self.state not in (State.FFWD, State.REWIND):
                    self._pre_seek_state = self.state
                self.state = State.FFWD

        elif action == 'rewind_start':
            if self.state != State.STOPPED:
                if self.state not in (State.FFWD, State.REWIND):
                    self._pre_seek_state = self.state
                self.state = State.REWIND

        elif action in ('ffwd_stop', 'rewind_stop'):
            if self.state in (State.FFWD, State.REWIND):
                self._end_seek()

    def _end_seek(self):
        self.state = self._pre_seek_state or State.PAUSED
        self._pre_seek_state = None

    def update(self, dt):
        if self.state == State.PLAYING:
            self.elapsed += dt
        elif self.state == State.FFWD:
            self.elapsed += dt * 8.0
        elif self.state == State.REWIND:
            self.elapsed -= dt * 8.0

        self.elapsed = max(0.0, min(self.elapsed, self.track_duration))
        self.progress = self.elapsed / self.track_duration if self.track_duration > 0 else 0.0

        # Auto-stop at end of track
        if self.elapsed >= self.track_duration and self.state == State.PLAYING:
            self.state = State.STOPPED
            self.elapsed = 0.0
            self.progress = 0.0
            return True  # signal track ended
        return False

    def set_track(self, duration):
        self.track_duration = duration
        self.elapsed = 0.0
        self.progress = 0.0
        self.state = State.STOPPED

    @property
    def is_active(self):
        return self.state == State.PLAYING

    @property
    def reel_speed(self):
        if self.state == State.PLAYING:
            return 1.0
        elif self.state == State.FFWD:
            return 6.0
        elif self.state == State.REWIND:
            return -6.0
        return 0.0
