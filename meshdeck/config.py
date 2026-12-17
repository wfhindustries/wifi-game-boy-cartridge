"""MeshDeck 3000 - Configuration constants."""

# Display
SCREEN_WIDTH = 640
SCREEN_HEIGHT = 480
FPS = 30

# Colors - dark hi-fi faceplate aesthetic
BG_COLOR = (28, 28, 32)
FACEPLATE_DARK = (22, 22, 26)
FACEPLATE_LIGHT = (38, 38, 44)
BEZEL_COLOR = (50, 50, 56)
BEZEL_HIGHLIGHT = (70, 70, 78)
BEZEL_SHADOW = (12, 12, 16)

# VFD / display colors
VFD_GREEN = (0, 255, 136)
VFD_GREEN_DIM = (0, 120, 64)
VFD_GREEN_GLOW = (0, 255, 136, 40)
VFD_AMBER = (255, 176, 0)
VFD_AMBER_DIM = (120, 80, 0)
LABEL_COLOR = (140, 140, 150)
LABEL_DIM = (80, 80, 88)

# VU meter LED colors
VU_GREEN = (0, 200, 0)
VU_GREEN_DIM = (0, 50, 0)
VU_YELLOW = (220, 200, 0)
VU_YELLOW_DIM = (55, 50, 0)
VU_RED = (220, 0, 0)
VU_RED_DIM = (55, 0, 0)

# Reel colors
REEL_HUB_COLOR = (60, 60, 66)
REEL_SPOKE_COLOR = (80, 80, 88)
REEL_TAPE_COLOR = (45, 30, 20)
REEL_WINDOW_BG = (15, 12, 10)
TAPE_PATH_COLOR = (50, 35, 25)

# Transport indicator colors
TRANSPORT_ACTIVE = VFD_GREEN
TRANSPORT_INACTIVE = (40, 40, 46)

# Layout - Cassette window
CASSETTE_WINDOW = (30, 55, 580, 160)  # x, y, w, h
REEL_LEFT_CENTER = (170, 130)
REEL_RIGHT_CENTER = (470, 130)
REEL_MAX_RADIUS = 55
REEL_HUB_RADIUS = 18
REEL_MIN_TAPE_RADIUS = 22

# Layout - Track info area
TRACK_INFO_Y = 230
TRACK_LABEL_Y = 222
TRACK_TITLE_Y = 242
TRACK_ARTIST_Y = 268

# Layout - VU meters
VU_LEFT_RECT = (40, 310, 180, 100)  # x, y, w, h
VU_RIGHT_RECT = (230, 310, 180, 100)
VU_SEGMENTS = 12
VU_LABEL_Y = 415

# Layout - Tape counter
COUNTER_RECT = (460, 320, 140, 50)
COUNTER_LABEL_Y = 310

# Layout - Transport controls indicator
TRANSPORT_Y = 435
TRANSPORT_ICONS_X = [120, 220, 320, 420]

# Layout - Header
HEADER_Y = 18
BADGE_Y = 18

# Button mapping - PiBoy DMG joystick indices
# These may need tuning for the actual PiBoy
JOYSTICK_BUTTONS = {
    'a': 0,       # A button -> play/pause
    'b': 1,       # B button -> stop
}

# Keyboard fallbacks
KEY_MAP = {
    'space': 'play_pause',
    'escape': 'stop',
    'left': 'rewind',
    'right': 'ffwd',
    'up': 'vol_up',
    'down': 'vol_down',
}

# Hat (D-pad) mapping: (x, y) tuples
HAT_MAP = {
    (-1, 0): 'rewind',
    (1, 0): 'ffwd',
    (0, 1): 'vol_up',
    (0, -1): 'vol_down',
}

# Fake playlist
PLAYLIST = [
    {'title': 'CHROME SUNSET', 'artist': 'MESHBOY', 'duration': 234},
    {'title': 'NEON DRIFT', 'artist': 'MESHBOY', 'duration': 198},
    {'title': 'PIXEL RAIN', 'artist': 'MESHBOY', 'duration': 267},
    {'title': 'VOLTAGE DREAMS', 'artist': 'MESHBOY', 'duration': 312},
    {'title': 'TAPE HISS LULLABY', 'artist': 'MESHBOY', 'duration': 189},
    {'title': 'SIGNAL GHOST', 'artist': 'MESHBOY', 'duration': 245},
    {'title': 'WIRE MEMORY', 'artist': 'MESHBOY', 'duration': 276},
    {'title': 'STATIC BLOOM', 'artist': 'MESHBOY', 'duration': 221},
]

# Font paths (relative to meshdeck/)
FONT_COUNTER = 'assets/fonts/DSEG7Classic-Bold.ttf'
FONT_TITLE = 'assets/fonts/VCR_OSD_MONO.ttf'
FONT_COUNTER_SIZE = 32
FONT_TITLE_SIZE = 22
FONT_ARTIST_SIZE = 18
FONT_LABEL_SIZE = 12
FONT_HEADER_SIZE = 16

# Volume (visual only)
VOLUME_DEFAULT = 75
VOLUME_MIN = 0
VOLUME_MAX = 100
VOLUME_STEP = 5
VOLUME_DISPLAY_TIME = 1.5  # seconds to show volume overlay
