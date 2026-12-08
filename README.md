# Portal 1 VR

An experimental virtual reality mod for the **portal 1**, bringing tracked headset movement, motion-controller aiming, portal firing, object interaction and thumbstick locomotion to the original Direct3D 9 build.

**Current build:** v1.0.0| **Platform:** Windows (32-bit game) | **VR runtime:** SteamVR / OpenVR | **Development headset that was tested on** Oculus Rift CV1 with Touch controllers

> This is an unofficial, experimental mod. It requires your own portal 1 steam version. the game itself is not included.

## Features

- Independent 6DoF headset tracking, recentering and horizon stabilization.
- Freely movable right-hand portal gun with an optional invisible-arm material patch.
- Controller-directed portal firing and a moving aiming reticle.
- Blue portal and optional green recolor of the orange portal.
- Left-thumbstick walking and strafing, right-thumbstick 45° snap turning.
- Object pickup, dropping, interaction and experimental motion-controlled carrying.
- Jumping and hold-to-crouch using thumbstick clicks.
- Experimental stereoscopic rendering with a live mono fallback to avoid frozen frames.
- Configurable gun reach, tracking, controls and rendering.

## VR controls

<p align="center">
  <img src="assets/vr-controls.png" alt="Portal 2 2009 VR controller keybinds: left stick movement and jump; right trigger green portal, grip blue portal, B interact, right stick snap turn and crouch." width="650">
</p>

| Controller | Input | Action |
| --- | --- | --- |
| Left | Thumbstick | Walk / strafe |
| Left | Thumbstick click (L3) | Jump |
| Right | Trigger | Fire green portal (orange without the recolor) |
| Right | Grip | Fire blue portal |
| Right | B | Grab / drop / interact |
| Right | Thumbstick left / right | 45° snap turn |
| Right | Thumbstick click (R3) | Hold to crouch; release to stand |
| Right | Physical movement | Aim portal gun / move held object |
| Headset | Physical movement | Independent camera tracking |
| Keyboard | F8 | Recenter VR |

Return the right thumbstick to its center between snap turns. Clicking either stick does not replace its normal movement function. Mouse-look can be disabled with the included configuration.

1.extract bin and portal folder inside your portal 1 game folder 
2.start the game trough steam and it will launch automatically steamvr with the game in it
3.start the new game

- [Gistix / portal2vr](https://github.com/Gistix/portal2vr) — original Portal 2 VR project and reference for this prototype adaptation.
- [Valve / OpenVR](https://github.com/ValveSoftware/openvr) — VR runtime interface; see `Documentation/OpenVR-LICENSE.txt` for the bundled library license.
- Valve — Portal 2 and the Source engine.

This independent fan project is not affiliated with or endorsed by Valve or Meta. Original game assets and binaries are not included. The custom mod's distribution license is not specified here; consult the repository owner before redistributing or reusing it.
