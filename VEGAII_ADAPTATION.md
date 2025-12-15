# Adaptation MothSynth vers Vega II

Cette note décrit comment porter **MothOS** sur la configuration Vega II décrite par le sketch `DuelSynth_ESP32S3_OLED_ADAFRUIT_CORE_SPLIT_SAFEDET.ino`. Les sections ci-dessous listent les périphériques, le câblage et les points de code à adapter pour réutiliser MothSynth sur ce matériel.

## Matériel et topologie
- **MCU :** ESP32-S3 (double cœur).
- **Audio :** I2S NUM_0, 48 kHz, 32 bits. Brochage : BCK = GPIO2, LRCK = GPIO4, DATA = GPIO5.
- **Afficheur :** OLED SSD1306 I2C (128x64) sur SDA = GPIO11, SCL = GPIO12 (adresse 0x3C).
- **Encodeurs rotatifs (avec poussoir)** : quatre encodeurs avec directions par défaut inversées (multiplieur -1).
  - ENC1 A/B/SW : 9 / 8 / 10 — focus oscillateur A/B, transposition fine.
  - ENC2 A/B/SW : 17 / 7 / 6 — détune ±20 cents, clic = reset.
  - ENC3 A/B/SW : 39 / 40 / 41 — index FM 0..3, clic = reset.
  - ENC4 A/B/SW : 42 / 35 / 36 — aggressivité + drive, clic = reset.
- **Multiplexeur 4067 (actif bas)** pour clavier/boutons :
  - SIG = GPIO38, S0 = 15, S1 = 16, S2 = 18, S3 = 21.
  - Canaux 0–15 reliés aux 16 boutons Vega II en suivant l’ordre physique 4×4 du Keypad MothSynth : (0–3) rangée haute A‑D, (4–7) rangée suivante E‑H, (8–11) I‑L, (12–15) M‑P. L’application lit ces lettres directement sans couche Keypad.
  - Si vous recyclez les boutons “spéciaux” du sketch DuelSynth (8/9/10/11/12/13), reliez‑les tout de même aux canaux ci‑dessus ; ils agissent alors comme les touches MothSynth correspondantes.

## Points d’adaptation dans MothOS
1. **Brochage I2S et OLED** : remplacer les broches `i2s.setPins()` et celles du constructeur `U8G2_SSD1306_128X64_NONAME_1_HW_I2C` par les équivalents Vega II (BCK 2, LRCK 4, DATA 5, SDA 11, SCL 12).
2. **Gestion d’encodeurs** : ajouter un gestionnaire d’encodeurs quadrature (similaire à la struct `QuadEnc` du sketch) et connecter quatre instances aux GPIO listés ci-dessus. Prévoir l’inversion de direction (gain -1) par encodeur.
3. **Clavier via 4067** : remplacer l’usage du Keypad 4x4 par un scanner de MUX 16 voies avec débounce logiciel, affectant :
   - 0‑7 : notes de l’échelle actuelle ou déclenchement de sorts si `Shift`.
   - 10 : bascule mode clavier/sorts.
   - 11 : `Shift`.
   - 8/12 : transpose ±1 octave, 9/13 : sélection de gamme (ou octave si `Shift`).
4. **Partition des tâches** : conserver l’architecture double cœur (audio sur Core 0, UI sur Core 1) avec deux tâches FreeRTOS :
   - Tâche audio : lecture encodeurs/boutons, mise à jour des cibles (`detune`, `fmIdx`, `aggress`, `drive`), génération I2S par blocs de 128 frames.
   - Tâche UI : rendu OLED (barres d’énergie, anneau stellaire, motif de sort actif).
5. **Paramètres audio** : utiliser la logique de `DuelEngine` (oscillateurs A/B, LFO, spells) ou mapper les paramètres MothOS existants vers les encodeurs/boutons en conservant la sécurisation `safeFinite` et la mise en cache du détune par bloc.

## Étapes recommandées
1. **Créer un module matériel Vega II** (ex. `VegaIIHardware.h/.cpp`) qui expose les constantes de broches, l’initialisation I2S/OLED et les wrappers de lecture encodeurs/boutons/mux. Prévoyez un retour `char` brut pour le MUX (lettre A‑P) afin d’alimenter directement `InputManager::UpdateInput`.
2. **Adapter l’InputManager** pour lire le multiplexeur 4067 et produire des événements note/sort au lieu du Keypad 4×4.
3. **Brancher le flux audio** : soit réutiliser le moteur MothOS actuel, soit intégrer `DuelEngine` comme instrument additionnel en respectant la configuration I2S (48 kHz, 32 bits, bloc 128 échantillons).
4. **Valider** : compiler avec partition `Huge App`, vérifier le débit I2S, la réactivité des encodeurs et le rendu OLED (20 FPS cible).
