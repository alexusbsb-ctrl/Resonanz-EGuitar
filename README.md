# Resonanz e-Guitar

Plugin VST3 de guitarra eletrica por modelagem fisica, no molde do AmpliTube.
Sem samples de guitarra: cada corda e uma guia de onda digital, o captador e um
filtro em pente, e o pre-amp, a equalizacao e o gabinete sao modelos de DSP.

- Fabricante: Resonanz Audio
- Formato: VST3 + Standalone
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

Depois reescaneie os plugins no seu DAW. Com COPY_PLUGIN_AFTER_BUILD ligado, o
proprio build copia para a pasta comum de VST3.

## CI: somente Windows

O workflow em .github/workflows/build-windows.yml roda apenas em windows-2022,
uma imagem fixa que inclui o Visual Studio 2022 e as ferramentas MSVC x64.
O configure usa explicitamente o gerador "Visual Studio 17 2022" com arquitetura
x64. Antes do configure, o workflow verifica a presenca do Visual Studio e das
ferramentas C++; se estiverem ausentes, falha com uma mensagem objetiva.

O pipeline empacota o .vst3 e o Standalone e publica o artefato
ResonanzEGuitar-Windows-x64. Nao ha jobs para macOS ou Linux.

O build usa a configuracao Release do Visual Studio 2022 e publica o VST3
e o executavel Standalone como artefato do GitHub Actions.

## Estrutura

    CMakeLists.txt
    Source/PluginProcessor.h        processador, parametros, fila de eventos
    Source/PluginProcessor.cpp      processBlock e montagem do grafo
    Source/PluginEditor.h           editor
    Source/PluginEditor.cpp         UI com knobs, cordas e telemetria
    Source/dsp/Biquad.h             filtros RBJ
    Source/dsp/StringVoice.h        corda por guia de onda + StringBank
    Source/dsp/AmpStage.h           pre-amp, EQ e gabinete
    Source/dsp/SafetyStage.h        limiter/clipper + protecao
    .github/workflows/build-windows.yml

## Licenca

Codigo do projeto sob MIT. JUCE tem licenca propria (GPLv3 ou comercial);
verifique antes de distribuir binarios.


## Diagnostico de carregamento em DAWs

O DSP agora protege a linha de atraso contra chamadas de processamento antes de
`prepareToPlay`, valida dimensoes dos buffers e limita taxas de amostragem a uma
faixa suportada antes de calcular coeficientes. Isso reduz riscos de acesso fora
dos limites e coeficientes invalidos durante a inicializacao do host.

A validacao final ainda deve ser feita na DAW de destino: o carregamento VST3
depende tambem do host, do sistema e do caminho de instalacao do plugin.
