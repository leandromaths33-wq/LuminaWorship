# Lumina Worship — Suite VST3 / AU / Standalone para Guitarra

Pedaleira completa em **C++20 / JUCE 8** voltada para sonoridades **Clean, Ambient e Worship**.

## Cadeia de Sinal

`Input Gain` → **`Tuner` (YIN)** → **`Noise Gate`** → **`Compressor`** → **`Octave / Sub`** → **`Overdrive / Fuzz`** → **`Amp & Cab Sim / Custom IR`** → **`Mod / Harmonic Trem`** → **`Stereo Delay`** → **`Ambient / Shimmer Reverb`** → `Output Gain`

## Recursos Incluídos

- **Afinador Cromático (Tuner)** — Detecção de pitch YIN lock-free, medidor em cents, frequência em Hz e botão **Mute**.
- **Noise Gate** — Histerese suave que corta ruído sem matar *swells* de volume.
- **Compressor** — Estilo óptico/estúdio com **Blend** paralelo e medidor de **Gain Reduction (GR)**.
- **Octave / Sub-Bass** (novo!) — Inspirado em POG / Luminary: **Sub -1 (-12st)**, **Oct +1 (+12st)**, **Dry** e **Tone**.
- **Overdrive / Fuzz** (oversampling 2x, curva de ganho refinada):
  - *Transparent* (estilo Morning Glory / Bluesbreaker com blend limpo)
  - *Mid-Hump (TS)* (estilo Tube Screamer suave)
  - *Velvet Fuzz* (fuzz quente com sustain longo)
- **Amp & Cab Sim** (oversampling 2x, timbres refinados):
  - Amps: **Chime 30** (AC30), **Twin Clean** (Fender Twin), **Boutique** (Matchless/Dumble)
  - Gabinetes embutidos: **2x12 Alnico Blue**, **2x12 Jensen Clean**, **4x12 Warm**
  - **Custom IR Loader**: carregue seus próprios arquivos `.wav` / `.aif` / `.aiff` / `.flac` via convolução estéreo em tempo real!
- **Mod / Trem**:
  - *Dimension Chorus* (estéreo amplo em quadratura)
  - *Ambient Phaser* (all-pass estéreo de 4 estágios)
  - *Harmonic Trem* (novo! tremolo harmônico split-band estéreo estilo Brownface)
- **Stereo Delay**: *Stereo Tape* e *Ping-Pong*, **BPM Sync** (`1/4`, **`1/8D`**, `1/8`, `1/4T`, `1/16`), wow/flutter, tone e **Trails**.
- **Ambient Reverb**: **Shimmer** (+12st mais aveludado entre 380 Hz e 4,8 kHz), **Ambient Hall**, **Spring**, **Freeze** infinito e **Trails**.
- **9 Presets de Fábrica**: *Sunday Shimmer*, *Crystal Clean*, *Cathedral Organ*, *Vintage Tremolo*, *Ambient Swells*, *Edge of Breakup*, *Atmospheric Phaser*, *Worship Lead*, *Velvet Fuzz Pad* + salvar/carregar presets `.lumina` em XML.

## Baixar o `.exe` e `.vst3` prontos (Windows / macOS / Linux)

O workflow [`.github/workflows/build.yml`](.github/workflows/build.yml) compila automaticamente no GitHub Actions:
- **Windows x64**: `Lumina Worship.exe` (Standalone) + `Lumina Worship.vst3`
- **macOS**: `Lumina Worship.app` + `Lumina Worship.vst3` + `Lumina Worship.component` (AU)
- **Linux x64**: `Lumina Worship` + `Lumina Worship.vst3`

Basta abrir a aba **Actions** do repositório no GitHub, entrar no build mais recente e baixar o artifact do seu sistema.

### Onde instalar o plugin no PC
- **Windows (VST3)**: `C:\Program Files\Common Files\VST3\Lumina Worship.vst3`
- **Windows (Standalone)**: execute `Lumina Worship.exe` diretamente!
- **macOS (VST3)**: `/Library/Audio/Plug-Ins/VST3/Lumina Worship.vst3`
- **macOS (AU)**: `/Library/Audio/Plug-Ins/Components/Lumina Worship.component`
- **Linux (VST3)**: `~/.vst3/Lumina Worship.vst3`

## Como Compilar Manualmente

```bash
# Windows (Visual Studio 2022)
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel

# macOS
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel

# Testes DSP
ctest --test-dir build -C Release --output-on-failure
```
