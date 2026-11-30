---
titel: Pionier-Rang steigt langsamer – Rang 16 etwa mit Welle 50
typ: balance
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Rang-Kurve, Pionier-P3
experiment:
---

**Was:** Die Schwelle je Rang ist jetzt 5 + 50 × Rang XP (`Pionier.XPSchritt` 20 → 50): Rang 2 bei 55 XP, 5 bei 520, 10 bei 2295, 16 bei 6075. Bisher kam Rang 16 schon bei Welle 30 (nur aus den Wellen-XP). Jetzt hat, wer nur baut, bei Welle 50 Rang 15; wer mitkämpft (etwa +25 % XP aus eigenen Abschüssen und Anteil), erreicht Rang 16 um Welle 45, wer viel kämpft (+50 %) um Welle 40. Alte Spielstände behalten ihre XP; der Rang wird beim Laden neu berechnet und ist danach niedriger.

**Warum:** Fahrplan 0.14, Etappe E8; Marius 25.11. („Kurve strecken, sodass Rang 16 etwa mit Welle 50 kommt“), 30.11. Auswahl „Mitte: Schritt 50“. Rechnung mit den XP je Welle aus 115 Selbsttest-Läufen (bis Welle 45 gemessen, danach fortgeschrieben).

**Simulator (O6):** nicht nötig. Der Rang wirkt nur auf Lebenspunkte und Lauftempo des Spielers (je 3 Ränge +10 LP, +3 % Tempo); Gegner greifen den Spieler nie an. Talentpunkte kommen aus Bosswellen (`Pionier.PunkteJeBoss`), nicht aus dem Rang (`Pionier.TalenteAusRang` 0). Der Simulator rechnet den Rang nicht und braucht ihn nicht.

**Grenzen:** Wie viel XP ein echter Spieler selbst verdient, ist nicht gemessen (alle Logs sind Selbsttests ohne Spieler). Das zeigt G4.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026): `Rang-Kurve` grün (Schwelle Rang 16 = 6075 XP; T2-Spielstand 1050 XP → Rang 6, mit der alten Kurve Rang 10), `Pionier-P3` grün (Talente unberührt).

**Changelog EN:** Changed: Pioneer rank rises more slowly – rank 16 now comes around wave 45 to 50 instead of wave 30. Existing saves keep their XP; the rank is recalculated and will be lower.

**Changelog DE:** Geändert: Der Pionier-Rang steigt langsamer – Rang 16 kommt jetzt um Welle 45 bis 50 statt bei Welle 30. Bestehende Spielstände behalten ihre XP; der Rang wird neu berechnet und ist danach niedriger.
