# Utilisation de MothOS sur Vega II

Ce guide récapitule comment démarrer MothOS (sampler MothSynth) sur la configuration Vega II décrite dans `VEGAII_ADAPTATION.md`.

-## 1) Préparer le matériel
- ESP32-S3 câblé avec l’I2S (BCK=GPIO2, LRCK=GPIO4, DATA=GPIO5) et l’OLED SSD1306 sur SDA=GPIO11 / SCL=GPIO12.
- 4 encodeurs A/B/SW :
  - ENC1 : 9 / 8 / 10 — focus osc A/B, transposition fine (clic pour changer de focus).
  - ENC2 : 17 / 7 / 6 — détune ±20 cents (clic = reset détune).
  - ENC3 : 39 / 40 / 41 — index FM 0..3 (clic = reset FM).
  - ENC4 : 42 / 35 / 36 — aggress + drive couplés (clic = reset).
- MUX CD74HC4067 actif bas : SIG=38, S0=15, S1=16, S2=18, S3=21.
  - Reliez les 16 boutons de votre façade aux canaux 0–15 dans l’ordre 4×4 MothSynth (0–3 = A‑D, 4–7 = E‑H, 8–11 = I‑L, 12–15 = M‑P). Le firmware lit directement ces lettres ; pas besoin de bibliothèque Keypad.
  - Si vous gardez les commandes spéciales du sketch DuelSynth (8/9/10/11/12/13), branchez‑les malgré tout sur ces canaux ; elles agiront comme les touches A‑P correspondantes côté MothSynth.

## 2) Compiler et flasher
1. Ouvrir `MothOS.ino` dans l’IDE Arduino ou `arduino-cli` avec la cible ESP32-S3.
2. Dans l’IDE, sélectionner **Partition Scheme → Huge App**, sinon le binaire ne rentre pas.
3. Flasher le sketch sur la carte (USB CDC ou UART selon votre carte Vega II).

## 3) Charger vos propres samples
1. Convertir vos WAV via le sample converter MothSynth.
2. Remplacer les fichiers `.h` correspondants dans le dossier `/Samples/` avant compilation.

## 4) Contrôles en jeu
- Mode **clavier** (par défaut) : appuyer sur 0‑7 pour jouer la note de l’échelle actuelle. L’octave se règle via 8/12, la gamme via 9/13.
- Bouton **Shift (11)** : maintenez-le pour déclencher des sorts avec 0‑7 ou pour modifier l’octave via 9/13.
- Mode **sorts** : appuyez sur 10 pour basculer ; 0‑7 déclenchent les sorts en continu.
- Encodeurs : voir section matériel ; les clics remettent les paramètres à zéro (sauf ENC1 qui change de voix A/B).

## 5) Dépannage rapide
- Si l’afficheur reste noir, vérifier SDA/SCL et l’adresse OLED 0x3C.
- Audio instable : confirmer le schéma I2S (2/4/5) et la partition Huge App.
