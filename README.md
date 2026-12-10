# nanoTab

**NanoVNA a distanza: misuri l'antenna da dove vuoi, lo strumento resta dove serve.**
*Remote NanoVNA: measure your antenna from anywhere — the instrument stays where it is needed.*

Firmware per **M5Stack Tab5** che comanda un **NanoVNA-H** collegato via USB e mette tutte le misure su una **pagina web** accessibile da smartphone, tablet o PC.

![nanoTab - schermata di avvio](docs/splash.png)

<p align="center">
  <img src="docs/web_swr.png" width="300" alt="Pagina web: grafico SWR e letture">
  &nbsp;&nbsp;
  <img src="docs/web_comandi.png" width="300" alt="Pagina web: bande e comandi dello sweep">
</p>
<p align="center"><i>La pagina web su iPhone, collegato alla rete del Tab5 / The web page on an iPhone, connected to the Tab5 network</i></p>

🇬🇧 [English below](#english)

---

## 🇮🇹 Italiano

### L'idea: misure e prove a distanza

La vera forza di nanoTab è che **non devi stare vicino al NanoVNA**.

Il NanoVNA va collegato **direttamente al punto da misurare**: alla base dell'antenna, al balun in cima al palo, sul tetto, alla loop magnetica in giardino. Il Tab5 sta accanto a lui. Tu resti dove ti serve: in stazione, sotto il palo con lo smartphone in mano, o mentre accorci il filo del dipolo. Sullo schermo del telefono vedi in tempo reale SWR, impedenza e risonanza.

Così puoi:

- **Tarare un'antenna mentre la modifichi**, guardando la curva SWR che si sposta sul telefono, senza salire e scendere dalla scala per leggere lo schermo del NanoVNA.
- **Misurare al punto di alimentazione** e non in fondo a 20 m di cavo, che falsa la lettura.
- **Lasciare lo strumento all'aperto** (antenna verticale, loop, palo telescopico POTA) e controllarlo dal riparo o dalla stazione.
- **Fare prove ripetute**, memorizzare una traccia di riferimento e confrontare il "prima" e il "dopo" di ogni modifica.
- **Mostrare le misure a più persone** contemporaneamente: in sezione, a un corso, in un video.

### Cosa fa

**Schermo del Tab5**
- Grafici SWR, return loss, R / X / |Z| e carta di Smith
- Risonanza, SWR minimo, impedenza, return loss, larghezza di banda a SWR 2 e 1.5
- Cursore che segue il dito sul grafico
- Tasti per le bande radioamatoriali da 160 m a 70 cm, più HF completo
- **MENU** completo: sweep (con tastierino numerico per inizio/fine, zoom, centra, sposta, punti), traccia di riferimento, calibrazione guidata, salvataggio su **microSD** (.s1p, .csv, foto dello schermo .bmp), WiFi con **QR code** da inquadrare col telefono
- Rotazione automatica orizzontale/verticale con il giroscopio
- Supporto della tastiera **Tab5 Keyboard** (opzionale)
- Interfaccia in **italiano o inglese** (dal MENU o col tasto L)
- **MENU → IMPOSTAZ.**: nome e password della rete WiFi creata dal Tab5 (tastiera a schermo o Tab5 Keyboard) e **segnale acustico SWR** tipo sensore di parcheggio — bip sempre più fitti e acuti man mano che l'SWR scende, suono continuo quando l'antenna è accordata; soglie impostabili (predefinite: bip sotto **3.0**, continuo sotto **1.2**) e volume da 1 a 10

**Pagina web** (smartphone, tablet, PC — nessuna app da installare)
- Gli stessi grafici, più il return loss, con cursore al tocco
- Comando completo dello sweep: bande, inizio/fine, punti (fino a 1001), RUN/HOLD, misura singola, centra, zoom
- Traccia di riferimento per confrontare le modifiche
- Esportazione in **Touchstone .s1p**, **.csv** e **.png**
- Calibrazione guidata (OPEN / SHORT / LOAD / THRU)
- Console per inviare qualsiasi comando al NanoVNA
- Configurazione WiFi dal browser
- Funziona anche **senza internet**: il Tab5 può creare la sua rete WiFi
- Pagina in **italiano o inglese** (tasto IT/EN)
- L'intervallo impostato (dal Tab5 o dalla pagina) viene applicato anche sullo schermo del NanoVNA

### Hardware

| Componente | Note |
|---|---|
| M5Stack Tab5 | ESP32-P4 + ESP32-C6 (WiFi) |
| NanoVNA-H (2.8") | consigliato il firmware DiSlord recente; supportato anche il vecchio 0.2.x |
| Cavo USB | dalla porta **USB-A** del Tab5 al NanoVNA |
| Tab5 Keyboard | opzionale |

### Installazione rapida (senza compilare)

Nella cartella [`bin/`](bin) trovi il firmware già compilato:

- **`nanoTab_v0.5_merged.bin`** (16 MB) — immagine completa: copiala sulla microSD e installala con **M5Launcher**, oppure scrivila all'indirizzo `0x0` con esptool / M5Burner
- **`nanoTab_v0.5.bin`** — solo l'applicazione (per chi aggiorna una partizione app)
- nella stessa cartella resta anche la versione precedente (v0.4.2)

### Compilazione

- Arduino IDE 2.x, scheda **M5Tab5** (pacchetto M5Stack 3.3.x)
- *USB Mode*: **Hardware CDC** (la porta USB-A resta libera per il NanoVNA)
- Librerie: **M5Unified**, **M5GFX** (SD e WiFi sono incluse nel pacchetto della scheda); opzionale **M5Unit-KEYBOARD** per la tastiera (senza, compila lo stesso)
- Apri `nanoTab/nanoTab.ino`

### Primo avvio

1. Accendi il Tab5 e collega il NanoVNA alla porta USB-A.
2. Il Tab5 crea la rete WiFi **`nanoTab`** (password **`nanovna73`**, modificabili da MENU → IMPOSTAZ.).
3. Collegati con il telefono e apri **http://192.168.4.1**.
4. Da **WiFi → Cerca reti** puoi inserire la rete di casa: dopo il riavvio la pagina è su **http://nanotab.local** o sull'indirizzo IP mostrato in alto sul Tab5.

### Tastiera Tab5 Keyboard

| Tasto | Funzione |
|---|---|
| ← → | cursore |
| ↑ ↓ | banda precedente / successiva |
| Spazio | RUN / HOLD |
| V | cambia vista |
| S | misura singola |
| C | centra sulla risonanza |
| + / − | zoom |
| R | ruota lo schermo (blocca il giroscopio) |
| L | lingua italiano / english |
| B | segnale acustico SWR acceso / spento |
| A | torna alla rotazione automatica |
| Esc | toglie il cursore / chiude il menu |
| M | apre / chiude il menu |
| Tab | scheda successiva del menu |
| cifre, punto, Invio | scrivono la frequenza nel tastierino |

### Stato del progetto

🚧 **In sviluppo.** Versione attuale: **v0.5** — provata su Tab5 + NanoVNA-H con firmware DiSlord 1.2.46.

**Novità v0.5:** nuova scheda IMPOSTAZ. nel MENU: nome e password della rete del Tab5 con tastiera a schermo, segnale acustico SWR con soglie e volume impostabili (tasto B con la Tab5 Keyboard).

**v0.4.1–v0.4.2:** interfaccia italiano / english sul Tab5 e sulla pagina web; l'intervallo impostato viene applicato anche sullo schermo del NanoVNA; corretto lo sfasamento delle risposte all'avvio (versione mostrata come "NanoVNA Shell").

Versione gemella per **M5Stack Cardputer ADV**, con lo stesso controllo web e un riepilogo essenziale sul display: **[nanoAdv](https://github.com/PaoloIU1OLR/NanoADV)**.

---

<a name="english"></a>
## 🇬🇧 English

### The idea: remote measurements and tests

The real point of nanoTab is that **you don't have to stand next to the NanoVNA**.

Connect the NanoVNA **right at the point you want to measure** — the antenna feedpoint, the balun at the top of the mast, the roof, the magnetic loop in the garden — with the Tab5 beside it. You stay wherever you need to be: in the shack, under the mast with your phone, or while trimming the dipole wire. Your phone shows SWR, impedance and resonance in real time.

This lets you:

- **Tune an antenna while you adjust it**, watching the SWR curve move on your phone, without climbing up and down to read the NanoVNA screen.
- **Measure at the feedpoint**, not at the far end of a long coax run that skews the reading.
- **Leave the instrument outdoors** (vertical, loop, POTA telescopic mast) and control it from shelter or the shack.
- **Repeat tests**, store a reference trace and compare "before" and "after" each change.
- **Share live measurements** with several people at once: at the club, in a class, on video.

### Features

**Tab5 screen:** SWR, return loss, R / X / |Z| and Smith chart; resonance, minimum SWR, impedance, 2:1 and 1.5:1 bandwidth; touch cursor; ham band buttons 160 m – 70 cm plus full HF; full **MENU** (sweep with numeric keypad, zoom, center, shift, points; reference trace; guided calibration; **microSD** export of .s1p, .csv and .bmp screenshots; WiFi info with **QR codes**); automatic portrait/landscape rotation (gyro); optional **Tab5 Keyboard**; Italian / English interface (MENU or L key); **MENU → SETTINGS**: name and password of the Tab5's own WiFi network (on-screen keyboard or Tab5 Keyboard) and a parking-sensor style **SWR beeper** — faster, higher beeps as SWR drops, steady tone when tuned, adjustable thresholds (default: beeps below **3.0**, steady below **1.2**) and volume 1-10 (B key toggles it).

**Web page** (phone, tablet, PC — no app needed): same charts plus return loss; full sweep control (bands, start/stop, up to 1001 points, run/hold, single, center, zoom); reference trace; **Touchstone .s1p**, **.csv** and **.png** export; guided calibration; raw NanoVNA command console; WiFi setup from the browser; Italian / English (IT/EN button); the selected range is also applied to the NanoVNA's own screen; works **offline** in access point mode.

### Hardware

M5Stack Tab5 · NanoVNA-H 2.8" (recent DiSlord firmware recommended, old 0.2.x supported) · USB cable from the Tab5 **USB-A** port · optional Tab5 Keyboard.

### Quick install (no compiling)

Prebuilt firmware is in [`bin/`](bin): **`nanoTab_v0.5_merged.bin`** (16 MB full image, for M5Launcher from microSD or flashing at `0x0`) and **`nanoTab_v0.5.bin`** (app only). The previous version (v0.4.2) is kept in the same folder.

### Build

Arduino IDE 2.x, board **M5Tab5** (M5Stack package 3.3.x), *USB Mode* **Hardware CDC**. Libraries: **M5Unified**, **M5GFX**, optional **M5Unit-KEYBOARD**. Open `nanoTab/nanoTab.ino`.

### First start

The Tab5 creates the WiFi network **`nanoTab`** (password **`nanovna73`**, both changeable in MENU → SETTINGS). Connect and open **http://192.168.4.1**. Use **WiFi → Cerca reti** to join your home network; then open **http://nanotab.local** or the IP shown on the Tab5.

### Status

🚧 **Work in progress** — current version **v0.5**, tested on Tab5 + NanoVNA-H with DiSlord firmware 1.2.46.

**New in v0.5:** new SETTINGS tab in the MENU: name and password of the Tab5's WiFi network with on-screen keyboard, SWR beeper with adjustable thresholds and volume (B key on the Tab5 Keyboard).

**v0.4.1–v0.4.2:** Italian / English interface on the Tab5 and the web page; the selected range is also applied to the NanoVNA's own screen; fixed a response misalignment at startup.

Twin version for **M5Stack Cardputer ADV**: **[nanoAdv](https://github.com/PaoloIU1OLR/NanoADV)**.

---

## Autore / Author

**Paolo IU1OLR** — [YouTube @iu1olr](https://youtube.com/@iu1olr) — GitHub [@PaoloIU1OLR](https://github.com/PaoloIU1OLR)

Se il progetto ti è utile, una donazione è sempre gradita / If you find it useful, donations are welcome: [paypal.me/PaoloRendano](https://paypal.me/PaoloRendano)

## Licenza / License

Uso **solo non commerciale** — vedi [LICENSE](LICENSE).
*Non-commercial use only — see [LICENSE](LICENSE).*
