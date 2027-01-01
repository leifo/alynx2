# ALynx 2.0 RC1 auf dem Amiga testen (68k)

AmigaOS 3.0 oder neuer und 68000 oder schneller. Für Netztests Roadshow
oder die bsdsocket.library-Emulation in WinUAE verwenden. Für HTTPS
werden ein 68020 oder neuer und AmiSSL 6.2 mit Zertifikaten benötigt.
Die Systemzeit prüfen.

Das ZIP in einen neuen Ordner entpacken und in der AmigaShell dorthin wechseln.
Bei einem Update zuerst die eigene `lynx_bookmarks.html` sichern. Ohne `HOME`
die bisherige Datei vor dem ersten Start neben das neue Programm kopieren.
Mit `HOME` verwendet ALynx die Datei im dort eingestellten Verzeichnis.

Die Programmversion und das Builddatum lassen sich direkt aus der Datei
lesen. Erwartet wird `ALynx 2.0 (TT.MM.JJJJ) RC1`. `-version` zeigt zusätzlich
die Lynx-Basis 2.9.3.

    Version ALynx FILE FULL
    ALynx -version

`ALynx` ohne Argumente öffnet auf einer frischen Installation einen eigenen
Screen im Workbench-Modus. Auf allen CPUs startet `http://www.example.com/`.
Unter **Settings → Display Settings** steht **Clone Workbench Mode** nach
**Choose Screen Mode** und **Only 8-bit Modes** an dritter Stelle. Das
Häkchen lässt sich mit **Save Settings** speichern. Wählt man einen Modus
über **Choose Screen Mode…**, wird das Klonen ausgeschaltet. Ist es aus
und wurde kein Modus gewählt, verwendet Own Screen PAL High Res (640 × 256).
**Project → Help** öffnet die mitgelieferte Hilfe. Für die Offline-Testseite:

    ALynx -cfg=lynx.cfg -term=window Tests/TestDisplay.html

1. **Workbench-Fenster.** Im Titel soll `ALynx 2 - TestDisplay.html` stehen.
   Den anderen Link mit den Pfeiltasten anwählen und öffnen. Linkfarbe,
   Hintergrund des markierten Links und Titel prüfen. Mit **Back**
   zurückgehen. Das Fenster schmaler und breiter ziehen. Die Seite soll
   neu umbrechen und die Buttons unten behalten. Numpad **9** und **3**
   blättern auf einer längeren Seite.

2. **Menüs und Eingabe.** Unter **Project** die Hilfe und **About…** öffnen.
   Die erste Zeile zeigt `ALynx 2.0 RC1 (TT.MM.JJJJ)`. Den Build unter
   dem Namen mit `Docs/BUILD.txt` vergleichen.
   **Go to URL…** und **Find…** öffnen ihren Dialog auch mit rechter
   Amiga-Taste + **G** bzw. **F**.
   Beide Dialoge sollen knapp unter den Buttons enden. Nach `CyberVision`
   suchen und den Dialog erneut öffnen. Der vorige Suchtext soll im Feld
   stehen. **Previous** und **Next** blättern durch
   vorhandene Einträge. **Cancel** lässt die Seite stehen. Mit **g** und
   **/** die Eingabe in der Textzeile prüfen. Die ganze Zeile wechselt die
   Hintergrundfarbe, auch wenn der Cursor gerade nicht sichtbar ist.
   Mit Return bestätigen oder mit **Ctrl+G** abbrechen.

3. **Displays.** Unter **Settings** zwischen **Workbench Window** und
   **Own Screen** wechseln. Die Titelleiste des eigenen Screens soll
   dieselbe URL bzw. denselben Dateinamen anzeigen wie zuvor das Fenster.
   Einen Link öffnen und mit **Back** zurückgehen. Die Titelleiste soll
   jeweils der angezeigten Seite folgen. Die rechte Maustaste hält die
   Menüleiste offen. Bei Standardpalette schwarze Menüschrift auf Weiß prüfen. Der
   Seitenbereich soll grau bleiben mit schwarzem Text und blauen Links.
   Vom Workbench-Fenster aus **Settings → Display Settings → Choose Screen
   Mode…** öffnen. **Cancel** lässt das Fenster offen. Einen Modus wählen
   und mit **Open Screen** bestätigen. ALynx soll dieselbe Seite sofort
   auf dem eigenen Screen anzeigen. Falls verfügbar, auch einen RTG-Modus
   mit 256 Farben probieren. Eigene Screens haben höchstens 8 Bit Farbtiefe.
   Ein reiner Truecolor-Modus soll keinen eigenen Screen öffnen.
   **Settings → Save Settings** speichert Anzeige und
   Suchmaschine für den nächsten Start. **Choose Public Screen…** listet öffentliche
   Screens auf. Einen wählen und über **Public Screen**
   dorthin zurückwechseln. **Shift+Links/Rechts** wechselt beim Browsen
   zyklisch durch die öffentlichen Screens. Mit **Settings → Save Settings**
   den Startmodus speichern. **Project → Quit**, die Schließtaste im
   Fenster und **q** beenden die Intuition-Oberfläche sofort. Im selben
   Verzeichnis ohne `-term` neu starten, während der Public Screen geöffnet
   bleibt. ALynx soll direkt dort öffnen. Danach ALynx beenden, den Public
   Screen schließen und erneut starten. Jetzt soll ein Workbench-Fenster
   mit Menü erscheinen. Wenn der Public Screen später wieder geöffnet ist,
   soll ein weiterer Start wieder dorthin führen. `-term=ansi` öffnet bei
   Bedarf weiterhin die Shell-Ansicht (**q**, dann Return oder **y**).

4. **Websuche.** **Navigate → Search…**, den Button **Search** und rechte
   Amiga-Taste + **S** ausprobieren. DuckDuckGo Lite wird als erste
   Suchmaschine mitgeliefert. Sie sendet den Suchtext per POST wie das
   Formular auf der Lite-Seite. Nach `Amiga` suchen, einen Treffer öffnen
   und mit **Back** zur Trefferliste zurückkehren. Unter **Settings →
   Search Settings** auch die weiteren Einträge ausprobieren

   - **amigascne.org** nach `Haujobb` durchsuchen.
   - **Wikipedia (Deutsch)** nach `Amiga` durchsuchen und den Artikel öffnen.
   - **Aminet** nach `AmiSSL` durchsuchen und ein Paket-Readme öffnen.
   - **Amiga Hardware Database** nach `CyberVision` durchsuchen und den
     Eintrag für die CyberVision PPC öffnen.

   Seiten mit Tabellen und Formularen sollen ohne die bisherigen Parserpausen
   laden. Mit `-trace` lassen sich die Parserhinweise weiterhin ausgeben.
   **Settings → Save Settings** merkt sich die Auswahl. **Configure in lynx.cfg…**
   erklärt zusätzliche Einträge mit `SEARCH:`. Die Buttons unten stehen
   von links nach rechts als **Back**, **Next**, **Find…**, **Reload**, **Home**,
   **Go to URL…** und **Search**. Bei wenig Platz stehen die letzten beiden
   Buttons in der zweiten Zeile.

5. **Darstellung und Netz.** Offline müssen „Oppermänner“, „Überblick“,
   „Südstrand“ und „Straße“ lesbar sein. Direkt nach dem unsichtbaren
   Testscript erscheint „Text after script“. Online zuerst
   `http://httpforever.com/` und `https://example.com/` probieren.
   Danach `https://www.stern.de/` auf die frühere 505-Meldung,
   `https://www.spiegel.de/` auf sichtbare Script-Reste und
   `https://www.oppermann-borkum.de/` auf Umlaute prüfen. Auf Aminet ein
   Paket zum Download auswählen. Unter **Download Options (ALynx 2)**
   mit **Save to RAM:** speichern. Mit **Save anywhere on disk…** einen
   anderen Ordner auswählen und speichern. Nach erfolgreichem Speichern
   soll ALynx wie bei **Back** zur vorigen Seite und zur bisherigen
   Scrollposition zurückkehren. Dort den Download erneut auslösen.
   Beim nächsten Öffnen des Requesters und nach **Settings → Save Settings**
   mit anschließendem
   Neustart soll der gewählte Ordner wieder vorausgewählt sein. Abbrechen
   soll keine Datei anlegen und die Download-Auswahl offen lassen.
   Mit zusätzlichen Zeilen `DOWNLOADDIR:SYS:`
   und `DOWNLOADDIR:Downloads:` in `lynx.cfg` neu starten. Beide Ziele
   sollen in der angegebenen Reihenfolge erscheinen. Ohne `Downloads:`-Assign
   soll die Auswahl eine Fehlermeldung anzeigen.

6. **HTTPS-POST.** Auf `https://lite.duckduckgo.com/lite/` nach `amiga`
   suchen. Bei einem Fehler URL und Meldung notieren. Bei einer
   erfolgreichen Suche anschließend Fenstergröße oder Display wechseln.
   Das Ergebnis soll erhalten bleiben.

7. **ANSI.** Dieselbe Offline-Seite mit `-term=ansi` starten. Das
   Shellfenster vergrößern oder verkleinern und **Ctrl+W** drücken.
   Manuell gesetzte `COLS` und `LINES` haben weiterhin Vorrang.
   Mit aktivem TCP/IP-Stack eine bekannte HTTP-Seite im Fenster und mit
   `ALynx -term=ansi http://www.example.com/` aufrufen. Alternativ eine
   lokale HTTP-Testseite verwenden. ANSI muss ohne Tastendruck über
   „Looking up…“ hinauskommen. Einem Link folgen und mit Pfeil links
   zurückkehren. Wie in Intuition ist **z** zum Abbrechen einer laufenden
   Übertragung im 68k-Build deaktiviert.

8. **Warnmeldungen.** **Settings → Other Settings → Warning Delay…**
   zeigt beim ersten Start **500 ms**. Die
   Offline-Seite am ersten und am letzten Bildschirm mit Bild hoch bzw.
   Bild runter über die Seitengrenze hinaus blättern. Beide Meldungen
   sollen gleich kurz stehen bleiben. Danach mit **0** (keine Wartezeit)
   und **1200** testen. Ein Wert über **5000** oder Text soll die bisherige
   Einstellung nicht ändern. **Cancel** lässt ebenfalls den bisherigen
   Wert stehen. Nach **Settings → Save Settings** und einem Neustart
   soll der zuletzt gespeicherte Wert im Requester stehen.

9. **Scrollbar.** Eine lange Seite mit Links an mehreren Stellen im
   Workbench-Fenster, auf einem Public Screen und in **Own Screen** öffnen.
   Der Balken zeigt die Leseposition. Im Fenster liegt er im rechten
   Rahmen, mit den Pfeilen oberhalb der Resize-Ecke. Auf **Own Screen**
   liegt er rechts im Inhalt. Den Griff ein Stück ziehen. Der
   markierte Link bleibt ausgewählt, solange er sichtbar ist. Außerhalb
   des sichtbaren Ausschnitts übernimmt der Link, der seiner bisherigen
   Bildschirmzeile am nächsten liegt. Ein Ausschnitt ohne Links hat
   keine Auswahl. **Pfeil hoch/runter** setzt ab der sichtbaren Auswahl
   fort. **Bild hoch/runter**, Seitensuche und **Back** bewegen den Balken
   mit. Am Ende des Dokuments soll der letzte Ausschnitt vollständig
   gefüllt sein. Auf einer kurzen Seite ist der Balken deaktiviert.
   Das Fenster mehrfach schmaler und breiter sowie niedriger und höher
   ziehen. Balken und Buttonleiste sollen der Fenstergröße folgen,
   Text und sichtbare Linkmarkierung sollen erhalten bleiben. Danach
   den Balken erneut ziehen und einen sichtbaren Link anklicken.
   Die Pfeile im Rahmen sollen jeweils eine Zeile scrollen. Den
   Resize-Griff unten rechts ebenfalls ausprobieren.
   In ANSI zeigt eine lange Seite den Seitenzähler `(p… of …)`.
   Das Ziehen auch auf einem echten A1200 in einem AGA-Modus probieren.

10. **Links mit der Maus öffnen.** Die Offline-Testseite im Workbench-Fenster,
    auf einem Public Screen und in **Own Screen** öffnen. Ein einzelner
    Linksklick auf **Open the second local page** soll diese öffnen.
    Eine Seite mit einem langen Linktext öffnen und die Fensterbreite
    so wählen, dass der Link umbricht. Auch ein Klick auf seine zweite
    Zeile soll denselben Link öffnen.
    Klicks auf Fließtext, zwischen zwei Links und auf die Titel- oder
    Statuszeile lassen die Seite stehen. Auf einem Link drücken und den
    Knopf außerhalb des Links loslassen lässt die Seite ebenfalls stehen.
    In **Own Screen** erst am Balken ziehen, dann einen der nun sichtbaren
    Links anklicken. Auch nach einem Resize soll die Trefferfläche beim
    Linktext liegen.

11. **Mausrad.** Die lange Offline-Seite im Workbench-Fenster und in
    **Own Screen** öffnen. Eine Rastung nach unten und zurück soll die
    erste sichtbare Zeile um jeweils zwei Zeilen verschieben. Der
    Scrollgriff folgt der Leseposition. Die Linkauswahl verhält sich
    wie beim Ziehen des Griffs. Nach **Bild runter** oder einem Resize
    soll das Mausrad an der aktuellen Position weiterscrollen. Oben
    und unten endet die Bewegung an der Dokumentgrenze. In WinUAE
    muss das Host-Mausrad dem emulierten Mausgerät zugeordnet sein.

12. **AutoDocs.** Eine lokale AutoDoc-Datei mit `TABLE OF CONTENTS` als
    erster Zeile über **Project → Open File…** öffnen. Alternativ das
    [AmigaGuide AutoDoc](https://wiki.amigaos.net/amiga/autodocs/amigaguide.doc.txt)
    laden. Im Inhaltsverzeichnis auf **UnlockAmigaGuideBase** gehen.
    Der Link soll zum passenden Abschnitt springen. Dort unter **SEE ALSO**
    auf **LockAmigaGuideBase()** klicken. **Back** führt jeweils zur
    vorherigen Position im selben Dokument zurück.

13. **Zwischenablage.** Auf der Offline-Testseite einen Link markieren
    und mit **Navigate → Copy Document Address** (RAmiga+C) die Adresse
    der aktuellen Seite kopieren. In **Go to URL…** mit **Paste** prüfen.
    Danach **Navigate → Copy Link Address** (RAmiga+L)
    wählen. **Go to URL…** öffnen und **Paste** drücken. Die Zieladresse
    erscheint im Eingabefeld. Erst **Open** lädt sie. Bei leerem Clipboard,
    Grafikdaten oder zu langem Text bleibt das Feld unverändert.
    Den Link **Test Copy Address** am Ende der Offline-Testseite öffnen.
    **Copy Address** soll `alynx@example.invalid` ins Clipboard schreiben.
    Mit **ConClip** lässt sich das Ergebnis in einer Shell mit rechter
    Amiga-Taste + **V** einfügen. **OK** schließt den Requester, ohne das
    Clipboard zu ändern.

14. **Bookmarks.** Mit `ALynx -book` offline starten. Ohne gesetztes HOME
    sollen im frisch entpackten Ordner genau „Example Domain“, „DuckDuckGo
    Lite“ und „Herzlich Willkommen auf www.a1k.org“ erscheinen. Eine lokale Seite
    öffnen und mit RAmiga+A speichern. Über RAmiga+V wiederfinden und
    mit **r** entfernen. Nach einem Neustart dürfen entfernte Einträge
    nicht wieder erscheinen. Auch Änderungen an SEARCH lassen die Liste
    unverändert.

15. **Handbuch.** Unter **Project → Help** beide Handbuchfassungen öffnen.
    In `ALynx.guide` den Abschnitt Bookmarks und den Index prüfen. Zurück
    führt über den ersten Knoten hinaus zur Kurzhilfe. Die HTML-Version
    muss auch ohne Netz in einem Desktop-Browser lesbar sein. Über
    **Compilers and benchmarks** den Artikel `Docs/Compilers.md` öffnen.

Bei Darstellungsfehlern helfen ein Foto, Amiga-Modell, Kickstart-Version
und Screen Mode. Bei Netzfehlern helfen Test-URL und genaue Meldung.
