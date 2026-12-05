# GeoPulse – Technische Spezifikation

**Revision:** 0.2
**Status:** Entwurf
**Zielplattform:** PC/GEOS / Basebox

## 1. Update-API

### Endpoints

- PC/GEOS: `https://service.bluewaysw.de/pcgeos/update/latest?channel=stable&language=DE`
- Basebox: `https://service.bluewaysw.de/pcgeos-basebox/update/latest?channel=stable`

### JSON-Datenstruktur für GeoPulse

| Feld | Bedeutung |
|---|---|
| `channel` | Update-Kanal (`stable`, `release` oder `nightly`) |
| `versionTag` | Online verfügbarer Release-Tag |
| `url` | Download-Adresse |
| `hash` | Prüfsumme des Archivs |

GeoPulse kann PC/GEOS auch ohne Basebox prüfen und aktualisieren. Der PC/GEOS-Endpunkt liefert die JSON-Metadaten für das Sprachpaket aus dem optionalen GET-Parameter `language`. Die gültigen Werte sind `EN` und `DE`. Fehlt der Parameter, verwendet der Endpunkt `EN`. GeoPulse fragt nach Basebox-Updates nur bei einem vom Paket verwalteten Basebox-Start.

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

In beiden vorbereiteten Launchern wird `BASEBOX_BUILD` auf das neue Versionsverzeichnis ausgerichtet. GeoPulse legt den Release-Tag im neuen Verzeichnis ab, bevor es die Launcher für die Aktivierung vorbereitet.

Beim nächsten Start übernehmen `ensemble.sh` beziehungsweise `ensemble.cmd` die vorbereiteten Launcher.

Die plattformspezifische Auswahl der Basebox-Binaries verbleibt in den vorhandenen Launchern.

## 4. Update-Ablauf

1. Aktivierte Versionen ermitteln.
2. Update-Endpunkte abfragen.
3. Für jede geprüfte Komponente den aktiven und den online verfügbaren Release-Tag anzeigen.
4. Passende ZIP-Archive aus früheren Sitzungen prüfen. Nach Klick auf „Download“ nur fehlende Archive für die ausgewählten Komponenten herunterladen.
5. Prüfsummen und Archivstrukturen prüfen. Geprüfte Archive im lokalen Download-Verzeichnis von GeoPulse ablegen. Wenn alle ausgewählten Archive bereit sind, „Installieren“ anbieten.
6. Nach Klick auf „Installieren“ die neuen Versionen entpacken, ohne bestehende Versionen zu überschreiben.
7. Release-Tags der ausgewählten Pakete für die Aktivierung übernehmen.
8. `SETUP.BAT` beziehungsweise Basebox-Launcher vorbereiten.
9. `UPDATE.TXT` erstellen.
10. Benutzer informieren, wie sie das Update beim nächsten Start aktivieren.

### Downloads wiederverwenden

- GeoPulse speichert vollständige und geprüfte Archive in einem lokalen Download-Verzeichnis. Zu jedem Archiv speichert es Komponente, Kanal, Variante, Release-Tag und Prüfsumme. Zur PC/GEOS-Variante gehört die Paketsprache. Die Archive bleiben nach dem Schließen von GeoPulse für eine spätere Installation verfügbar.
- Bei einer neuen Update-Prüfung liest GeoPulse die aktuellen Metadaten vom Server. Ein vorhandenes Archiv ist direkt installierbar, wenn Komponente, Kanal, Variante und Release-Tag übereinstimmen und das Archiv die aktuelle Prüfsumme und die Strukturprüfung erfüllt. Die Abfrage der Metadaten lädt das Archiv nicht erneut herunter.
- Wenn der Server für die Komponente einen anderen Tag oder eine andere Prüfsumme liefert, braucht GeoPulse das entsprechende Archiv. Ist der Server nicht erreichbar, bleiben vorhandene Archive erhalten. GeoPulse bietet die Installation an, sobald es die aktuellen Metadaten bestätigen kann.
- GeoPulse kennzeichnet laufende Downloads als unvollständig. Erst nach vollständigem Download und erfolgreicher Prüfung ist ein Archiv bereit. Schlägt ein Download oder die Prüfung fehl, bleiben die bereits geprüften Archive anderer Komponenten verfügbar. Beim nächsten Klick auf „Download“ lädt GeoPulse nur die noch fehlenden Archive.

### Start nach einem Update

- Der interne GEOS-Neustart lädt den Loader direkt. Zur Aktivierung eines Updates muss der Benutzer PC/GEOS ganz beenden und den normalen Startweg erneut ausführen.
- Wenn GeoPulse Basebox erkennt, fordert es den Benutzer auf, die Basebox-Sitzung zu beenden und vom Host aus neu zu starten. Beim mitgelieferten Paket übernimmt `ensemble.sh` oder `ensemble.cmd` zuerst ausstehende Basebox-Launcher. Danach startet Basebox im DOS-Gast `SETUP.BAT` und den GEOS-Loader.
- Bei einem Start ohne erkannte Basebox-Schnittstelle fordert GeoPulse den Benutzer auf, PC/GEOS zu beenden und `SETUP.BAT` vor dem nächsten Start des GEOS-Loaders auszuführen.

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
| Keine bestätigte Tag-Abweichung | Beenden | Ergebnis anzeigen |
| Mindestens ein Tag weicht ab | UI öffnen und beide Tags anzeigen | Beide Tags anzeigen |
| Netzwerkfehler | Still beenden | Fehlermeldung anzeigen |

### Entwurf der Benutzeroberfläche

- Direkt oberhalb der Tabelle mit den Release-Tags steht die Abrollliste „Kanal“ mit den Einträgen `stable`, `release` und `nightly`. Die Liste zeigt im geschlossenen Zustand den gewählten Kanal. Die Auswahl gilt für beide Update-Endpunkte. GeoPulse speichert sie als Benutzereinstellung und verwendet sie auch beim automatischen Start. Die Vorgabe beim ersten Start ist `stable`.
- Ein Kanalwechsel setzt die Kontrollkästchen zurück und startet eine neue Prüfung. Die Spalte „Server“ zeigt nur Ergebnisse für den gewählten Kanal. Vorhandene Downloads bleiben gespeichert. GeoPulse kann sie erst wiederverwenden, wenn sie zu den Metadaten des gewählten Kanals passen.
- Die Übersicht hat zwei Zeilen. Die Zeilen sind mit „PC/GEOS“ und „Basebox“ beschriftet. „Lokal“ zeigt den aktiven Tag. „Server“ zeigt den online verfügbaren Tag.
- In der Spalte „Update?“ steht pro Zeile ein Kontrollkästchen. Beim Öffnen sind beide Kontrollkästchen leer. Der Nutzer kann eine Zeile auswählen, wenn beide Tags bekannt sind, die Tags sich unterscheiden und GeoPulse die Komponente aktualisieren kann.
- Unter der Übersicht steht eine Schaltfläche. Sie zeigt „Download“, solange für die aktuelle Auswahl noch Archive fehlen oder geprüft werden müssen. Ohne Auswahl ist sie deaktiviert. Während Download und Installation bleiben Kanalauswahl, Kontrollkästchen und Schaltfläche gesperrt.
- Die Übersicht zeigt für jede betroffene Komponente den Downloadstatus. Bei einem Fehler nennt sie die Komponente und den Grund. Der Nutzer kann die fehlenden Archive erneut laden oder die fehlgeschlagene Komponente abwählen.
- Sobald alle ausgewählten Archive geprüft vorliegen, zeigt die Schaltfläche „Installieren“. Das gilt auch für passende Archive aus einer früheren Sitzung. Ändert sich die Auswahl, richtet sich die Schaltfläche nach den Archiven der aktuellen Auswahl. Der Klick auf „Installieren“ startet das Entpacken und bereitet die Aktivierung beim nächsten Start vor.

### Architekturprinzipien

- Keine Codeduplikation.
- Keine zusätzliche gemeinsame Library erforderlich.
- Vorhandene GEOS-Schnittstellen verwenden. Änderungen am Kernel sind ausgeschlossen.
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
- Die beschreibbare Benutzerdatei `GEOS.INI` oder `GEOSEC.INI` verweist auf `GFS.INI`. GSetup setzt dort die Pfade zum GFS-Abbild und zum mitgelieferten `BOOT/NET.INI` oder `BOOT/NETEC.INI`. Der bestehende Eintrag `[system] version = 4.100` in `NET.INI` ist ein Festwert. Der Kernel verwendet ihn bei der Berechnung der CPU-Geschwindigkeit.

### Laufzeitumgebung erkennen

- GeoPulse muss zwischen einem Start in Basebox und einem Start ohne Basebox unterscheiden. Es ruft dazu `HostIfDetect(HIF_API_HOST)` auf. Die Funktion prüft die Basebox-Kennung. Ein Wert größer als null bestätigt eine Basebox-Sitzung, auch ohne Startdaten des Paket-Launchers.
- Bei einem Rückgabewert von null verwendet GeoPulse den DOS-Ablauf. Das gilt für direktes DOS und DOSEMU. Eine Basebox ohne verfügbare HostIF-Schnittstelle kann GeoPulse auf diesem Weg nicht erkennen.
- Die Startdaten des Paket-Launchers enthalten den Basebox-Release-Tag. Die Erkennung der Laufzeitumgebung kommt ohne diese Daten aus.

### PC/GEOS-Release-Tag

- `Tools/build/product/bbxensem/Scripts/buildbbx.pl` ermittelt den Release-Tag vor dem Aufruf von `gbuild`. Vorrang hat die Umgebungsvariable `GEOS_RELEASE_TAG`. Fehlt sie, verwendet das Skript einen Fallback aus den Release-Metadaten des zu paketierenden PC/GEOS-Builds.
- `buildbbx.pl` gibt den Tag an die bestehende INI-Vorlage weiter. Im Paket steht er als `versionTag` unter `[pcgeosBuild]` in `BOOT/NET.INI` (NC) beziehungsweise `BOOT/NETEC.INI` (EC). Der Wert entspricht dem `versionTag` des PC/GEOS-Endpunkts. Die Build-Variable `versionTag` im bisherigen Produktskript bezeichnet weiterhin den DOS-Verzeichnisnamen.
- GeoPulse liest den Tag aus der Factory-INI im BOOT-Verzeichnis des geladenen Pakets. `GFS.INI` wählt das GFS-Abbild und die Factory-INI für dieses Paket aus. Ein Eintrag in der Benutzer-INI darf den Tag für den Vergleich nicht überschreiben.

### PC/GEOS-Paketsprache

- Die Build-Konfiguration gibt die Paketsprache zusammen mit dem Release-Tag an. `buildbbx.pl` gibt beide Werte an die INI-Vorlage weiter. In `BOOT/NET.INI` oder `BOOT/NETEC.INI` stehen sie als `languageTag` und `versionTag` im Abschnitt `[pcgeosBuild]`. Der `languageTag` ist `EN` für Englisch oder `DE` für Deutsch. Die Einstellung für die Sprache der Oberfläche oder der Rechtschreibprüfung bestimmt die Paketsprache nicht.
- GeoPulse liest `languageTag` aus der Factory-INI des geladenen Pakets und verwendet den Wert als Parameter `language` in der GET-Anfrage an den PC/GEOS-Endpunkt. Der Endpunkt liefert die JSON-Metadaten für das Paket dieser Sprache. Vor der Installation prüft GeoPulse `languageTag` in der Factory-INI des neuen Pakets. Fehlt auf einer Seite eine gültige Kennung oder stimmen die Kennungen nicht überein, bietet GeoPulse dieses Paket nicht zur Installation an. Der `versionTag` kann für mehrere Sprachpakete gleich sein.
- Das Ensemble-Packaging verwendet getrennte PC/GEOS-Archive für Englisch und Deutsch und übernimmt für beide dasselbe Basebox-Archiv. Die PC/GEOS-Paketsprache hat deshalb keinen Einfluss auf die Auswahl des Basebox-Updates.

### Basebox-Release-Tag

- `pcgeos-packaging/pack-ensemble.sh` übernimmt beim Paketieren den Tag aus `BASEBOX_RELEASE_TAG`. Fehlt die Variable, ermittelt das Skript den passenden Tag aus den Release-Metadaten für diesen Basebox-Build auf dem Packaging-Host.
- Der Release-Tag gehört zur Basebox-Installation und liegt im Stamm des Buildverzeichnisses. Als Dateiname ist `RELEASE.TAG` vorgesehen, zum Beispiel `BASEBOX/BLD285/RELEASE.TAG`. Die Datei enthält den vollständigen Tag. Beim Paketieren schreibt das Packaging den Tag dorthin. Bei einem Basebox-Update übernimmt GeoPulse den `versionTag` aus der Antwort der Update-API in das neue Buildverzeichnis des geprüften Pakets.
- `ensemble-run.sh` und `ensemble-run.cmd` bestimmen aus `BASEBOX_BUILD` den Pfad zur Basebox-Datei, die sie ausführen. Sie lesen den Release-Tag aus genau dem Buildverzeichnis dieses Pfads. So passt der Tag auch dann zum gestarteten Build, wenn der Host mit `BASEBOX_BUILD` ein anderes Verzeichnis auswählt.
- Der Launcher setzt vor `LOADER.EXE` die DOS-Umgebungsvariable `BASEBOX_RELEASE_TAG` auf den gelesenen Tag. GeoPulse liest ihn mit `SysGetDosEnvironment`. Fehlt ein gültiger Tag im ausgewählten Buildverzeichnis, bleibt der Wert für die Sitzung unbekannt.
- Basebox-Release-Tags bleiben bei Basebox. Die PC/GEOS-Distribution enthält keine Basebox-Versionsdaten. `ENSEMBLE/VERSION.TXT` dient der Anzeige für Menschen.

### Release-Tags anzeigen

- GeoPulse zeigt je Komponente den aktiven Release-Tag und den `versionTag` aus der Antwort des Endpunkts an. Tags wie `6-beta1` oder `beta-2.2` behalten die Schreibweise der Veröffentlichung.
- GeoPulse prüft Tags auf Gleichheit. Bei unterschiedlichen Tags kann der Nutzer das online verfügbare Paket zum Download und zur Installation auswählen. Das gilt auch beim Wechsel auf eine ältere Version. GeoPulse ordnet die Tags nicht nach Version und kennzeichnet das Paket weder als Upgrade noch als Downgrade.
- Gleiche Tags erfordern keine Aktion. Fehlt ein gültiger Tag, zeigt GeoPulse den betroffenen Wert als unbekannt an und bietet für diese Komponente keine Installation an.

## 7. Offene technische Fragen

- Ermittlung und gezielter Lesezugriff auf die Factory-INI des geladenen PC/GEOS-Pakets.
- Konkrete Fallback-Quellen für die Release-Tags in `buildbbx.pl` und `pack-ensemble.sh`.
- Host-seitige Basebox-Aktivierung ohne DOS-Aktivierung von PC/GEOS. Die vorhandenen Launcher und GSetup verwenden derzeit beide `UPDATE.TXT`.
- Zuordnung der veröffentlichten Pakete zu `stable`, `release` und `nightly` auf dem Server.
- Abbildung von EC/NC auf die Abfrageparameter oder Kanäle des PC/GEOS-Endpunkts.
- Zugriff auf das physische Ensemble-Hauptverzeichnis aus GEOS.
- Übergabe des Startparameters an GeoPulse.
- Wiederverwendung vorhandener HTTPS-Funktionen.
- Wiederverwendung vorhandener JSON-Parser.
- Wiederverwendung vorhandener ZIP-Dekompression.
- Hash-Algorithmus und vorhandene Implementierung.
- Dateirechte auf Unix-Plattformen.
- Fehlerbehandlung und Wiederherstellung.
- Gleichzeitiger Start mehrerer GeoPulse-Instanzen.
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