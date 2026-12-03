# Homelab status for Tessera

[Deutsche Anleitung](README.de.md)

Display selected Home Assistant Uptime Kuma and NUT entities. A 2×2 tile shows the overall status and the most important problem; larger tiles list individual checks in severity order where space allows. No commands, network requests or credentials are used by the plugin.

## Set up

**Install from GitHub:** In Tessera, open **Plugins → Add with a link**, paste `https://github.com/Jabbada-x/tessera-homelab-ampel`, select your screen and build/install the firmware. Then add the tile in **Layout** and select its entities (step 3 below). This is a test build, not a catalog listing.

**Local alternative:**

1. Extract the `homelab_ampel` folder into Home Assistant's `/config/tessera-plugins/`. The final path is `/config/tessera-plugins/homelab_ampel/tessera-plugin.yaml`.
2. In Tessera, choose a screen and add **Homelab status** under Plugins (local plugins have the **Test** label). Build and install the firmware. Then add the **Homelab status** tile under Layout.
3. Pick one or more monitor or UPS status entities. Only selected checks affect the overall result. For the official Uptime Kuma integration, choose each monitor's **Status** sensor (`sensor.*`, `up`/`down`), not its container status or latency. A connectivity binary sensor (`on`/`off`) is also supported. `pending` and `maintenance` are neutral, not healthy. Use NUT's raw **Status data** sensor (`OL`, `OB`, `LB`), not its friendly status description.

Internet, Proxmox and NAS offline are critical. Paperless offline and UPS on battery are warnings. NUT low battery or less than 300 seconds left **while on battery** is critical. Unknown or unavailable states are gray unless another check has an active warning or fault. Optional UPS charge and runtime supplement the raw status.

Set the desired check interval and retry policy in Kuma. The optional Kuma heartbeat accepts Unix seconds from a source that records successful Kuma queries; after 180 seconds without a valid heartbeat, the Kuma rows show no data. Leave it empty unless you have that source. Do not select a local HA timer or use the latest entity state-change time as a substitute. When the display loses HA itself, Tessera's connection warning applies; the tile cannot act as an independent HA monitor.

## Preview

![2×2 warning on the Guition simulator](docs/vorschau-guition-2x2.png)

## Validate

Run `bash tests/run.sh` to test state interpretation and severity ordering. The Tessera catalog checker and preview bench can use this folder directly. A physical display test is required before rollout.
