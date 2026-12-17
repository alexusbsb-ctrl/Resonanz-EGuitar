# Resonanz e-Guitar

Plugin VST3 de guitarra eletrica por modelagem fisica, no molde do AmpliTube.
Sem samples de guitarra: cada corda e uma guia de onda digital, o captador e um
filtro em pente, e o pre-amp, a equalizacao e o gabinete sao modelos de DSP.

- Fabricante: Resonanz Audio
- Formato: VST3 instrumento (VST3i), sem Standalone
- Plataforma de build: Windows 10/11 x64 (CI: GitHub Actions, windows-2022)
- Framework: JUCE 8.0.4 via FetchContent, C++17, CMake 3.22+

## Cadeia de sinal

1. StringBank: 6 vozes de corda por guia de onda digital (linha de atraso
   fracionaria, filtro de laco, excitacao por ruido filtrado, decaimento por
   perda de laco).
2. Captador: filtro em pente com posicao variavel (single-coil brilhante,
   humbucker encorpado).
3. AmpStage: pre-amp com saturacao tanh enviesada (+30 dB de ganho maximo),
   graves em 110 Hz, medios em 720 Hz, agudos em 3,2 kHz e presenca em 2,6 kHz.
4. Gabinete: passa-alta 78 Hz, passa-baixa 5,4 kHz e corte em 3,3 kHz.
5. SafetyStage: ultimo estagio do processBlock.

## Saida blindada (SafetyStage)

Roda depois do gabinete, em cada canal, e e a ultima coisa que toca o buffer:

- Guarda de NaN/Inf: valor invalido vira 0 e e contado no editor.
- Flush de denormais: qualquer amostra abaixo de 1e-18 vira 0.
- Bloqueio de DC com coeficiente 0,9995.
- Limiter: ataque 2 ms, release 150 ms, teto em -0,8 dBFS.
- Soft clip tanh seguido de teto rigido em 0.999.
- Alem disso o processBlock abre com juce::ScopedNoDenormals.

## Build local (Windows)

Requisitos: Visual Studio 2022 com a carga de trabalho "Desenvolvimento para
desktop com C++", CMake 3.22+ e Git.

    git clone https://github.com/SEU-USUARIO/resonanz-eguitar.git
    cd resonanz-eguitar
    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --target ResonanzEGuitar_VST3

O primeiro configure baixa o JUCE (FetchContent) e leva alguns minutos.

## Instalacao

Copie a pasta

    build/ResonanzEGuitar_artefacts/Release/VST3/Resonanz e-Guitar.vst3

para

    C:\Program Files\Common Files\VST3

Depois reescaneie os plugins no seu DAW. Para o build copiar sozinho para a
pasta comum, configure com -DRESONANZ_COPY_PLUGIN=ON (desligado por padrao:
em CI essa copia falha por falta de permissao).

No Reaper o plugin aparece na lista de instrumentos virtuais (VST3i). Para
tocar, use Track > Insert virtual instrument on new track e escolha
"Resonanz e-Guitar": ele nao tem entrada de audio, apenas saida estéreo, e as
notas vem do controlador MIDI ou do teclado virtual do Reaper
(View > Virtual MIDI keyboard).

A interface do plugin e o editor padrao do JUCE: ele lista os oito controles
(ganho, graves, medios, agudos, presenca, sustento, captador e volume). O
editor desenhado a mao ficou apenas na pagina web, que nao depende do host.

## CI: somente Windows

O workflow em .github/workflows/build-windows.yml roda apenas em windows-2022,
uma imagem fixa que ja traz o Visual Studio 2022 com a carga de trabalho C++.
O configure usa o gerador "Visual Studio 17 2022" (-A x64): a imagem fixa ja
traz o VS 2022 com a carga de trabalho C++ e o proprio gerador inicializa o
MSVC. Antes o configure usava Ninja e falhava com "Missing variable is:
CMAKE_C_COMPILE_OBJECT" quando o ambiente do compilador nao estava completo
naquele passo.

O pipeline compila apenas o alvo ResonanzEGuitar_VST3, confere se o bundle
.vst3 foi realmente gerado e publica o artefato
ResonanzEGuitar-VST3-Windows-x64. Standalone e juceaide.exe ficam fora do
pacote. O clone do JUCE fica em cache entre execucoes (build/_deps) e o
configure roda com FETCHCONTENT_UPDATES_DISCONNECTED, entao o build nao depende
de rede para revalidar o JUCE. Nao ha jobs para macOS ou Linux.

Se preferir Ninja, prepare o ambiente do compilador antes do configure (por
exemplo com ilammy/msvc-dev-cmd), use
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
e no build dispense o --config:
    cmake --build build --target ResonanzEGuitar_VST3 --parallel

## Estrutura

    CMakeLists.txt
    Source/PluginProcessor.h        processador e parametros
    Source/PluginProcessor.cpp      processBlock e montagem do grafo
    Source/dsp/Biquad.h             filtros RBJ
    Source/dsp/StringVoice.h        corda por guia de onda + StringBank
    Source/dsp/AmpStage.h           pre-amp, EQ e gabinete
    Source/dsp/SafetyStage.h        limiter/clipper + protecao
    .github/workflows/build-windows.yml

## Licenca

Codigo do projeto sob MIT. JUCE tem licenca propria (GPLv3 ou comercial);
verifique antes de distribuir binarios.


## Interface e teclado virtual

A interface do plugin possui painel escuro inspirado em equipamentos de guitarra e controles giratorios para Drive, Bass, Mid, Treble, Presence, Sustain, Pickup e Master. Na parte inferior ha um teclado MIDI virtual: clique nas teclas para tocar; tambem e possivel usar um controlador MIDI conectado a DAW. Os controles usam AudioProcessorValueTreeState e continuam disponiveis para automacao e salvamento de presets pela DAW.

O plugin continua configurado como instrumento VST3 (sem entrada de audio obrigatoria), com entrada MIDI e saida de audio estereo.


### Compilacao JUCE / MIDI

O CMake vincula explicitamente `juce::juce_audio_devices` junto de `juce_audio_utils` e `juce_dsp`. Os headers de audio devices sao incluidos antes dos helpers MIDI de audio utils para garantir que as declaracoes de listeners MIDI estejam visiveis no MSVC.
