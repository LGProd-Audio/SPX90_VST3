![Accessit Compressor](assets/screenshot.png)

<p align="center">
  <img src="Resources/screenshot.png" alt="Interface graphique MicroVerb II" width="760">
</p>


# SPX90_DSP (v2.1.1) — Émulation VST3 / AU / Standalone du Yamaha SPX90



Plugin audio multi-effets développé en C++ avec le framework **JUCE**, reproduisant fidèlement l'architecture DSP, les 30 programmes d'usine et l'ergonomie rack 19" du **Yamaha SPX90 Digital Sound Processor (1985)**.

---


## Téléchargement (macOS & Windows)

Téléchargez directement les installateurs prêts à l'emploi (VST3, Audio Unit et Standalone) depuis la page officielle des versions :
* **[Télécharger SPX90_DSP v2.1.1 (macOS .pkg & Windows .zip)](https://github.com/LGProd-Audio/SPX90_VST3/releases/latest)**

---

## Nouveautés de la version 2.1.1

* **Moteur de réverbération FDN haute densité (Presets 01 à 04)** : Réseau à rétroaction (*Feedback Delay Network*) stéréo à **8 lignes à retard** et **matrice orthogonale de Hadamard**, précédé de **4 étages de diffusion All-Pass en série** et doté d'une **modulation lente interne** (`±4,5` échantillons à `0,55 Hz`) éliminant toute résonance métallique sur les queues longues (`0,3 s` à `99,0 s`).
* **Étage matériel 1985 haute précision (`12-BIT` ON / OFF)** : Bouton poussoir dédié sous `PARAM` (LED ambre) activant la saturation douce des étages d'entrée analogiques, l'**échantillonneur-bloqueur à 31,25 kHz**, le filtre passe-bas à **12 kHz** et la quantification **12 bits** (`4096` pas), ou basculant en mode **Modern Hi-Fi 24-bit** pleine bande.
* **Stabilité Temps Réel 10/10** : Architecture strictement *zero-allocation* dans `processBlock()` (`dryBuffer` pré-alloué), lissage des gains et du mix (`juce::SmoothedValue` 15 ms), micro-fondu anti-clic de 5 ms lors des changements de preset et protection anti-`NaN`/`Inf` en sortie.
* **Interface redimensionnable avec redimensionnement libre persistant** : Poignée de redimensionnement libre dans le coin inférieur droit à ratio verrouillé (`920 × 220`), automatiquement mémorisés dans l'état du plugin (`UI_SCALE`).

---

## 1. Architecture des fichiers

```text
SPX90_VST3/
├── CMakeLists.txt           # Configuration CMake (VST3, AU, Standalone, MIDI Input, v2.1.1)
├── Assets/
│   └── SPX90_Icon_1024.png  # Icône haute résolution de l'application Standalone
├── JUCE/                    # Framework JUCE
├── build.sh                 # Script de compilation rapide macOS
├── build_pkg.sh             # Script de génération d'installateur universel macOS (.pkg)
├── README.md                # Documentation technique complète (v2.1.1)
└── Source/
    ├── PluginProcessor.h    # Processeur audio, APVTS, FDN 8 lignes + All-Pass, Horloge 31.25 kHz & Sampler
    ├── PluginProcessor.cpp  # Moteurs DSP des 30 presets, MIDI, lissage temps réel et sérialisation XML
    ├── PluginEditor.h       # Interface graphique, vu-mètres LED 10 segments et contrôles
    └── PluginEditor.cpp     # Rendu vectoriel persistant, façade Yamaha SPX90 et bouton 12-BIT
```

---

## 2. Paramètres APVTS et Contrôles en Façade

| Paramètre ID | Contrôle Façade | Plage / État | Description |
| :--- | :--- | :--- | :--- |
| `INPUT_GAIN` | Potentiomètre `INPUT` | `-24.0` à `+24.0 dB` | Gain d'entrée lissé (avec saturation douce analogique si `12-BIT` est actif) |
| `OUTPUT_GAIN` | Potentiomètre `OUTPUT` | `-24.0` à `+24.0 dB` | Gain de sortie général lissé |
| `PARAM_1` | Potentiomètre `PARAM 1` | `0.0` à `1.0` | Paramètre principal contextuel (Temps de réverb, Fréquence LFO, Taille, Pitch, Durée Sample...) |
| `PARAM_2` | Potentiomètre `PARAM 2` | `0.0` à `1.0` | Paramètre secondaire contextuel (Pré-délai, Profondeur LFO, Feedback, Seuil, Pitch Sample...) |
| `BALANCE` | Potentiomètre `BALANCE` | `0%` (`D`) à `100%` (`E`) | Mélange lissé entre le signal direct (*Dry*) et l'effet (*Effect*) |
| `PRESET` | Sélecteur LCD | `01` à `30` | Sélection et rappel des valeurs d'usine des 30 programmes avec micro-fondu anti-clic |
| `VINTAGE_12BIT` | Touche `12-BIT` (LED Ambre) | `ON` / `OFF` | Active (`ON`) ou désactive (`OFF`) l'horloge 31.25 kHz, le filtre 12 kHz et la quantification 12 bits |
| `BYPASS` | Touche `BYPASS` (LED Rouge) | `OFF` / `ON` | Court-circuite le traitement DSP |
| *(Action UI)* | Touche `PARAM` (LED Verte) | Pages `0` à `3` | Fait défiler l'affichage LCD entre `PARAM 1`, `PARAM 2`, `BALANCE` et `12-BIT` |
| *(Action UI)* | Touche `TRIGGER` (LED Jaune) | Impulsion | Déclenche manuellement les Gates, Triggered Pan et le Sampler Freeze |
| *(Action UI)* | Coin inférieur droit | Libre (`920×220` à `1840×440`) | Redimensionne l'interface graphique (mémorisé automatiquement dans la session DAW) |

---

## 3. Liste des 30 Presets d'Usine

| N° | Nom du Preset | Catégorie DSP | Spécificités techniques |
| :- | :--- | :--- | :--- |
| **01** | `01 REV 1 HALL` | Reverb (FDN) | Grande salle FDN 8 lignes + 4 diffuseurs All-Pass, pré-délai `0.1–50.0 ms`, réverb `0.3–99.0 s` |
| **02** | `02 REV 2 ROOM` | Reverb (FDN) | Pièce brillante FDN compacte, amortissement réduit, largeur 78% |
| **03** | `03 REV 3 VOCAL` | Reverb (FDN) | Réverbération vocale FDN chaude, amortissement aigus prononcé |
| **04** | `04 REV 4 PLATE` | Reverb (FDN) | Réverbération à plaque FDN dense et modulée |
| **05** | `05 EARLY REF 1` | EarlyRef | 8 réflexions précoces asymétriques L/R à décroissance rapide (*Hall*) |
| **06** | `06 EARLY REF 2` | EarlyRef | 8 réflexions précoces espacées à enveloppe progressive (*Random/Reverse*) |
| **07** | `07 GATE REVERB` | GateReverb | Banque dense de 12 réflexions précoces découpée par enveloppe à seuil |
| **08** | `08 REVERSE GATE` | ReverseGate | Banque dense de 12 réflexions précoces avec montée quadratique inversée |
| **09** | `09 DELAY L,R` | Delay | Double ligne de retard stéréo indépendante (`0.1–1000 ms`) |
| **10** | `10 STEREO ECHO` | Delay | Écho stéréo croisé avec filtre passe-bas d'amortissement dans le feedback |
| **11** | `11 MOD. DELAY` | ModDelay | Délai modulé stéréo (`0.1–500 ms`) avec rétroaction à 45% |
| **12** | `12 CHORUS A` | Chorus | Chorus stéréo clair à modulation sinusoïdale en opposition de phase |
| **13** | `13 CHORUS B` | Chorus | Chorus double voix en quadrature de phase (90°) |
| **14** | `14 STEREO FLANGE` | StereoFlange | Flanger stéréo piloté par **LFO triangulaire linéaire** (`0.1–20 Hz`) |
| **15** | `15 TREMOLO` | Tremolo | Modulation d'amplitude stéréo en opposition de phase (180°) |
| **16** | `16 PHASER` | Phaser | Déphaseur **4 étages All-Pass** piloté par LFO triangulaire |
| **17** | `17 SYMPHONIC` | Symphonic | Sommation mono entrée, 3 retards courts (`2.2/5.4/8.9 ms`), 3 LFO triangulaires à 120° |
| **18** | `18 PITCH CHANGE A` | PitchChange | Transpositeur dual-tap fenêtré Hann (`-12` à `+12` demi-tons) |
| **19** | `19 PITCH CHANGE B` | PitchChange | Transpositeur avec boucle de rétroaction interne (25%) |
| **20** | `20 PITCH CHANGE C` | PitchChange | **Micro-Detune stéréo symétrique** (`+cents` à gauche, `-cents` à droite) |
| **21** | `21 FREEZE A` | Freeze | **Sampler One-Shot** (`10–1000 ms`), auto-trig sur seuil ou bouton `TRIGGER` / MIDI |
| **22** | `22 FREEZE B` | Freeze | **Sampler Loop/Hold** manuel avec transposition MIDI (`C3=60`) + `SMP PITCH` (`±12 st`) |
| **23** | `23 PAN` | AutoPan | Panoramique automatique gauche-droite à puissance constante (`0.1–20 Hz`) |
| **24** | `24 VIBRATO` | Vibrato | Modulation de hauteur pure (100% Wet par défaut) |
| **25** | `25 ADR/NOISE GATE` | NoiseGate | Porte de bruit avec maintien (`10–1000 ms`) et déclenchement manuel |
| **26** | `26 COMP/LIMITER` | Compressor | Compresseur *Soft-Knee* (6 dB) avec mode Limiteur (`INF:1` au-delà de 95%) |
| **27** | `27 PARAMETRIC EQ` | ParametricEQ | Égaliseur paramétrique en cloche (`80 Hz` à `8 kHz`, `±15 dB`) |
| **28** | `28 DISTORTION` | Distortion | Saturation asymétrique double étage + filtre passe-bas `TONE` (`0.8–8 kHz`) |
| **29** | `29 TRIGGERED PAN` | TriggeredPan | Balayage panoramique déclenché par l'attaque du signal ou `TRIGGER` |
| **30** | `30 FLANGE+GATE` | FlangeGate | Combinaison série d'un Flanger stéréo et d'un Noise Gate déclenché |

---

## 4. Compilation et Packaging

### Compilation rapide macOS
```bash
cd ~/SPX90_VST3
./build.sh
```

### Génération de l'installateur macOS (`.pkg` Universal arm64 + x86_64)
```bash
cd ~/SPX90_VST3
./build_pkg.sh
```
* Artefact produit : `SPX90_DSP_v2.1.1_macOS.pkg`
* Destinations d'installation (sélectionnables via le bouton *Personnaliser* de l'installateur) :
  * `/Library/Audio/Plug-Ins/VST3/SPX90_DSP.vst3`
  * `/Library/Audio/Plug-Ins/Components/SPX90_DSP.component`
  * `/Applications/SPX90_DSP.app` (Application autonome avec icône personnalisée)
* **Contournement Gatekeeper (si non signé)** :
  ```bash
  xattr -cr SPX90_DSP_v2.1.1_macOS.pkg
  ```

### Compilation Windows (x64)
```bat
cmake -B build_win -G "Visual Studio 17 2022" -A x64
cmake --build build_win --config Release --parallel
```
Copier ensuite `SPX90_DSP.vst3` dans `C:\Program Files\Common Files\VST3\`.

---

## 5. Licence

Ce projet est distribué gratuitement sous licence libre **GNU General Public License v3.0 (GPLv3)** (voir le fichier [LICENSE](LICENSE)), conformément aux conditions d'utilisation Open Source du framework **JUCE**. Vous êtes libre de l'utiliser, de le modifier et de le redistribuer sous les mêmes termes.
