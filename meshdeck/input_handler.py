"""Input handler - joystick + keyboard abstraction."""

import pygame
from config import JOYSTICK_BUTTONS, HAT_MAP


class InputHandler:
    def __init__(self):
        pygame.joystick.init()
        self.joystick = None
        if pygame.joystick.get_count() > 0:
            self.joystick = pygame.joystick.Joystick(0)
            self.joystick.init()
        self._held_actions = set()  # track held directional inputs

    def process_events(self, events):
        """Process events, return list of (action, pressed) tuples."""
        actions = []

        for event in events:
            if event.type == pygame.QUIT:
                actions.append(('quit', True))

            # Keyboard
            elif event.type == pygame.KEYDOWN:
                action = self._key_to_action(event.key)
                if action:
                    if action in ('rewind', 'ffwd'):
                        actions.append((action + '_start', True))
                        self._held_actions.add(action)
                    else:
                        actions.append((action, True))

            elif event.type == pygame.KEYUP:
                action = self._key_to_action(event.key)
                if action and action in ('rewind', 'ffwd'):
                    if action in self._held_actions:
                        self._held_actions.discard(action)
                        actions.append((action + '_stop', True))

            # Joystick buttons
            elif event.type == pygame.JOYBUTTONDOWN:
                action = self._joy_button_to_action(event.button)
                if action:
                    actions.append((action, True))

            # D-pad (hat)
            elif event.type == pygame.JOYHATMOTION:
                hat = event.value
                # Release any held hat actions
                for held in list(self._held_actions):
                    if held in ('rewind', 'ffwd'):
                        self._held_actions.discard(held)
                        actions.append((held + '_stop', True))

                if hat in HAT_MAP:
                    action = HAT_MAP[hat]
                    if action in ('rewind', 'ffwd'):
                        actions.append((action + '_start', True))
                        self._held_actions.add(action)
                    else:
                        actions.append((action, True))

        return actions

    def _key_to_action(self, key):
        mapping = {
            pygame.K_SPACE: 'play_pause',
            pygame.K_ESCAPE: 'stop',
            pygame.K_LEFT: 'rewind',
            pygame.K_RIGHT: 'ffwd',
            pygame.K_UP: 'vol_up',
            pygame.K_DOWN: 'vol_down',
        }
        return mapping.get(key)

    def _joy_button_to_action(self, button):
        if button == JOYSTICK_BUTTONS['a']:
            return 'play_pause'
        elif button == JOYSTICK_BUTTONS['b']:
            return 'stop'
        return None
