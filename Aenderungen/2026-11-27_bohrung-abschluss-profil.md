---
titel: Abschlussfenster nach jeder Bohrung, Bohr-Erfolge über alle Spielstände in der Laufbahn
typ: neu
modi: abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Bohrung, Abschluss
experiment:
---

**Was:**
- **Abschlussfenster der Bohrung:** Nach jeder geschafften oder gescheiterten Bohrung öffnet sich bei jedem Spieler das Abschlussfenster: Rohstoff, Stufe, Spielerzahl, abgewehrte Wellen, Zustand des Bohrers, Ertrag, Erstlohn (Festplatten, Talentpunkt oder „schon abgeholt“), Pionier-XP und ob die Bohrung neu in der Laufbahn steht. Nicht nach einem Abbruch durch den Spieler und nicht, wenn eine Bohrung beim Laden endet. Schalter wie bisher `Einsatz.Abschluss.Fenster`.
- **Bohr-Erfolge im Profil:** Jeder Rechner schreibt eine geschaffte Bohrung in sein eigenes Profil (Modus „Bohrung“, je Rohstoff und Stufe, mit Zahl der Erfolge). Der Reiter „Laufbahn“ zeigt unter „Bohrung über alle Spielstände“, was je in irgendeinem Spielstand geschafft wurde. Der Abschnitt „Bohrung in diesem Spielstand“ bleibt, der Erstlohn bleibt je Spielstand.
- **Technik:** neuer Fernruf `ATDZustand::Multi_BohrEnde` (Server an alle), `BohrungEnde` meldet Wellen, Bohrer-Rest, Erz und Lohn; `UTDProfil::Melde` nimmt den Modus „Bohrung“ an (für die Stufen-Sperre zählen weiter nur Einsatz-Siege); `FTDLaufEndeDaten` um Erz, Festplatten, Talentpunkte und XP erweitert; der Testschritt `abschluss` kennt die neuen Felder.
- **Pläne:** `Abschluss` zeigt zwei neue Fenster (Bohrung geschafft, Bohrung gescheitert) mit Foto; `Bohrung` prüft, dass je Erfolg genau ein Abschluss und ein Profileintrag gemeldet wird und nach einem Abbruch keiner.

**Warum:** Marius am 27.11.2026 im Auswahldialog: Die Bohrung bekommt nach jeder Bohrung ein Abschlussfenster („Ja, immer“; ich hatte „keins“ empfohlen), und das Profil merkt sich zusätzlich die Bohr-Erfolge über alle Spielstände („Auch ins Profil“).

**Von mir festgelegt, von Marius nicht entschieden:**
1. Kein Fenster nach einem Abbruch durch den Spieler (wie bei „Einsatz beenden“).
2. Im Profil zählt eine Bohrung ohne Spielerzahl: allein und zu zweit geschafft steht im selben Eintrag.
3. Der Host schreibt sein Profil mit derselben Meldung wie die Mitspieler.

**Noch nicht:** Handbuch und Mod-Seite (`docs/`), kommen mit den Release-Dokumenten. Kein eigener ADA-Satz für die Bohrung.

**Stand:** gebaut und **im Selbsttest belegt** (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-6.md`): Plan `Abschluss` zeigt beide Fenster der Bohrung (Fotos `Abschluss_7_Bohrung_geschafft.jpg`, `Abschluss_8_Bohrung_gescheitert.jpg`); Plan `Bohrung` meldet je Erfolg genau einen Abschluss („Abschluss: Bohrung SIEG … Welle 4 von 4, Kern 94 %“) und einen Profileintrag („Profil: LaufEnde Bohrung … neuer Bestwert“), nach einem Abbruch keinen; viermal gelaufen. **Nicht belegt:** der Laufbahn-Abschnitt „Bohrung über alle Spielstände“ mit Einträgen (gesehen ist nur der leere Abschnitt), das Fenster nach einer echten gescheiterten Bohrung, das Fenster beim Mitspieler, Englisch. Die Optik hat Marius als Foto, abgenommen ist nichts.

**Changelog EN:** New: every drilling now ends with a summary window (waves, yield, first reward). The Career tab lists the drillings you have completed across all saves.

**Changelog DE:** Neu: Jede Bohrung endet mit einem Abschlussfenster (Wellen, Ertrag, Erstlohn). Der Reiter „Laufbahn“ zeigt die Bohrungen, die du über alle Spielstände geschafft hast.
