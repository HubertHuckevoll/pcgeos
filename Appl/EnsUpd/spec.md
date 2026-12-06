# Ensemble Update – Technische Spezifikation

Status: Entwurf

Ensemble Update prüft PC/GEOS und Basebox unabhängig voneinander und bereitet ausgewählte Versionen für den nächsten Start vor. PC/GEOS kann auch unter DOS oder DOSEMU aktualisiert werden. Ensemble Update verwendet bestehende GEOS-Schnittstellen und die vorhandenen Aktivierungsmechanismen. Änderungen am Kernel sind ausgeschlossen.

## 1. Update-API

Beispielanfragen

- PC/GEOS: `https://service.bluewaysw.de/pcgeos/update/latest?channel=stable&language=DE`
- Basebox: `https://service.bluewaysw.de/pcgeos-basebox/update/latest?channel=stable`

Der PC/GEOS-Endpunkt bietet für Ensemble Update ausschließlich NC-Pakete an. Beide Endpunkte wählen das Paket anhand von `channel` aus.

- `stable` liefert die für Endnutzer freigegebene Version.
- `beta` liefert die zuletzt veröffentlichte Betaversion.
- `nightly` liefert den letzten erfolgreichen Nightly-Build.

Der PC/GEOS-Endpunkt akzeptiert zusätzlich den optionalen Parameter `language`. Die gültigen Werte sind `EN` und `DE`. Fehlt der Parameter, liefert der Server die Metadaten des englischen Pakets.

Die JSON-Antwort enthält `channel`, `versionTag`, `url` und `hash`. `versionTag` ist der Release-Tag. `url` ist die Adresse des ZIP-Archivs. `hash` ist dessen Prüfsumme.

Ensemble Update prüft den aktiven und den online verfügbaren Release-Tag auf Gleichheit. Sind beide Tags gültig und verschieden, kann der Nutzer das angebotene Paket auswählen. Das gilt auch beim Wechsel auf eine ältere Version. Ensemble Update zeigt die Tags in ihrer ursprünglichen Schreibweise und bewertet ihre Reihenfolge nicht. Ein fehlender oder ungültiger Tag wird als unbekannt angezeigt. Beim reservierten Platzhalter `NO-TAG` zeigt Ensemble Update „Build ohne Release-Tag“ an. Für die Update-Prüfung gilt der Tag als unbekannt.

## 2. Installierte Versionen und Pakete

Der Paketbau verwendet für PC/GEOS `GEOS_RELEASE_TAG` und für Basebox `BASEBOX_RELEASE_TAG` aus der Build-Umgebung. Ein gültiger Wert ersetzt den Vorgabewert `NO-TAG`. Fehlt ein gültiger Wert, meldet der Paketbau eine Warnung und erstellt das Paket mit `NO-TAG`.

### PC/GEOS

Jede PC/GEOS-Distribution für Ensemble Update ist ein NC-Paket und liegt unter `ENSEMBLE/FREEGEOS/<DOS-Verzeichnis>/`. Sie enthält `GSETUP.EXE`, die Batchdateien `GSETUP.BAT`, `GACT.BAT` und `GINST.BAT` sowie die Verzeichnisse `BOOT/`, `SETUP/INSTALL/` und `SETUP/ACTIVATE/`. In `BOOT/` liegen `GFS.IMG` und `NET.INI`.

- `Tools/build/product/bbxensem/Scripts/buildbbx.pl` übernimmt den Release-Tag aus der Build-Umgebung oder den Platzhalter vor dem Aufruf von `gbuild`. Die Build-Konfiguration liefert auch die Paketsprache.
- `buildbbx.pl` gibt beide Werte an die INI-Vorlage weiter. Im Abschnitt `[pcgeosBuild]` stehen `versionTag` und `languageTag`. Der `versionTag` entspricht dem Tag des Endpunkts. Der `languageTag` ist `EN` oder `DE`. Der gleichnamige bisherige Build-Parameter `versionTag` bleibt der DOS-Verzeichnisname.
- `GFS.INI` bindet die `NET.INI` des aktiven Pakets in die INI-Kette ein. Ensemble Update liest die wirksamen Werte von `versionTag` und `languageTag` aus `[pcgeosBuild]` mit der normalen GEOS-INI-API, zum Beispiel `InitFileReadStringBuffer`. Die Schlüssel werden bei der Paketierung gesetzt.
- Ensemble Update sendet den installierten `languageTag` als Parameter `language`. Es prüft die Kennung in der Factory-INI des angebotenen Pakets vor der Installation. Eine Installation setzt zwei gültige, übereinstimmende Sprachkennungen voraus. Basebox verwendet für beide Sprachen dasselbe Archiv.

`ENSEMBLE/VERSION.TXT` dient der Anzeige für Menschen. Das Ensemble-Packaging speichert Basebox-Versionsdaten außerhalb des PC/GEOS-Aktivierungspakets.

### Basebox

Auf der eingebundenen Basebox-Installation verwendet Ensemble Update die vorhandene Unterstützung für lange Dateinamen. Der Installationstest prüft, ob der Host-Launcher das angelegte Verzeichnis unter dem vollständigen Release-Tag öffnen kann.

Basebox liegt unter `ENSEMBLE/BASEBOX/<Release-Tag>/`. Die vorhandenen Launcher wählen die Binaries für macOS (`binmac`), Linux (`binl64`), Raspberry Pi (`binrpi64`) oder Windows (`binnt64`).

- `pcgeos-packaging/pack-ensemble.sh` übernimmt den Tag aus der Build-Umgebung oder verwendet den Platzhalter. Bei diesem Fallback heißt das Versionsverzeichnis `BASEBOX/NO-TAG/`. Ensemble Update verwendet bei Updates den `versionTag` aus der Antwort der Update-API. Der vollständige Tag bildet den installierten Verzeichnisnamen und muss als einzelner Verzeichnisname und DOS-Umgebungswert gültig sein.
- `ensemble-run.sh` und `ensemble-run.cmd` bestimmen aus `BASEBOX_BUILD` die tatsächlich gestartete Datei. Eine Host-Vorgabe hat Vorrang vor dem Standardwert. Der Name des Versionsverzeichnisses im gewählten Pfad liefert den Tag. Aus `BASEBOX/beta-2.2/binl64/basebox` ergibt sich `beta-2.2`.
- Der Launcher setzt vor `LOADER.EXE` die DOS-Umgebungsvariable `BASEBOX_RELEASE_TAG` auf diesen Namen. Der reservierte Verzeichnisname `NO-TAG` wird ebenfalls übergeben, damit Ensemble Update die Sitzung als Basebox-Start erkennt. Bei alten Verzeichnissen ohne Release-Tag wie `BLD285` bleibt die Variable ungesetzt.
- Ensemble Update liest die DOS-Variable mit `SysGetDosEnvironment`. Ist sie gesetzt, gilt die Sitzung als Basebox-Start. Bei einem ungültigen Wert bleibt die Basebox-Version unbekannt. Fehlt die Variable, verwendet Ensemble Update den Ablauf für natives DOS. Die Oberfläche zeigt dann nur PC/GEOS, und Ensemble Update fragt nur den PC/GEOS-Endpunkt ab.

## 3. App-Start und Oberfläche

Pulse Check (`plschk.geo`) startet über `execOnStartup`, übergibt Ensemble Update einen Startparameter für die automatische Prüfung und beendet sich. Die Update-Logik, Netzwerkzugriffe und Oberfläche liegen in Ensemble Update (`ensupd.geo`). Für den Startparameter kommt `ALB_extraData` infrage.

- Beim automatischen Start bleibt Ensemble Update während der Prüfung unsichtbar. Findet die Prüfung mindestens eine bestätigte Tag-Abweichung, öffnet Ensemble Update die Oberfläche. Andernfalls beendet es sich still. Beim manuellen Start erscheint die Oberfläche sofort. Fehler der manuellen Prüfung zeigt Ensemble Update je Komponente an.
- Direkt über der Tabelle steht die Abrollliste „Kanal“ mit `stable`, `beta` und `nightly`. Sie zeigt den ausgewählten Kanal. Die Auswahl gilt für beide Endpunkte und bleibt als Benutzereinstellung auch beim automatischen Start verfügbar. Beim ersten Start ist `stable` ausgewählt. Ein Wechsel setzt die Kontrollkästchen zurück und prüft den neuen Kanal. Die Tabelle zeigt dessen Server-Ergebnisse.
- Die Tabelle hat eine Zeile für PC/GEOS und bei einem Basebox-Start eine zweite Zeile für Basebox. Sie hat die Spalten „Lokal“, „Server“ und „Update?“. „Lokal“ und „Server“ zeigen die Release-Tags. „Update?“ enthält pro Zeile ein zunächst leeres Kontrollkästchen. Es ist auswählbar, wenn beide Tags gültig und verschieden sind und Ensemble Update die Komponente aktualisieren kann.
- Die ReplyBar enthält von links nach rechts „Check“, „Download & Install“ und „Exit“. „Check“ prüft den gewählten Kanal auf verfügbare Updates. „Download & Install“ lädt die ausgewählten Pakete und installiert sie in einem Vorgang. Ohne Auswahl ist die Schaltfläche deaktiviert. „Exit“ beendet Ensemble Update.
- Während „Download & Install“ bleiben Kanalauswahl, Kontrollkästchen und die Aktionen „Check“ und „Download & Install“ gesperrt. Ensemble Update zeigt den Fortschritt und bei einem Fehler die betroffene Komponente und den Grund.

## 4. Download, Installation und Aktivierung

`SP_TOP` ist der Ausgangspunkt für die Installation. Ensemble Update löst daraus das lokale Ensemble-Hauptverzeichnis auf. `FileConstructFullPath` verwendet bei explizitem `SP_TOP` den lokalen Top-Level-Pfad des Loaders. ZIP-Pfade beginnen bei den vorhandenen Paketen mit `ENSEMBLE/`. Ensemble Update entfernt beim Zuordnen diese äußere Verzeichnisebene. Es entpackt nur den geprüften Versionsinhalt unter `FREEGEOS/` beziehungsweise `BASEBOX/`. Es verwirft Pfade, die das jeweilige Zielverzeichnis verlassen würden.

1. Nach Klick auf „Download & Install“ lädt Ensemble Update die ausgewählten ZIP-Archive für diesen Vorgang. Es prüft die Prüfsummen, die Archivstruktur und bei PC/GEOS die Paketsprache.
2. Ensemble Update entpackt die geprüften Archive unter `FREEGEOS/` beziehungsweise `BASEBOX/`. Es darf bestehende Versionen, Benutzerdaten und Einstellungen nicht überschreiben. Ein vorhandenes Versionsverzeichnis kommt für die Aktivierung infrage, wenn es dem ausgewählten Paket entspricht. Die Basebox-Programme müssen nach dem Entpacken auf dem Host ausführbar sein. Die ZIP-Archive dienen der temporären Verarbeitung für diesen Vorgang.
3. Für PC/GEOS richtet Ensemble Update `SETUP.BAT` auf das Versionsverzeichnis aus. Für Basebox bereitet es `BASEBOX/ensemble-run.sh.update` und `BASEBOX/ensemble-run.cmd.update` vor. Beide Launcher erhalten den neuen Verzeichnisnamen als `BASEBOX_BUILD`.
4. Sobald die Vorbereitung für die gesamte Auswahl erfolgreich ist, erstellt Ensemble Update `UPDATE.TXT` im Ensemble-Hauptverzeichnis.
5. Ensemble Update zeigt den nötigen Startweg an. Mit `BASEBOX_RELEASE_TAG` beendet der Nutzer Ensemble und öffnet es über den Host-Launcher erneut. Ohne die Variable beendet er PC/GEOS, führt `SETUP.BAT` aus und startet PC/GEOS. Der interne GEOS-Neustart ruft den Loader direkt auf und überspringt die Aktivierung.

Pro Ensemble-Installation bereitet höchstens eine Instanz gleichzeitig ein Update vor. Nach einem Fehler bei der Vorbereitung bleibt der bisherige Startweg nutzbar. Es wird kein neuer Marker gesetzt.

Beim Start über Basebox übernimmt der Host-Launcher zuerst die vorbereiteten Launcher. In der DOS-Sitzung führt `SETUP.BAT` danach GSetup aus. Bei einer bestehenden PC/GEOS-Installation führt GSetup mit `UPDATE.TXT` nur die Aktivierung aus. Es kopiert die Startdateien, schreibt `GFS.INI` und entfernt nach Erfolg den Marker. Der gemeinsame Marker löst diesen Schritt auch bei einem reinen Basebox-Update aus.