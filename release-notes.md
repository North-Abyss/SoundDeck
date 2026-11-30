# SoundDeck v1.0.0

We are excited to ship **SoundDeck v1.0.0**, a lightweight native **C11 + PipeWire + GTK3** audio router, multi-output millisecond delay synchronizer, CLI, and profile daemon built to complement `qpwgraph` across modern Linux distributions.

### Routing, Precision Sliders & Collapsible Drawers
* **Apps & Routing (Tab 1):** Per-stream output selector, mute toggles, `0–150%` sliders with `100%` / `150%` snap detents, **`Ctrl` + drag/scroll** `5%` precision steps, smooth page scrolling, and collapsible **Outputs** and **Microphones & Inputs** drawers.
* **Loopback / Feedback Routing:** Route individual playback streams (`pw-link` by port ID) or microphones (`module-loopback`) to an additional output sink.

### Echo-Free Multi-Output Delay Sync
* **Virtual Combine Bus (`pw-loopback --delay`):** Play audio simultaneously across **2+ outputs** (e.g., Built-in Speakers + Bluetooth headphones) with independent `0–500 ms` delay sliders (`Ctrl` snaps `25 ms`) so faster wired speakers stay in sync with Bluetooth.
* **Automatic Stream Migration & Teardown:** Moves active playback streams onto `sounddeck_multi_out` on enable and cleans up virtual sinks/links on disable or daemon exit.

### Color-Coded Grid, Preferences & Audio Protection
* **List & Color-Coded Grid Views:** Toggle anytime between full-width List cards and compact vertical **Grid** tiles (`GtkFlowBox`).
* **Tinted Alpha-Blend Cards & Assignable Colors:** Choose **Tinted Fill + Strong Outline** or **Left Accent Stripe**, and assign custom colors (`Auto`, `Blue`, `Purple`, `Green`, `Amber`, `Red`, `Teal`) per speaker or mic — inherited automatically by routed app streams.
* **Prevent Notification Volume Ducking:** One-click WirePlumber guard (`wpctl settings linking.role-based.duck-level 1.0`) stops Firefox/system alerts from dimming playback audio.
* **Priority Fallback & Scene Profiles:** Ranked fallback speaker list and 1-click saved profiles with optional Bluetooth hotplug auto-apply (`~/.config/sounddeck/profiles.json`).

### Multi-Distro Packages
* **Debian / Ubuntu / Pop!_OS / Mint:** Install `sounddeck_1.0.0_amd64.deb` (`sudo apt install ./sounddeck_1.0.0_amd64.deb`)
* **Fedora / RHEL / openSUSE:** Install `sounddeck-1.0.0-1.x86_64.rpm` (`sudo dnf install ./sounddeck-1.0.0-1.x86_64.rpm`)
* **Arch / Other PipeWire Distros:** Extract `sounddeck-1.0.0-Linux.tar.gz` or build from source via `cmake`
* **Verify Checksums:** Compare against `SHA256SUMS.txt`
