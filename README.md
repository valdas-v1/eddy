<div align="center">

<img src="docs/eddy.png" alt="Eddy, a red swirl with eyes" width="128">

# Eddy

**One scroll direction for your trackpad, another for your mouse.**

</div>

https://github.com/user-attachments/assets/0fc31c72-d50e-470d-bf8c-a475ebe15aa5

macOS has a single scroll direction for every device. Eddy gives the trackpad and the mouse one each, and does two more
things while he is there:

- **Drag with a mouse button.** Hold the forward button and pull left or right to change Spaces, up for Mission Control,
  down for the windows of the current app. A plain click still works as before. To use another button, press it over
  Eddy's window. While this is on, drags with that button go to Eddy and not to the app under the pointer.
- **Fast snapping.** A window dragged to the edge of the screen snaps at once, without the short wait macOS adds.

Both can be switched off. There is no menu bar icon: open Eddy to change something, then close the window and he keeps
working in the background.

He works with mice that have a normal scroll wheel. A Magic Mouse scrolls like a trackpad, so it follows the trackpad's
direction.

<div align="center">

<img src="docs/window.png" alt="Eddy's window, with a scroll direction for the trackpad and one for the mouse, and switches for fast snapping, the forward button and starting at login" width="560">

</div>

## Install

1. [Download Eddy](https://github.com/valdas-v1/eddy/releases/latest/download/Eddy.dmg) and open the file.
2. Drag Eddy into Applications.
3. Open Eddy. His window shows how to allow him under Privacy & Security > Accessibility.
4. Switch on Start at login, so he is there after a restart too.

Eddy needs macOS 15 or newer on Apple Silicon.

He doesn't check for new versions himself. To hear about them, choose Watch > Custom > Releases at the top of this page.
To update, quit Eddy and drag the new version into Applications.

### Why he needs the permission

macOS asks for it because Eddy changes scroll events and presses Control and an arrow key for you. He listens to
scrolling, the extra mouse buttons and the left button, and looks up where a dragged window is. He does not listen to
the keyboard, and there is no code in him that uses the network. The list of events is in `run()` in [`main.blood`](main.blood).

### Uninstall

Switch off Start at login, press Quit Eddy, take him off the list under Privacy & Security > Accessibility, and delete the
app. `defaults delete lt.muninas.eddy` removes his settings.

## How light he is

[LinearMouse](https://github.com/linearmouse/linearmouse) is the app Eddy replaced for me. It does far more: settings per
app and per device, scrolling speed, updates and more. If you need any of that, use it. This is what the difference costs:

<img src="docs/numbers.svg" alt="Eddy uses 2.2 MB of memory in the background and LinearMouse 26.7 MB. The download is 0.27 MB against 7.1 MB, the size on disk 0.47 MB against 17 MB, and the CPU time per trackpad scroll event 117 against 272 microseconds." width="640">

<details>
<summary>All the numbers</summary>

| | Eddy 0.1.0 | LinearMouse 0.14.0 |
|---|---|---|
| Memory in the background | 2.2 MB | 26.7 MB |
| Download | 0.27 MB | 7.1 MB |
| Size on disk | 0.47 MB | 17 MB |
| CPU time per trackpad scroll event | 117 µs | 272 µs |
| CPU time per mouse wheel event | 115 µs | 292 µs |
| CPU time per key release | 0 | 314 µs |
| CPU time while idle | 0 | 0.7 ms per second |

</details>

Measured on 25 December 2026 on a MacBook Air M4 with macOS 27.0, one app at a time, with the same simulated input from
[`bench/bench.c`](bench/bench.c). Both apps reversed one device and had a side button to drag with. LinearMouse also runs
on Intel Macs, which is 4.7 of its 17 MB on disk. Eddy's window takes about 15 MB more while it is open.

## Good to know

- Eddy tells the two apart by how they scroll: smoothly is the trackpad, in steps is the mouse. A mouse whose own
  software makes it scroll smoothly counts as a trackpad too.
- Dragging with a button uses the standard macOS shortcuts, Control and the arrow keys. If you changed or switched those
  off in System Settings, it does nothing or something else.
- Fast snapping speeds up the snapping built into macOS, so that has to be on in System Settings > Desktop & Dock. Between
  two displays the normal wait stays.

## Build him yourself

Eddy is written in [Blood](https://github.com/anomalyco/blood). [Install Blood](https://github.com/anomalyco/blood#get-started)
first, then:

```sh
git clone https://github.com/valdas-v1/eddy
cd eddy
./install
```

This builds Eddy into the Applications folder, replacing the one there, and opens him. Without a Developer ID
certificate, macOS may want the Accessibility permission again after every rebuild.

[`main.blood`](main.blood) is the part that runs in the background, [`window.blood`](window.blood) is the window. Run
`blood check`, `blood test` and `blood lint` after a change. Keep only one copy of Eddy on your Mac: two confuse macOS
about which one to start at login.

## License

Free to use, also at work. You can change Eddy and share your version, as long as you don't make money from it and you
keep the notice that names the author. The full terms are in [LICENSE.md](LICENSE.md): PolyForm Noncommercial 1.0.0, plus
a permission to use the app at work. That is not an open source license, because it doesn't allow selling.
