# GeoPulse – Technische Spezifikation

**Revision:** 0.2
**Status:** Entwurf
**Zielplattform:** PC/GEOS / Basebox

## 1. Update-API

### Endpoints

- PC/GEOS: `https://service.bluewaysw.de/pcgeos/update/latest?channel=XYZ`
- Basebox: `https://service.bluewaysw.de/pcgeos-basebox/update/latest?channel=XYZ`

### JSON-Datenstruktur

| Feld | Bedeutung |
|---|---|
| `channel` | Update-Kanal |
| `versionTag` | Versionsbezeichnung |
| `url` | Download-Adresse |
| `hash` | Prüfsumme des Archivs |

PC/GEOS und Basebox werden unabhängig voneinander auf Updates geprüft.

## 2. PC/GEOS-Distributionsstruktur

Beispiel anhand des EC-Pakets:

```text
ENSEMBLE/
├── SETUP.BAT
└── FREEGEOS/
    └── 600BETA1/
        ├── GSETUP.EXE
        ├── GSETUP.BAT
        ├── GACT.BAT
        ├── GINST.BAT
        ├── BOOT/
        │   ├── GFS.IMG
        │   └── NETEC.INI
        └── SETUP/
            ├── INSTALL/
            └── ACTIVATE/
                ├── VERSION.TXT
                └── ...
```

### Aktivierung

Der vorhandene GSetup-Update-Mechanismus wird wiederverwendet:

- Neue Version unter `FREEGEOS/` entpacken.
- `SETUP.BAT` auf das neue Versionsverzeichnis ausrichten.
- `UPDATE.TXT` im Ensemble-Hauptverzeichnis erstellen.
- Beim nächsten Start wird die Installationsphase übersprungen.
- Die Aktivierungsphase wird durchgeführt.
- Die benötigten Bootstrap-Dateien und die GFS-Konfiguration werden aktualisiert.
- `UPDATE.TXT` wird anschließend entfernt.

GeoPulse implementiert keinen eigenen GEOS-Installationsmechanismus.

Die genaue NC-Paketstruktur ist noch zu verifizieren.

## 3. Basebox-Distributionsstruktur

```text
ENSEMBLE/
└── BASEBOX/
    └── BLD285/
        ├── binmac/
        ├── binl64/
        ├── binrpi64/
        └── binnt64/
```

| Verzeichnis | Plattform |
|---|---|
| `binmac` | macOS |
| `binl64` | Linux |
| `binrpi64` | Raspberry Pi |
| `binnt64` | Windows |

Die neue Basebox-Version wird in einem eigenen versionierten Verzeichnis abgelegt.

### Aktivierung

Der vorhandene Aktivierungsmechanismus aus `pcgeos-packaging` wird wiederverwendet.

GeoPulse bereitet folgende Dateien vor:

```text
ENSEMBLE/
├── UPDATE.TXT
└── BASEBOX/
    ├── ensemble-run.sh.update
    └── ensemble-run.cmd.update
```

In beiden vorbereiteten Launchern wird `BASEBOX_BUILD` auf das neue Versionsverzeichnis ausgerichtet.

Beim nächsten Start übernehmen `ensemble.sh` beziehungsweise `ensemble.cmd` die vorbereiteten Launcher.

Die plattformspezifische Auswahl der Basebox-Binaries verbleibt in den vorhandenen Launchern.

## 4. Update-Ablauf

1. Aktivierte Versionen ermitteln.
2. Update-Endpunkte abfragen.
3. Verfügbare Updates anzeigen.
4. Ausgewählte ZIP-Archive herunterladen.
5. Prüfsummen überprüfen.
6. Archivstrukturen validieren.
7. Neue Versionen entpacken, ohne bestehende Versionen zu überschreiben.
8. Versionsmetadaten für die Aktivierung vorbereiten.
9. `SETUP.BAT` beziehungsweise Basebox-Launcher vorbereiten.
10. `UPDATE.TXT` erstellen.
11. Benutzer über den erforderlichen Neustart informieren.

### Grundsätze

- PC/GEOS und Basebox sind unabhängig aktualisierbar.
- Bestehende Versionen bleiben zunächst erhalten.
- Benutzerdaten und individuelle Einstellungen dürfen nicht überschrieben werden.
- Die Aktivierung wird erst nach erfolgreicher Validierung und Extraktion vorbereitet.
- `UPDATE.TXT` wird erst nach erfolgreicher Vorbereitung aller ausgewählten Updates erstellt.
- Ein automatischer Rollback-Mechanismus ist noch nicht spezifiziert.

## 5. Anwendungsarchitektur

### PulseCheck.geo

Minimalistische Autostart-Anwendung:

- Start über `execOnStartup`.
- Startet GeoPulse mit einem speziellen Startparameter.
- Beendet sich unmittelbar.
- Keine eigene Benutzeroberfläche.
- Keine eigene Update-Logik.
- Keine eigene Netzwerkkommunikation.

### GeoPulse.geo

Enthält die vollständige Update-Logik und Benutzeroberfläche.

| Verhalten | Automatischer Start | Manueller Start |
|---|---|---|
| Benutzeroberfläche | Zunächst unsichtbar | Sofort sichtbar |
| Updateprüfung | Automatisch | Auf Benutzerwunsch |
| Kein Update | Beenden | Geöffnet bleiben |
| Update verfügbar | UI öffnen | Ergebnis anzeigen |
| Netzwerkfehler | Still beenden | Fehlermeldung anzeigen |

### Architekturprinzipien

- Keine Codeduplikation.
- Keine zusätzliche gemeinsame Library erforderlich.
- Möglichst keine Änderungen am GEOS-System.
- Wiederverwendung vorhandener Installations- und Aktivierungsmechanismen.

Der technische Mechanismus zur Übergabe des Startparameters ist noch festzulegen. `ALB_extraData` ist ein möglicher Kandidat.

## 6. Ermittlung der laufenden Versionen

### Stand der Quellen

- Die Paket-Launcher wählen zuerst Basebox. Sie bilden den Pfad zur ausführbaren Datei aus `BASEBOX_BUILD` und dem Pfad für die Host-Plattform. Eine Vorgabe aus der Host-Umgebung hat Vorrang vor dem Standardwert im Launcher. Danach startet Basebox im DOS-Gast `SETUP.BAT` und `LOADER.EXE`. Bei einem Start unter DOS oder DOSEMU kann das gleiche PC/GEOS ohne Basebox laufen.
- `SETUP.BAT` wählt das Verzeichnis für GSetup. Bei einer bestehenden Installation ohne Update-Marker und mit vorhandener `GFS.INI` aktiviert GSetup diese Auswahl nicht erneut. Der MegaFile-Treiber liest beim Start den Pfad zum GFS-Abbild aus dem Eintrag `[gfs] file`. Deshalb kann das geladene PC/GEOS aus einem anderen Verzeichnis stammen als das in `SETUP.BAT` gewählte.
- `GACT.BAT` kopiert `SETUP/ACTIVATE/VERSION.TXT` ins Ensemble-Hauptverzeichnis. Der generierte Kopierbefehl steht vor dem Schreiben von `GFS.INI`. Wenn dieser letzte Schritt fehlschlägt, kann die Versionsdatei bereits die neue PC/GEOS-Version melden.
- `Tools/build/build/var.pl` verwendet den DOS-Verzeichnisnamen aus der Build-Variable `versionTag` für die Zeile `PC/GEOS Build`. Es entfernt ein führendes `BLD`. Dieser Wert kann vom Release-Tag der Update-API abweichen.
- `pack-ensemble.sh:add_basebox_version` ergänzt die PC/GEOS-Aktivierungsdatei um die Buildnummer aus dem mitgelieferten Basebox-Verzeichnis. Die Zeile beschreibt das Paket zum Zeitpunkt der Paketierung. Die aktuelle Funktion verwendet bei `^BLD([0-9]+)$` korrekt `BASH_REMATCH[1]`. Der frühere Test `Tests/version.pl` wurde aus dem Packaging-Repository entfernt.
- `HostIfDetect(HIF_API_HOST)` prüft die Basebox-Kennung und liefert die Version der Host-Schnittstelle. Dieser Rückgabewert enthält keine Basebox-Buildnummer.

### Vorschlag für GeoPulse

- PC/GEOS: Die Release-Metadaten bei der Erstellung in das GFS-Abbild aufnehmen. GeoPulse liest sie direkt vom gemounteten GFS-Laufwerk. So liest GeoPulse die Identität des geladenen Systems auch bei einem Start unter DOS oder DOSEMU. Für ältere Abbilder ohne Metadaten bleibt die Versionsanzeige aus `VERSION.TXT` möglich. Ohne bestätigte Identität der laufenden Version wird kein PC/GEOS-Update angeboten.
- Basebox: Den effektiven Build der aktuellen Sitzung aus den Paket-Launchern übergeben. Beide Launcher setzen vor `LOADER.EXE` eine DOS-Umgebungsvariable. Jeder Start muss dazu seine eigenen Startdaten verwenden. GeoPulse liest die Variable mit `SysGetDosEnvironment` und prüft mit `HostIfDetect`, ob die Basebox-Schnittstelle verfügbar ist. GeoPulse bietet ein Basebox-Update nur für einen vom Paket verwalteten Start mit gültiger Buildkennung an. Bei einer externen Basebox oder einer Host-Vorgabe, welche die Launcher-Aktualisierung umgeht, entfällt das Basebox-Update. Die PC/GEOS-Prüfung bleibt unabhängig möglich.
- `ENSEMBLE/VERSION.TXT` als Anzeige für Menschen behandeln. Die Prüfung verwendet die Identität jeder laufenden Komponente. Damit beeinflusst das Kopieren der Datei bei einem PC/GEOS-Update die Basebox-Prüfung nicht.

### Vorschlag für den Versionsvergleich

- Die Update-API und die lokalen Metadaten erhalten je Komponente dieselbe numerische Buildnummer. Die API behält den vollständigen `versionTag` für die Anzeige. Paketverzeichnisse wie `600BETA1` oder `BLD285` dienen der Auswahl von Dateien.
- GeoPulse bietet nur eine höhere Buildnummer für dieselbe Komponente, denselben Kanal und dieselbe Variante an. Das setzt voraus, dass die Veröffentlichung die Buildnummern innerhalb dieser Auswahl in aufsteigender Reihenfolge vergibt. Gleiche oder kleinere Werte lösen kein Update aus. Bei fehlenden oder ungültigen Werten bleibt die betroffene Version unbekannt. Die Regeln für einen Kanalwechsel sind offen.

## 7. Offene technische Fragen

- Format und Ablage der Build-Metadaten im GFS-Abbild.
- Übergabe der Basebox-Buildkennung an die aktuelle DOS-Sitzung.
- Verbindliche Buildnummer und Reihenfolge in der Update-API.
- Ermittlung der Update-Channels.
- Unterscheidung zwischen EC, NC und Sprachvarianten.
- Zugriff auf das physische Ensemble-Hauptverzeichnis aus GEOS.
- Übergabe des Startparameters an GeoPulse.
- Wiederverwendung vorhandener HTTPS-Funktionen.
- Wiederverwendung vorhandener JSON-Parser.
- Wiederverwendung vorhandener ZIP-Dekompression.
- Hash-Algorithmus und vorhandene Implementierung.
- Dateirechte auf Unix-Plattformen.
- Fehlerbehandlung und Wiederherstellung.
- Gleichzeitiger Start mehrerer GeoPulse-Instanzen.
- Verhalten beim Wechsel des Update-Channels.
- Aufräumen nicht mehr benötigter Systemversionen.

## 8. Relevante Repositories

- `bluewaysw/pcgeos`
- `bluewaysw/pcgeos-basebox`
- `bluewaysw/pcgeos-packaging`

## 9. Revisionshistorie

**0.1**
- Grundarchitektur
- Update-API
- Distributionsstrukturen
- Update-Ablauf

**0.2**
- Vorhandenen Basebox-Aktivierungsmechanismus dokumentiert.
- Zentrale Versionsverwaltung über `VERSION.TXT` identifiziert.
- Packaging-Bug identifiziert.
- Konsistenzproblem bei isolierten Updates identifiziert.
- Offene technische Fragen aufgenommen.