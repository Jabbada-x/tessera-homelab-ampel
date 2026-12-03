# Homelab-Ampel für Tessera

Die 2×2-Kachel zeigt den Gesamtzustand und das wichtigste Problem. Auf größeren Kacheln stehen die einzelnen Prüfungen, Störungen zuerst. Das Plugin liest nur Home-Assistant-Entitäten. Es greift weder direkt auf Kuma zu noch schaltet es Geräte.

## Installation

**Über GitHub:** Öffne in Tessera **Plugins → Mit einem Link hinzufügen** und füge `https://github.com/Jabbada-x/tessera-homelab-ampel` ein. Füge das Plugin dem Display hinzu, baue/installiere die Firmware und wähle anschließend im **Layout** die Kachel und ihre Entitäten (Schritt 3). Das Plugin erscheint als Testversion, nicht im offiziellen Katalog.

**Alternativ lokal:**

1. Entpacke den Ordner `homelab_ampel` in Home Assistant unter `/config/tessera-plugins/`. Prüfe, dass `/config/tessera-plugins/homelab_ampel/tessera-plugin.yaml` vorhanden ist.
2. Wähle in Tessera ein Display aus. Füge unter **Plugins** die lokale **Homelab-Ampel** hinzu (Kennzeichnung **Test**) und erstelle/installiere die Firmware. Platziere danach unter **Layout** die Kachel **Homelab-Ampel**.
3. Wähle die vorhandenen Entitäten. Nicht belegte Felder werden ignoriert. Für den Einstieg reicht eine einzelne Kuma- oder USV-Entität.

| Kachelfeld | Home-Assistant-Entität |
| --- | --- |
| Internet, Proxmox, NAS, Paperless | Jeweils der **Statussensor** des Kuma-Monitors (`sensor.*_status`, `up` = erreichbar). Ein Konnektivitäts-Binärsensor mit `on` / `off` geht ebenfalls. Nicht den LXC-Status oder die Antwortzeit wählen. |
| USV | NUT-**Statusdaten** deiner USV. Verwendet die Kürzel `OL`, `OB` und `LB`. Nicht den ausgeschriebenen NUT-Status wählen. |
| USV-Akku / USV-Restlaufzeit | Optional die NUT-Sensoren für Akkustand und Restlaufzeit. Restlaufzeit in Sekunden, Minuten oder Stunden. |
| Kuma-Zeitstempel | Optional. Unix-Sekunden der letzten **erfolgreichen Kuma-Abfrage**. Leer lassen, bis eine solche Quelle eingerichtet ist. |

**Grün:** Alle gewählten Prüfungen sind OK. **Gelb:** Paperless ist offline oder die USV läuft auf Akku. **Rot:** Internet, Proxmox oder NAS ist offline, NUT meldet niedrigen Akkustand, oder die USV läuft auf Akku und hat weniger als fünf Minuten Restlaufzeit. **Grau:** Gewählte Prüfdaten fehlen, oder Kuma meldet `pending` bzw. `maintenance`. Eine Warnung oder Störung eines anderen Monitors bleibt sichtbar.

## Vorschau

![2×2-Warnung im Guition-Simulator](docs/vorschau-guition-2x2.png)

## Hinweise zum Test

- Prüfintervall und Wiederholungen stellst du in Kuma ein, nicht in der Kachel. So wird derselbe Fehler nicht zweimal gefiltert.
- Ohne echten Kuma-Zeitstempel behandelt die Kachel `unknown` und `unavailable` als fehlend, kann aber stehen gebliebene Werte nicht erkennen. Mit Zeitstempel werden nach 180 Sekunden die Kuma-Einträge grau; NUT wird weiter separat ausgewertet. Ein HA-Zeitgeber ohne Kuma-Abfrage ist dafür ungeeignet.
- Die Kachel erkennt keinen eigenständigen HA-Ausfall. Bei Verbindungsverlust gilt der Tessera-Hinweis **HA not connected**. Für einen unabhängigen Alarm brauchst du einen separaten Monitor.
- Starte mit 2×2 auf dem 4″-Display. Teste eine gesunde Entität, einen vorübergehend nicht erreichbaren Test-Monitor und eine fehlende Entität. Prüfe danach auf 7″ und 10″ die größeren Layouts in beiden Farbschemata. Lass deine produktive USV für diesen Anzeigetest am Netz.
