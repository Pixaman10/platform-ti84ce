# platform-ti84ce

A minimal original oblique-3D platformer demo for the TI-84 Plus CE.

This is a small hardware prototype, not a Super Mario 64 port. It uses original code and simple placeholder shapes.

## Demo

- Move with the Left and Right arrow keys.
- Jump with Up or 2nd.
- Reach the yellow goal at the end of the platform sequence.
- Press Enter after winning to restart.
- Press Clear to exit.

Falling into a gap resets the player to the starting platform.

## Build

Install the CE C/C++ Toolchain and make sure `cedev-config` is on your `PATH`, then run:

```sh
make
```

The calculator program is written to `bin/PLATFORM.8xp`. Transfer it to a TI-84 Plus CE and run it as a program.

## Verification

The demo is compiled with CE C/C++ Toolchain v15.0. Testing on physical calculator hardware is still required.
