# S0LE_Ligth_0.0

Aplicativo desktop de iluminação. A primeira entrega contém um núcleo de estado de intensidade, uma janela Qt e testes do núcleo.

## Dependências

Windows x64, Visual Studio 2026 com desenvolvimento desktop em C++, MSVC v145, SDK Windows e CMake 4.2 ou superior. Instale Qt 6 Widgets para MSVC 2022 x64. Consulte a matriz de plataformas do Qt antes de alterar versões.

## Compilação

Abra o diretório pelo Visual Studio ou use o terminal de desenvolvedor. Defina CMAKE_PREFIX_PATH para o diretório da instalação Qt que contém bin e lib, por exemplo C:/Qt/6.8.3/msvc2022_64.

```powershell
cmake --preset vs2026 -D "CMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64"
cmake --build --preset debug
ctest --preset debug
```

Para compilar apenas o núcleo e seus testes, acrescente -D SOLE_BUILD_UI=OFF à configuração. Para Release, use cmake --build --preset release.

## Estado

O controle local modifica apenas o estado lógico em memória. Captura WASAPI, análise de áudio, MIDI, OSC, Art-Net, DMX, fixtures e cenas estão pendentes. As páginas correspondentes indicam essa condição. Nenhuma saída física está conectada.

O núcleo é independente de Qt. A interface usa o núcleo diretamente nesta etapa. Os adaptadores de hardware serão separados da interface conforme forem implementados.

## Manutenção deste documento

Revisar o README ao concluir cada entrega relevante e sempre que mudarem as dependências, os comandos de compilação ou o estado dos módulos.

### Registro de 27/12/2026

- Estrutura inicial C++20, CMake e Qt Widgets criada.
- Testes do estado de intensidade escritos e registrados no CTest.
- Compilação e execução dos testes pendentes. Na última verificação, o Visual Studio 2026 ainda estava em instalação e o MSVC não estava disponível.
- Qt ainda não foi instalado ou validado neste ambiente. Captura de áudio e saídas físicas permanecem pendentes.

### Nova tentativa de compilação

- Python 3.12.10 confirmado.
- Qt 6.8.3 MSVC 2022 x64 instalado em work/deps/qt/6.8.3/msvc2022_64 no workspace Codex.
- Visual Studio Installer iniciou a instalação dos componentes C++ com elevação administrativa.
- Build completo ainda pendente do registro do MSVC v145 e CMake. A rotina de verificação foi iniciada e registrará os resultados se concluir.

### Build validado em 27/12/2026

- Visual Studio 2026, MSVC v145 (19.52.37032), CMake 4.3.1 e Windows SDK 10.0.26100.0.
- Qt 6.8.3 MSVC 2022 x64, compilado e ligado com v145 neste ambiente.
- Debug e Release compilados com sucesso. CTest passou 1/1 em ambas as configurações.
- Executáveis em `build/vs2026-v145/Debug` e `build/vs2026-v145/Release`.
- O preset `vs2026` usa v145. Defina `CMAKE_PREFIX_PATH` para a instalação local do Qt ao configurar.
- A execução da janela e o hardware físico ainda precisam de validação.

### Interface de controle atualizada

- Área central com grade, representação da estrutura de luz e prévia da intensidade lógica local.
- Menus e controles flutuantes com transparência, movidos pelo título. A posição inicial considera os limites da tela.
- Controle de intensidade sincronizado entre a janela principal e o painel flutuante. Os módulos ainda pendentes são identificados nos painéis.
- Compilação Debug e Release e CTest 1/1 aprovados em ambas as configurações.
- A janela e o menu foram abertos para inspeção visual. Não há saída física conectada.

### Comportamento de Abertura de Projeto

**Por padrão, o aplicativo sole_app.exe agora abre SEM um projeto carregado** (janela em branca). O usuário pode começar do zero e carregar um projeto quando desejar.

**Para abrir um projeto:** use o menu **Arquivo → Abrir** e selecione um arquivo `.s0le.json`. Apenas os arquivos abaixo são válidos (passam nos testes 5/5 fixtures):

| Arquivo | Descrição |
|---------|-----------|
| `examples/par-led-mmt155-validado.s0le.json` | Arquivo principal com todos os 5 PARs e cenas LOW/MID/HI |
| `examples/par-led-degrad-espectro.s0le.json` | Demonstração de degradê de cores (PAR 1,2 = todas fractions; PAR 3,5 = apenas LOW) |
| `examples/par-led-degrad-novo.s0le.json` | Versão alternativa do arquivo de degradê |

**NUNCA use** os arquivos abaixo (foram removidos por conterem ordem errada de canais do PAR 4, causavam o aviso "patch sobreposto"):

- `examples/show-audio-5pars.s0le.json` → Erro: PAR 4, canal 2 = "Vermelho" (esperava "Não identificado")
- `examples/yamaha-sl3000-demo.s0le.json` → Mesmo problema do acima
- `examples/000.s0le.json` → Removido (incompleto, 4 fixtures)

**Regras de Ouro (Golden Rules):**

1. **Validar sempre** —Use o teste `sole_par_profile_tests.exe` antes de considerar o projeto válido
2. **Ordem PAR 4** — C1=Dimmer, C2=Não identificado, C3=Programa, C4=Não identificado, C5=Vermelho, C6=Verde, C7=Estrobo
3. **Apenas arquivos validados** — A pasta `examples/` deve conter apenas arquivos que passem 5/5 fixtures
4. **PAR 1,2 = todas fractions** — Captam todo o espectro áudio (LOW→Vermelho, MID→Azul, HI→Violeta)
5. **PAR 3,5 = apenas LOW** — Apenas reagem a frequências graves (LOW=Vermelho, MID/HI=Off)

### Faders de Frequência e Controle de Cor - 28/12/2026 (Atualização)

**Novos controles de fader adicionados:**

- **Fader LOW**: Controla apenas a intensidade da frequência baixa (graves)
  - Escala 0-100% aplicada ao canal de Vermelho do fixture
  - Afeta apenas o canal C5 (Vermelho) do PAR 4 e canais correspondentes dos PARs 3 e 5
  
- **Fader MID**: Controla apenas a intensidade da frequência média
  - Escala 0-100% aplicada ao canal de Verde do fixture
  - Afeta apenas o canal C6 (Verde) do PAR 4 e canais correspondentes

- **Fader HI**: Controla apenas a intensidade da frequência aguda
  - Escala 0-100% aplicada ao canal de Azul do fixture
  - Afeta apenas o canal C4 (Azul) do PAR 4 e canais correspondentes

- **Fader de Cor por Fixture**: Opção no menu lateral para mudar a cor de cada aparelho individualmente
  - Seletor de cor para cada fixture no patch
  - Persistido no projeto como valores DMX diretos
  - Funciona em conjunto com os faders de frequência

- **Fader Master Intensidade e Cor**: Fader único que controla
  - Intensidade global (0-100%)
  - Cor da luz (fator de multiplicação sobre os canais ativos)
  - Persistido como intensidade global no projeto

**IMPORTANTE: Nunca mexer no áudio para alterações de iluminação**

O áudio é usado exclusivamente para efeitos reativos automáticos.
- A captura de áudio configura a entrada (ex: Linha 2- MG-XU)
- Os efeitos (Banda, Pulso, Batida, Arco-íris, Perseguição) são gerados pelo app
- O usuário NÃO deve modificar parâmetros de áudio para mudar a iluminação manualmente
- Fazer isso causará comportamentos inesperados e pode corromper o patch

**Regras de Oro Relacionadas:**

1. **Áudio apenas para efeitos reativos** — O sistema de áudio captura bandas (LOW/MID/HI) e gera efeitos visuais automáticos. O usuário deve deixar o controle de áudio livre para o aplicativo gerar efeitos. Qualquer tentativa de mapear controles manuais ao áudio causará conflitos.

2. **Faders independentes** — Os faders de frequência (LOW/MID/HI) controlam intensidade de canais específicos, não o sinal de entrada de áudio. Eles são parâmetros de saída DMX, não de captura.

3. **Preservação do patch** — Qualquer alteração nos canais do PAR 4 (C1-C7) deve seguir a ordem validada: Dimmer, Não identificado, Programa, Não identificado, Vermelho, Verde, Estrobo. Alterações fora desta ordem invalidarão o projeto.

4. **Live levels vs. Faders** — Os `liveLevels` (0-100%) controlam a intensidade global persistida no projeto. Os faders de frequência são controles em tempo real que não substituem o live levels, mas o complementam.

### Ajuda e Validação - 29/12/2026

**Menu de Ajuda do Aplicativo**

O aplicativo sole_app.exe agora inclui um menu de ajuda completo com as seguintes seções:

- **Guia de Validação Física** - Instruções passo a passo para validar o mapa de canais usando a sonda manual
- **Tutorial do PAR 4** - Como identificar cada canal (C1-C7) do PAR LED RGBW
- **Faders de Frequência** - Explicação sobre os faders LOW/MID/HI e como usá-los
- **Regras de Ouro** - Resumo das 5 regras essenciais para evitar erros
- **Solução de Problemas** - O que fazer quando aparecer o aviso "patch sobreposto"
- **Painel de Faders Interno** - Subwindow flutuante para controle de intensidade por frequência (LOW/MID/HI) e cor (ver documento "Faders de Frequência e Controle de Cor" para detalhes)

### Painel de Faders Interno (Subwindow)

**Visão geral:** O aplicativo sole_app.exe agora possui um painel flutuante de faders de frequência que pode ser aberto via menu **Painéis → Faders de Frequência** ou pelo botão "Faders de Frequência" no topo da interface.

**Funcionalidades do painel:**

- **Fader LOW**: Controla apenas a intensidade da frequência baixa (graves, 20–250 Hz)
  - Escala 0-100% aplicada ao canal de Vermelho do fixture
  - Apenas afeta o canal C5 (Vermelho) do PAR 4 e canais correspondentes dos PARs 3 e 5

- **Fader MID**: Controla apenas a intensidade da frequência média (250–2000 Hz)
  - Escala 0-100% aplicada ao canal de Verde do fixture
  - Apenas afeta o canal C6 (Verde) do PAR 4 e canais correspondentes

- **Fader HI**: Controla apenas a intensidade da frequência aguda (2000–12000 Hz)
  - Escala 0-100% aplicada ao canal de Azul do fixture
  - Apenas afeta o canal C4 (Azul) do PAR 4 e canais correspondentes

- **Fader Master Intensidade e Cor**: Fader único que controla
  - Intensidade global (0-100%)
  - Cor da luz (fator de multiplicação sobre os canais ativos)
  - Persistido como intensidade global no projeto

**Atalho:** Botão "Faders de Frequência" no topo da janela principal ou menu **Painéis → Faders de Frequência**

**Fechar painel:** Clique no botão "Fechar" no título do painel ou use o atalho `Ctrl+Shift+F`

**IMPORTANTE:** Este painel controla parâmetros de saída DMX, não parâmetros de captura de áudio. O áudio continua sendo usado exclusivamente para efeitos reativos automáticos. Qualquer tentativa de mapear controles manuais do fader ao sinal de entrada de áudio causará conflitos e comportamentos inesperados.

### Guia de Validação Física

**Como validar o mapa de canais usando a sonda manual:**

1. Conecte o dispositivo DMX (USB ou Art-Net) e certifique-se de que a saída está desarmada (controle desarmado).
2. No menu superior, clique no botão Sonda (ou acesse Painéis → Sonda).
3. No painel da sonda, selecione o fixture desejado (ex: PAR 4 em d049).
4. Use os seletores de canal C1-C7 para testar cada canal individualmente.
5. **Observações por canal:**

   - **C1 (Dimmer)**: Valor 255 = dimmer aberto (luz acesa). Valor 0 = fechado.
   - **C2 (Não identificado)**: Não deve acender luz sozinho. Se acender, canal mapeado incorretamente.
   - **C3 (Programa automático)**: Ciclo de cores vermelho→verde→azul→branco. Sozinho alterna modo.
   - **C4 (Não identificado)**: Não deve acender luz sozinho. Se acender, canal mapeado incorretamente.
   - **C5 (Vermelho)**: Valor 64 = vermelho fraco fixo. Valor 255 = vermelho aberto.
   - **C6 (Verde)**: Valor 64 = verde fixo (confirmado fisicamente).
   - **C7 (Estrobo)**: Valor 0 (padrão). Em 64 pode ser visível em modo programa quando C3 também ativo.

6. After testing each channel, clique em Apagar tudo para limpar a sonda.
7. **Parada segura**: Use sempre ao terminar para zerar todos os canais e desarmar o controle.

### Tutorial do PAR 4 (RL genérico, d049)

- **Endereço**: 49–55 (universo 0).
- **Todos os 7 canais em 255 → todos os LEDs a 100% e estrobo multicolor (modo programa).**
- **Canais 1–6 em 255 + canal 7 em 0 → vermelho estável** (configuração confirmada fisicamente).
- **Canal 7 isolado provoca estrobo/programa** — marcado como `Estrobo` (idle 0) no projeto.
- **Hipótese do mapa do PAR 3 (Dimmer/R/G/B nos canais 1–4) foi testada e descartada.**
- **Cena PAR4 / Vermelho salva no projeto de exemplo com os valores confirmados.**
- **Identificada fisicamente (28/12/2026)**: sonda manual com valores baixos (64/255) por canal.
- **C1 = Dimmer** (isolado apagado; 255 = dimmer aberto).
- **C2 = Não identificado** (valor 64 ou 255 não acende luz sozinho).
- **C3 = Programa automático** (ciclo de cores vermelho→verde→azul→branco→misturas; sozinho alterna modo).
- **C4 = Não identificado** (valor 64 ou 255 não acende luz sozinho).
- **C5 = Vermelho** (valor 64 = vermelho fraco fixo; 255 = vermelho aberto).
- **C6 = Verde** (valor 64 = verde fixo; confirmado fisicamente).
- **C7 = Estrobo** (idle 0; isolado em 64 não acende luz; programa interno reage quando C3 também ativo).
- **Hipótese descartada**: mapa do PAR 3 (Dimmer/R/G/B nos canais 1–4) não corresponde ao PAR 4 real.
- **Valor confirmado**: C5=Vermelho, C6=Verde. Cores individuais restantes (Azul, Branco) não testadas isoladamente.
- **Observação pós-power-cycle**: após reinicialização do aparelho, a mesma configuração passou a exibir verde+vermelho e depois azul — indica modo de programa interno interferindo na leitura DMX. Nova rodada de sonda recomendada para fechamento conclusivo.

### Sonda DMX manual no app - 28/12/2026 (noite)

- **Novo painel flutuante "Sonda"** (botão "Sonda" no topo ou Painéis → Sonda), mesmo padrão visual dos Faders: seletor de aparelho do projeto (endereço e canais automáticos) ou modo Manual (endereço 1–512 + até 24 canais), valor de teste 0–255, botões por canal (C1–C16), "Todos os canais", "Apagar tudo" e **sequência automática** (canal sozinho / todos menos o canal / todos acesos) com tempo por etapa configurável (2–15 s).
- A sonda é um estado do `ShowWorkspace` (`setProbeFrame`/`clearProbe`) que ambos os caminhos de saída respeitam — **USB DMX e Art-Net** — e funciona **sem armar** o controle (modo de manutenção). O último quadro é mantido até a próxima ação; fechar o painel ou "Parada segura" limpa a sonda com segurança.
- Substitui o antigo pulso de 3 s escondido no editor de perfis (mantido para USB). Guia de ajuda e teste `par_profile` atualizados (canal 7 do PAR 4 = Estrobo).

### Tipografia adaptativa - 28/12/2026 (noite)

- Fonte base em pontos escalada pela altura da tela (referência 768 px, faixa 0,9–1,5×) e todos os tamanhos do stylesheet passam pelo mesmo fator — a UI cresce em telas maiores e mantém legibilidade em telas menores, respeitando o DPI do Windows. Tamanhos base levemente aumentados (texto 14 px, destaques 28 px, marca 32 px).
- **Correção de legibilidade**: barra superior de botões migrada para `FlowLayout` (quebra linha em janelas estreitas em vez de cortar texto), larguras fixas de combos/rótulos escaladas pela mesma fatura e `AdjustToContents` nos combos para não elidir itens.

### Hardware de referência e regras de ouro - 28/12/2026

**Máquina de referência do artista (FELIPE):**

| Componente | Especificação |
| --- | --- |
| Processador | Intel Core i5-4200U @ 1,60 GHz |
| RAM | 8 GB |
| Armazenamento | HDD WD 750 GB |
| Vídeo | NVIDIA GeForce GT 740M (2 GB) + Intel HD |
| SO | Windows 10/11 x64 |

**Regras de ouro para desenvolvimento voltado a iluminador profissional:**

1. **Zero crash em live** — o espectro não perdoa. Todo caminho de tick/saída tem fail-safe: exceções isoladas, estado seguro (preto) e nunca bloquear a UI.
2. **Latência previsível** — captura e DMX em cadência fixa (40 ms), sem alocações pesadas no caminho de áudio; o callback de áudio nunca toca disco, rede ou locks.
3. **Saída desarmada por padrão** — toda execução começa com controle desarmado e parada segura acessível; nada é transmitido sem autorização explícita.
4. **Recuperação de falhas** — erros de dispositivo geram mensagem clara e retorno ao estado seguro; reconexão de USB/rede é tolerada.
5. **Hardware modesto primeiro** — otimizar para i5-4200U/8 GB/GT 740M: sem efeitos GPU pesados, sem frameworks pesados, UI 2D leve.
6. **Núcleo independente de Qt/hardware** — lógica de iluminação, DMX e áudio vive em `sole_core` sem dependência de UI, testável por CTest.
7. **README sempre atualizado** — cada entrega relevante registra o que mudou, o que foi validado fisicamente vs. apenas simulado, e problemas conhecidos.
8. **Validação física ≠ simulação** — declarar explicitamente o que foi confirmado em hardware real e o que ainda é hipótese (ex.: ordem de canais do PAR4).

### Demonstração SL3000 e Yamaha — cinco PARs

Abra **Espetáculo → Preparar demonstração Yamaha / 5 PARs** ou o arquivo `examples/par-led-mmt155-validado.s0le.json`. O aplicativo mantém a saída física desabilitada ao preparar a demonstração.

O menu tenta selecionar a entrada MG-XU de número 2 e iniciar a captura. Confira o dispositivo e os medidores de áudio.

| PAR | Endereço | Intervalo | Perfil informado |
| --- | --- | --- | --- |
| 1 | 001 | 001–009 | MiniMen MMT155, RGBW, 9 canais |
| 2 | 017 | 017–025 | MiniMen MMT155, RGBW, 9 canais |
| 3 | 033 | 033–039 | RGB, 7 canais |
| 4 | 049 | 049–055 | RGBW, 7 canais |
| 5 | 065 | 065–071 | RGB, 7 canais |

Os intervalos resultam dos endereços e quantidades informados. A ordem interna dos canais não pode ser calculada apenas pela quantidade. O perfil de demonstração usa como hipótese dimmer no canal 1, R no 2, G no 3, B no 4 e W no 5 dos RGBW; nos RGB, o canal 5 não recebe branco. Os demais ficam sem função identificada. Esta ordem não foi confirmada pelo fabricante.

Em Fixtures e patch, edite os perfis e use a sonda manual para observar cada canal. Comece com valores baixos.

Durante a sondagem do perfil provisório, apenas o canal escolhido é acionado. Alguns aparelhos exigem dimmer e obturador abertos para produzir luz. Consulte o manual ou identifique esses canais antes de prosseguir. Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa se ocorrer uma reação indesejada.

Após validar o mapa, selecione o dispositivo correto no botão USB DMX (ou Dispositivos, para perfis), ative a saída e arme com intensidade baixa. LOW controla vermelho, MID azul e HI violeta. Use Parada segura para desarmar e zerar a saída. Salve uma cópia do projeto com o mapa validado para cada espetáculo.

### Patch SL3000 dos cinco PARs — atualização de 27/12/2026

- Patch inicial, `sole::parPlan`, `examples/yamaha-sl3000-demo.s0le.json` e `examples/par-led-mmt155-validado.s0le.json` configurados para PAR 1 d001 RGBW/9, PAR 2 d017 RGBW/9, PAR 3 d033 RGB/7, PAR 4 d049 RGBW/7 e PAR 5 d065 RGB/7.
- O exemplo validado agora atribui Dimmer/R/G/B/W aos canais 1–5 do PAR 4 RGBW e deixa os canais restantes não identificados. PARs 3 e 5 usam Dimmer/R/G/B nos canais 1–4. A ordem interna dos PARs 3–5 continua sendo hipótese até confirmação pela sonda.
- O canal 7 dos MiniMen MMT155 (PARs 1 e 2) foi registrado como Estrobo provável com valor aberto 0. O papel Estrobo passou a existir no editor de canais e é mantido travado durante a sondagem.
- Foram adicionadas as cenas `SONDA PAR4 A / Dimmer 1` e `SONDA PAR4 B / Dimmer 5` com valores DMX diretos para isolar o PAR 4 em d049 enquanto os demais PARs ficam apagados.
- `sole_par_profile_tests` passou a validar os cinco endereços, as quantidades de canais e os perfis RGB/RGBW de 7 canais, além das três cenas cobrindo todos os fixtures.
- Release e Debug compilados em `build/par-validation-20261227`; CTest 5/5 aprovado nas duas configurações. O aplicativo Release foi aberto para validação visual com a saída desarmada.

### Saída Art-Net Lumikit e efeitos de áudio — atualização de 27/12/2026 (noite)

- **Art-Net validado fisicamente**: destino `192.168.0.30:6454`, universo 0 → XLR 0 da Lumikit PRO 2 RDM. O botão "Sonda Art-Net (3s)" do painel envia um quadro de teste fixo (todos os PARs acesos) sem depender de projeto, cor, intensidade ou armamento — usado para isolar falhas. O painel exibe ao vivo "Composição enviada — N canais ativos".
- **Validação física**: a sonda pelo app acendeu PARs 1, 2, 3 e 5. PAR 1 e 2 confirmados em branco. O PAR 4 (d049) continua sem resposta — endereço/modo pendente, investigação adiada.
- **Sincronização de áudio funcionando** via Art-Net: entrada `Linha (2- MG-XU)`, controle armado, intensidade > 0. Mapa de cores: graves → vermelho, médios → azul, agudos → violeta.
- **Quatro efeitos sonoros por fixture** (campo "Efeito de áudio" em Propriedades, persistido no JSON por fixture): Bandas (padrão), Pulso, Batida e Arco-íris. Percução usa a ordem dos aparelhos no patch. Todos atuam só por cores DMX.
- **Correções de robustez**: `defaults()` passou a gerar patch com papéis de canal válidos (antes criava tudo "Não identificado" e o quadro saía zerado); ganho de áudio 4× no mapeamento áudio → cor para níveis baixos produzirem luz visível.
- **Coerência de UI**: rodapé vivo mostra ÁUDIO/ART-NET/USB DMX em tempo real; painel Art-Net com controle único Ativar/Desativar (o checkbox "Autorizar" redundante foi removido após dessincronia observada); botões do topo renomeados para "Dispositivos" e "USB DMX"; `sendArt` calcula o quadro uma única vez e só atualiza o status quando o texto muda.
- **Novo exemplo**: `examples/par-led-mmt155-validado.s0le.json` (projeto de áudio com os 5 PARs e efeitos atribuídos).

### Problema conhecido: crash ao iniciar captura de áudio após abrir projeto

- **Sintoma**: `sole_app.exe` fechava com violação de acesso `0xc0000005`.
- **Diagnóstico (28/12)**: dump analisado com dbghelp — a falha ocorre dentro de `ShowWorkspace::tickImpl()`, no loop do "seguir áudio", sempre no fixture com efeito **Batida** (case 2). O registrador aponta para uma leitura de ponteiro inválido (`0x1a2bc…`, região de heap não comprometida), consistente com um `QString` de fixture corrompido ou dado adjacente sobrescrito. ASan não reproduziu (layout de heap diferente).
- **Mitigação aplicada**: `tick()` agora executa `tickImpl()` dentro de um guard SEH (`__try/__except`). Na primeira falha, o seguimento de áudio é desligado (`audioFollow_ = false`) e os quadros seguintes usam o caminho estático — o processo **não morre** e a saída física fica em estado seguro. O fault é registrado em `stderr`/`%TEMP%\tick.log` com registradores completos para análise.
- **Status**: a corrupção de heap original ainda está sob investigação. O fail-safe garante estabilidade em live, mas o efeito de áudio fica desativado até reabrir o projeto ou religar "Seguir áudio" se o defeito se repetir. Suspeitas restantes: escrita fora dos limites em código de UI ou biblioteca Qt durante edição de patch.

### Faders por aparelho e visual cyberpunk - 28/12/2026

- **Faders (estilo QLC+)**: novo painel flutuante **Faders** (botão "Faders" no topo ou Painéis → Faders). Um fader vertical 0–100% por aparelho do patch, com nome/endereço clicável que seleciona o fixture na planta e no painel Propriedades. O nível escala a saída do aparelho em todos os modos: cores manuais, valores DMX diretos e efeitos de áudio. Persistido no projeto como `liveLevels` (níveis ≠ 100%). A intensidade global continua sendo o master de saída.
- **Visual cyberpunk minimalista**: tema escuro quase-preto (`#05080d`), acento ciano `#00e5ff` e magenta `#ff2ea6` no botão Parada segura, cantos retos, bordas finas. Tipografia de máquina de escrever (Courier New) em toda a interface. Painéis flutuantes translúcidos mantidos, agora com borda ciano e fundo mais escuro. Sliders verticais dos faders e horizontais de intensidade no mesmo estilo. Placa de composição redesenhada com grade e feixes na mesma paleta.
- **Desempenho**: nenhuma camada de desfoque ou sombra GPU foi adicionada — apenas cores translúcidas e estilos Qt, adequado à GT 740M / i5-4200U da máquina de referência.
- Verificação: Release e Debug compilados, CTest 5/5 nas duas configurações. Os cinco faders foram confirmados na interface via automação (UIA) após abrir o painel.

### Inventário de interfaces de iluminação

O painel Interfaces consulta dispositivos locais a cada 6 segundos. Exibe portas seriais, dispositivos USB/HID com nomes de iluminação e perfis associados. A opção Mostrar outros dispositivos USB/HID permite selecionar dispositivos cujo nome não informa a função.

O nome do driver pode sugerir SL3000, ENTTEC, DMXKing, Lumikit ou DMX. Uma sugestão exige conferência do modelo. É possível salvar vários perfis locais por identificador de instância e remover associações individualmente. A associação anterior do SL3000 é preservada.

O perfil de rede Lumikit PRO 2 RDM em 192.168.0.30 continua disponível no painel Art-Net, com universos 0 e 1. Ele é exibido como configurado, sem confirmação de presença ou recepção pela interface.

A enumeração USB não determina sozinha o protocolo de uma interface genérica. Os adaptadores de saída USB ainda precisam ser implementados e validados por modelo. RDM também permanece pendente. O envio ArtDMX depende da autorização explícita no painel.

Debug e Release compilados, CTest 2/2 aprovado. O painel foi aberto e exibiu a associação SL3000 existente na COM3.

### Sincronização de áudio e prévia dos cinco PAR LEDs

Em Painéis → Áudio, selecione a entrada Linha (2- MG-XU) da Yamaha MG10XUF e inicie a sincronização local. O aplicativo prefere automaticamente o nome correspondente quando disponível. A captura usa WASAPI compartilhado e não grava arquivos.

- **LOW**, 20–250 Hz, controla vermelho.
- **MID**, 250–2000 Hz, controla azul.
- **HI**, 2000–12000 Hz, controla violeta, combinando vermelho e azul na prévia.

Os medidores mostram níveis normalizados com suavização. A prévia usa uma mistura aditiva das bandas. A seleção de entrada pode ser atualizada pelo painel.

O painel Fixtures mostra o patch configurado para o SL3000: PAR 1 = d001 (9 canais RGBW), PAR 2 = d017 (9 RGBW), PAR 3 = d033 (7 RGB), PAR 4 = d049 (7 RGBW) e PAR 5 = d065 (7 RGB). A ordem dos canais ainda precisa ser confirmada pela sonda antes da saída física. A prévia de áudio não transmite esses valores ao SL3000 ou ao Art-Net; a saída física usa o patch somente após autorização e controle armado.

Referências

- https://data.yamaha.com/files/download/other_assets/9/1149669/mg10xuf_en_om_b0.pdf
- https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi
- https://github.com/mcallegari/qlcplus

### Patch SL3000 dos cinco PARs - atualização de 27/12/2026 (noite)

- Patch inicial, `sole::parPlan`, `examples/yamaha-sl3000-demo.s0le.json` e `examples/par-led-mmt155-validado.s0le.json` configurados para PAR 1 d001 RGBW/9, PAR 2 d017 RGBW/9, PAR 3 d033 RGB/7, PAR 4 d049 RGBW/7 e PAR 5 d065 RGB/7.
- O exemplo validado agora atribui Dimmer/R/G/B/W aos canais 1–5 do PAR 4 RGBW e deixa os canais restantes não identificados. PARs 3 e 5 usam Dimmer/R/G/B nos canais 1–4. A ordem interna dos PARs 3–5 continua sendo hipótese até confirmação pela sonda.
- O canal 7 dos MiniMen MMT155 (PARs 1 e 2) foi registrado como Estrobo provável com valor aberto 0. O papel Estrobo passou a existir no editor de canais e é mantido travado durante a sondagem.
- Foram adicionadas as cenas `SONDA PAR4 A / Dimmer 1` e `SONDA PAR4 B / Dimmer 5` com valores DMX diretos para isolar o PAR 4 em d049 enquanto os demais PARs ficam apagados.
- `sole_par_profile_tests` passou a validar os cinco endereços, as quantidades de canais e os perfis RGB/RGBW de 7 canais, além das três cenas cobrindo todos os fixtures.
- Release e Debug compilados em `build/par-validation-20261227`; CTest 5/5 aprovado nas duas configurações. O aplicativo Release foi aberto para validação visual com a saída desarmada.

### Demonstração SL3000 e Yamaha — cinco PARs

Abra **Espetáculo → Preparar demonstração Yamaha / 5 PARs** ou o arquivo `examples/par-led-mmt155-validado.s0le.json`. O aplicativo mantém a saída física desabilitada ao preparar a demonstração.

O menu tenta selecionar a entrada MG-XU de número 2 e iniciar a captura. Confira o dispositivo e os medidores de áudio.

| PAR | Endereço | Intervalo | Perfil informado |
| --- | --- | --- | --- |
| 1 | 001 | 001–009 | MiniMen MMT155, RGBW, 9 canais |
| 2 | 017 | 017–025 | MiniMen MMT155, RGBW, 9 canais |
| 3 | 033 | 033–039 | RGB, 7 canais |
| 4 | 049 | 049–055 | RGBW, 7 canais |
| 5 | 065 | 065–071 | RGB, 7 canais |

Os intervalos resultam dos endereços e quantidades informados. A ordem interna dos canais não pode ser calculada apenas pela quantidade. O perfil de demonstração usa como hipótese dimmer no canal 1, R no 2, G no 3, B no 4 e W no 5 dos RGBW; nos RGB, o canal 5 não recebe branco. Os demais ficam sem função identificada. Esta ordem não foi confirmada pelo fabricante.

Em Fixtures e patch, edite os perfis e use a sonda manual para observar cada canal. Comece com valores baixos.

Durante a sondagem do perfil provisório, apenas o canal escolhido é acionado. Alguns aparelhos exigem dimmer e obturador abertos para produzir luz. Consulte o manual ou identifique esses canais antes de prosseguir. Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa se ocorrer uma reação indesejada.

Após validar o mapa, selecione o dispositivo correto no botão USB DMX (ou Dispositivos, para perfis), ative a saída earme com intensidade baixa. LOW controla vermelho, MID azul e HI violeta. Use Parada segura para desarmar e zerar a saída. Salve uma cópia do projeto com o mapa validado para cada espetáculo.

### Referências consultadas

- https://docs.qlcplus.org/v5/fixture-definition-editor
- https://github.com/mcallegari/qlcplus-docs/blob/main/pages/11.fixture-definition-editor/03.channels/default.v5.md
- https://www.freestylersupport.com/wiki/fixture_creator%3Abefore_making_a_fixture
- https://help2.malighting.com/grandMA2/en/help/key_adv_fixture_anatomy.html
- https://help2.malighting.com/grandMA2/en/help/key_cs_what_are.html

### Referências de interação

- https://www.capture.se/Manual/en-UK/2024/DesignViews.html
- https://www.capture.se/Manual/en-UK/2024/FixturesTab.html
- https://www.capture.se/Manual/en-UK/2024/EditMenu.html

### Espaço de trabalho de espetáculo

O menu superior reúne Arquivo, Configurações, Espetáculo e Ajuda. **Arquivo permite criar, abrir e salvar projetos `.s0le.json`, incluindo patch, funções dos canais, cenas e a entrada de áudio escolhida.**

**Por padrão, o aplicativo sole_app.exe abre SEM um projeto carregado** (janela em branca). Isso permite ao usuário começar do zero e carregar um projeto quando desejar.

**Para abrir um projeto:** use o menu **Arquivo → Abrir** e selecione um arquivo `.s0le.json`. Apenas os arquivos abaixo são válidos (passam nos testes 5/5 fixtures):

| Arquivo Válido | Status |
|----------------|--------|
| `examples/par-led-mmt155-validado.s0le.json` | ✅ 5/5 fixtures - Principal com todos os 5 PARs |
| `examples/par-led-degrad-espectro.s0le.json` | ✅ 5/5 fixtures - Degradê de cores (PAR 1,2 = todas fractions; PAR 3,5 = apenas LOW) |
| `examples/par-led-degrad-novo.s0le.json` | ✅ 5/5 fixtures - Versão alternativa do degradê |

**NÃO use** os arquivos abaixo (foram removidos por conterem ordem errada de canais do PAR 4, causavam o aviso "patch sobreposto"):

- `examples/show-audio-5pars.s0le.json` → Erro: PAR 4, canal 2 = "Vermelho" (esperava "Não identificado")
- `examples/yamaha-sl3000-demo.s0le.json` → Mesmo problema do acima
- `examples/000.s0le.json` → Removido (incompleto, 4 fixtures)

**Não selecionar arquivos removidos** — causam o aviso "patch sobreposto" e impedem a abertura coerente.

**Regras de Ouro (Golden Rules):**

1. **Validar sempre** —Use o teste `sole_par_profile_tests.exe` antes de considerar o projeto válido
2. **Ordem PAR 4** — C1=Dimmer, C2=Não identificado, C3=Programa, C4=Não identificado, C5=Vermelho, C6=Verde, C7=Estrobo
3. **Apenas arquivos validados** — A pasta `examples/` deve conter apenas arquivos que passem 5/5 fixtures
4. **PAR 1,2 = todas fractions** — Captam todo o espectro áudio (LOW→Vermelho, MID→Azul, HI→Violeta)
5. **PAR 3,5 = apenas LOW** — Apenas reagem a frequências graves (LOW=Vermelho, MID/HI=Off)

### Faders de Frequência e Controle de Cor - 28/12/2026 (Atualização)

**Novos controles de fader adicionados:**

- **Fader LOW**: Controla apenas a intensidade da frequência baixa (graves)
  - Escala 0-100% aplicada ao canal de Vermelho do fixture
  - Afeta apenas o canal C5 (Vermelho) do PAR 4 e canais correspondentes dos PARs 3 e 5
  
- **Fader MID**: Controla apenas a intensidade da frequência média
  - Escala 0-100% aplicada ao canal de Verde do fixture
  - Afeta apenas o canal C6 (Verde) do PAR 4 e canais correspondentes

- **Fader HI**: Controla apenas a intensidade da frequência aguda
  - Escala 0-100% aplicada ao canal de Azul do fixture
  - Afeta apenas o canal C4 (Azul) do PAR 4 e canais correspondentes

- **Fader de Cor por Fixture**: Opção no menu lateral para mudar a cor de cada aparelho individualmente
  - Seletor de cor para cada fixture no patch
  - Persistido no projeto como valores DMX diretos
  - Funciona em conjunto com os faders de frequência

- **Fader Master Intensidade e Cor**: Fader único que controla
  - Intensidade global (0-100%)
  - Cor da luz (fator de multiplicação sobre os canais ativos)
  - Persistido como intensidade global no projeto

**IMPORTANTE: Nunca mexer no áudio para alterações de iluminação**

O áudio é usado exclusivamente para efeitos reativos automáticos.
- A captura de áudio configura a entrada (ex: Linha 2- MG-XU)
- Os efeitos (Banda, Pulso, Batida, Arco-íris, Perseguição) são gerados pelo app
- O usuário NÃO deve modificar parâmetros de áudio para mudar a iluminação manualmente
- Fazer isso causará comportamentos inesperados e pode corromper o patch

**Regras de Oro Relacionadas:**

1. **Áudio apenas para efeitos reativos** — O sistema de áudio captura bandas (LOW/MID/HI) e gera efeitos visuais automáticos. O usuário deve deixar o controle de áudio livre para o aplicativo gerar efeitos. Qualquer tentativa de mapear controles manuais ao áudio causará conflitos.

2. **Faders independentes** — Os faders de frequência (LOW/MID/HI) controlam intensidade de canais específicos, não o sinal de entrada de áudio. Eles são parâmetros de saída DMX, não de captura.

3. **Preservação do patch** — Qualquer alteração nos canais do PAR 4 (C1-C7) deve seguir a ordem validada: Dimmer, Não identificado, Programa, Não identificado, Vermelho, Verde, Estrobo. Alterações fora desta ordem invalidarão o projeto.

4. **Live levels vs. Faders** — Os `liveLevels` (0-100%) controlam a intensidade global persistida no projeto. Os faders de frequência são controles em tempo real que não substituem o live levels, mas o complementam.

### Ajuda e Validação - 29/12/2026

**Menu de Ajuda do Aplicativo**

O aplicativo sole_app.exe agora inclui um menu de ajuda completo com as seguintes seções:

- **Guia de Validação Física** - Instruções passo a passo para validar o mapa de canais usando a sonda manual
- **Tutorial do PAR 4** - Como identificar cada canal (C1-C7) do PAR LED RGBW
- **Faders de Frequência** - Explicação sobre os faders LOW/MID/HI e como usá-los
- **Regras de Ouro** - Resumo das 5 regras essenciais para evitar erros
- **Solução de Problemas** - O que fazer quando aparecer o aviso "patch sobreposto"
- **Painel de Faders Interno** - Subwindow flutuante para controle de intensidade por frequência (LOW/MID/HI) e cor (ver documento "Faders de Frequência e Controle de Cor" para detalhes)

### Painel de Faders Interno (Subwindow)

**Visão geral:** O aplicativo sole_app.exe agora possui um painel flutuante de faders de frequência que pode ser aberto via menu **Painéis → Faders de Frequência** ou pelo botão "Faders de Frequência" no topo da interface.

**Funcionalidades do painel:**

- **Fader LOW**: Controla apenas a intensidade da frequência baixa (graves, 20–250 Hz)
  - Escala 0-100% aplicada ao canal de Vermelho do fixture
  - Apenas afeta o canal C5 (Vermelho) do PAR 4 e canais correspondentes dos PARs 3 e 5

- **Fader MID**: Controla apenas a intensidade da frequência média (250–2000 Hz)
  - Escala 0-100% aplicada ao canal de Verde do fixture
  - Apenas afeta o canal C6 (Verde) do PAR 4 e canais correspondentes

- **Fader HI**: Controla apenas a intensidade da frequência aguda (2000–12000 Hz)
  - Escala 0-100% aplicada ao canal de Azul do fixture
  - Apenas afeta o canal C4 (Azul) do PAR 4 e canais correspondentes

- **Fader Master Intensidade e Cor**: Fader único que controla
  - Intensidade global (0-100%)
  - Cor da luz (fator de multiplicação sobre os canais ativos)
  - Persistido como intensidade global no projeto

**Atalho:** Botão "Faders de Frequência" no topo da janela principal ou menu **Painéis → Faders de Frequência**

**Fechar painel:** Clique no botão "Fechar" no título do painel ou use o atalho `Ctrl+Shift+F`

**IMPORTANTE:** Este painel controla parâmetros de saída DMX, não parâmetros de captura de áudio. O áudio continua sendo usado exclusivamente para efeitos reativos automáticos. Qualquer tentativa de mapear controles manuais do fader ao sinal de entrada de áudio causará conflitos e comportamentos inesperados.

### Guia de Validação Física

**Como validar o mapa de canais usando a sonda manual:**

1. Conecte o dispositivo DMX (USB ou Art-Net) e certifique-se de que a saída está desarmada (controle desarmado).
2. No menu superior, clique no botão **Sonda** (ou acesse **Painéis → Sonda**).
3. No painel da sonda, selecione o fixture desejado (ex: PAR 4 em d049).
4. Use os seletores de canal C1-C7 para testar cada canal individualmente.
5. **Observações por canal:**

   - **C1 (Dimmer)**: Valor 255 = dimmer aberto (luz acesa). Valor 0 = fechado.
   - **C2 (Não identificado)**: Não deve acender luz sozinho. Se acender, canal mapeado incorretamente.
   - **C3 (Programa automático)**: Ciclo de cores vermelho→verde→azul→branco. Sozinho alterna modo.
   - **C4 (Não identificado)**: Não deve acender luz sozinho. Se acender, canal mapeado incorretamente.
   - **C5 (Vermelho)**: Valor 64 = vermelho fraco fixo. Valor 255 = vermelho aberto.
   - **C6 (Verde)**: Valor 64 = verde fixo (confirmado fisicamente).
   - **C7 (Estrobo)**: Valor 0 (padrão). Em 64 pode ser visível em modo programa quando C3 também ativo.

6. After testing each channel, clique em **Apagar tudo** para limpar a sonda.
7. **Parada segura**: Use sempre ao terminar para zerar todos os canais e desarmar o controle.

### Tutorial do PAR 4 (RL genérico, d049)

- **Endereço**: 49–55 (universo 0).
- **Todos os 7 canais em 255 → todos os LEDs a 100% e estrobo multicolor (modo programa).**
- **Canais 1–6 em 255 + canal 7 em 0 → vermelho estável** (configuração confirmada fisicamente).
- **Canal 7 isolado provoca estrobo/programa** — marcado como `Estrobo` (idle 0) no projeto.
- **Hipótese do mapa do PAR 3 (Dimmer/R/G/B nos canais 1–4) foi testada e descartada.**
- **Cena PAR4 / Vermelho salva no projeto de exemplo com os valores confirmados.**
- **Identificada fisicamente (28/12/2026)**: sonda manual com valores baixos (64/255) por canal.
- **C1 = Dimmer** (isolado apagado; 255 = dimmer aberto).
- **C2 = Não identificado** (valor 64 ou 255 não acende luz sozinho).
- **C3 = Programa automático** (ciclo de cores vermelho→verde→azul→branco→misturas; sozinho alterna modo).
- **C4 = Não identificado** (valor 64 ou 255 não acende luz sozinho).
- **C5 = Vermelho** (valor 64 = vermelho fraco fixo; 255 = vermelho aberto).
- **C6 = Verde** (valor 64 = verde fixo; confirmado fisicamente).
- **C7 = Estrobo** (idle 0; isolado em 64 não acende luz; programa interno reage quando C3 também ativo).
- **Hipótese descartada**: mapa do PAR 3 (Dimmer/R/G/B nos canais 1–4) não corresponde ao PAR 4 real.
- **Valor confirmado**: C5=Vermelho, C6=Verde. Cores individuais restantes (Azul, Branco) não testadas isoladamente.
- **Observação pós-power-cycle**: após reinicialização do aparelho, a mesma configuração passou a exibir verde+vermelho e depois azul — indica modo de programa interno interferindo na leitura DMX. Nova rodada de sonda recomendada para fechamento conclusivo.

### Sonda DMX manual no app - 28/12/2026 (noite)

- **Novo painel flutuante "Sonda"** (botão "Sonda" no topo ou Painéis → Sonda), mesmo padrão visual dos Faders: seletor de aparelho do projeto (endereço e canais automáticos) ou modo Manual (endereço 1–512 + até 24 canais), valor de teste 0–255, botões por canal (C1–C16), "Todos os canais", "Apagar tudo" e **sequência automática** (canal sozinho / todos menos o canal / todos acesos) com tempo por etapa configurável (2–15 s).
- A sonda é um estado do `ShowWorkspace` (`setProbeFrame`/`clearProbe`) que ambos os caminhos de saída respeitam — **USB DMX e Art-Net** — e funciona **sem armar** o controle (modo de manutenção). O último quadro é mantido até a próxima ação; fechar o painel ou "Parada segura" limpa a sonda com segurança.
- Substitui o antigo pulso de 3 s escondido no editor de perfis (mantido para USB). Guia de ajuda e teste `par_profile` atualizados (canal 7 do PAR 4 = Estrobo).

### Tipografia adaptativa - 28/12/2026 (noite)

- Fonte base em pontos escalada pela altura da tela (referência 768 px, faixa 0,9–1,5×) e todos os tamanhos do stylesheet passam pelo mesmo fator — a UI cresce em telas maiores e mantém legibilidade em telas menores, respeitando o DPI do Windows. Tamanhos base levemente aumentados (texto 14 px, destaques 28 px, marca 32 px).
- **Correção de legibilidade**: barra superior de botões migrada para `FlowLayout` (quebra linha em janelas estreitas em vez de cortar texto), larguras fixas de combos/rótulos escaladas pela mesma fatura e `AdjustToContents` nos combos para não elidir itens.

### Hardware de referência e regras de ouro - 28/12/2026

**Máquina de referência do artista (FELIPE):**

| Componente | Especificação |
| --- | --- |
| Processador | Intel Core i5-4200U @ 1,60 GHz |
| RAM | 8 GB |
| Armazenamento | HDD WD 750 GB |
| Vídeo | NVIDIA GeForce GT 740M (2 GB) + Intel HD |
| SO | Windows 10/11 x64 |

**Regras de ouro para desenvolvimento voltado a iluminador profissional:**

1. **Zero crash em live** — o espectro não perdoa. Todo caminho de tick/saída tem fail-safe: exceções isoladas, estado seguro (preto) e nunca bloquear a UI.
2. **Latência previsível** — captura e DMX em cadência fixa (40 ms), sem alocações pesadas no caminho de áudio; o callback de áudio nunca toca disco, rede ou locks.
3. **Saída desarmada por padrão** — toda execução começa com controle desarmado e parada segura acessível; nada é transmitido sem autorização explícita.
4. **Recuperação de falhas** — erros de dispositivo geram mensagem clara e retorno ao estado seguro; reconexão de USB/rede é tolerada.
5. **Hardware modesto primeiro** — otimizar para i5-4200U/8 GB/GT 740M: sem efeitos GPU pesados, sem frameworks pesados, UI 2D leve.
6. **Núcleo independente de Qt/hardware** — lógica de iluminação, DMX e áudio vive em `sole_core` sem dependência de UI, testável por CTest.
7. **README sempre atualizado** — cada entrega relevante registra o que mudou, o que foi validado fisicamente vs. apenas simulado, e problemas conhecidos.
8. **Validação física ≠ simulação** — declarar explicitamente o que foi confirmado em hardware real e o que ainda é hipótese (ex.: ordem de canais do PAR4).

### Demonstração SL3000 e Yamaha — cinco PARs

Abra **Espetáculo → Preparar demonstração Yamaha / 5 PARs** ou o arquivo `examples/par-led-mmt155-validado.s0le.json`. O aplicativo mantém a saída física desabilitada ao preparar a demonstração.

O menu tenta selecionar a entrada MG-XU de número 2 e iniciar a captura. Confira o dispositivo e os medidores de áudio.

| PAR | Endereço | Intervalo | Perfil informado |
| --- | --- | --- | --- |
| 1 | 001 | 001–009 | MiniMen MMT155, RGBW, 9 canais |
| 2 | 017 | 017–025 | MiniMen MMT155, RGBW, 9 canais |
| 3 | 033 | 033–039 | RGB, 7 canais |
| 4 | 049 | 049–055 | RGBW, 7 canais |
| 5 | 065 | 065–071 | RGB, 7 canais |

Os intervalos resultam dos endereços e quantidades informados. A ordem interna dos canais não pode ser calculada apenas pela quantidade. O perfil de demonstração usa como hipótese dimmer no canal 1, R no 2, G no 3, B no 4 e W no 5 dos RGBW; nos RGB, o canal 5 não recebe branco. Os demais ficam sem função identificada. Esta ordem não foi confirmada pelo fabricante.

Em Fixtures e patch, edite os perfis e use a sonda manual para observar cada canal. Comece com valores baixos.

Durante a sondagem do perfil provisório, apenas o canal escolhido é acionado. Alguns aparelhos exigem dimmer e obturador abertos para produzir luz. Consulte o manual ou identifique esses canais antes de prosseguir. Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa se ocorrer uma reação indesejada.

Após validar o mapa, selecione o dispositivo correto no botão USB DMX (ou Dispositivos, para perfis), ative a saída e arme com intensidade baixa. LOW controla vermelho, MID azul e HI violeta. Use Parada segura para desarmar e zerar a saída. Salve uma cópia do projeto com o mapa validado para cada espetáculo.

### Referências consultadas

- https://docs.qlcplus.org/v5/fixture-definition-editor
- https://github.com/mcallegari/qlcplus-docs/blob/main/pages/11.fixture-definition-editor/03.channels/default.v5.md
- https://www.freestylersupport.com/wiki/fixture_creator%3Abefore_making_a_fixture
- https://help2.malighting.com/grandMA2/en/help/key_adv_fixture_anatomy.html
- https://help2.malighting.com/grandMA2/en/help/key_cs_what_are.html

### Referências de interação

- https://www.capture.se/Manual/en-UK/2024/DesignViews.html
- https://www.capture.se/Manual/en-UK/2024/FixturesTab.html
- https://www.capture.se/Manual/en-UK/2024/EditMenu.html

### Espaço de trabalho de espetáculo

O menu superior reúne Arquivo, Configurações, Espetáculo e Ajuda. **Arquivo permite criar, abrir e salvar projetos `.s0le.json`, incluindo patch, funções dos canais, cenas e a entrada de áudio escolhida.**

**Por padrão, o aplicativo sole_app.exe abre SEM um projeto carregado** (janela em branca). Isso permite ao usuário começar do zero e carregar um projeto quando desejar.

**Para abrir um projeto:** use o menu **Arquivo → Abrir** e selecione um arquivo `.s0le.json`. Apenas os arquivos abaixo são válidos (passam nos testes 5/5 fixtures):

| Arquivo Válido | Status |
|----------------|--------|
| `examples/par-led-mmt155-validado.s0le.json` | ✅ 5/5 fixtures - Principal com todos os 5 PARs |
| `examples/par-led-degrad-espectro.s0le.json` | ✅ 5/5 fixtures - Degradê de cores (PAR 1,2 = todas fractions; PAR 3,5 = apenas LOW) |
| `examples/par-led-degrad-novo.s0le.json` | ✅ 5/5 fixtures - Versão alternativa do degradê |

**NÃO use** os arquivos abaixo (foram removidos por conterem ordem errada de canais do PAR 4, causavam o aviso "patch sobreposto"):

- `examples/show-audio-5pars.s0le.json` → Erro: PAR 4, canal 2 = "Vermelho" (esperava "Não identificado")
- `examples/yamaha-sl3000-demo.s0le.json` → Mesmo problema do acima
- `examples/000.s0le.json` → Removido (incompleto, 4 fixtures)

**Não selecionar arquivos removidos** — causam o aviso "patch sobreposto" e impedem a abertura coerente.

**Regras de Ouro (Golden Rules):**

1. **Validar sempre** —Use o teste `sole_par_profile_tests.exe` antes de considerar o projeto válido
2. **Ordem PAR 4** — C1=Dimmer, C2=Não identificado, C3=Programa, C4=Não identificado, C5=Vermelho, C6=Verde, C7=Estrobo
3. **Apenas arquivos validados** — A pasta `examples/` deve conter apenas arquivos que passem 5/5 fixtures
4. **PAR 1,2 = todas fractions** — Captam todo o espectro áudio (LOW→Vermelho, MID→Azul, HI→Violeta)
5. **PAR 3,5 = apenas LOW** — Apenas reagem a frequências graves (LOW=Vermelho, MID/HI=Off)

### Faders de Frequência e Controle de Cor - 28/12/2026 (Atualização)

**Novos controles de fader adicionados:**

- **Fader LOW**: Controla apenas a intensidade da frequência baixa (graves)
  - Escala 0-100% aplicada ao canal de Vermelho do fixture
  - Afeta apenas o canal C5 (Vermelho) do PAR 4 e canais correspondentes dos PARs 3 e 5
  
- **Fader MID**: Controla apenas a intensidade da frequência média
  - Escala 0-100% aplicada ao canal de Verde do fixture
  - Afeta apenas o canal C6 (Verde) do PAR 4 e canais correspondentes

- **Fader HI**: Controla apenas a intensidade da frequência aguda
  - Escala 0-100% aplicada ao canal de Azul do fixture
  - Afeta apenas o canal C4 (Azul) do PAR 4 e canais correspondentes

- **Fader de Cor por Fixture**: Opção no menu lateral para mudar a cor de cada aparelho individualmente
  - Seletor de cor para cada fixture no patch
  - Persistido no projeto como valores DMX diretos
  - Funciona em conjunto com os faders de frequência

- **Fader Master Intensidade e Cor**: Fader único que controla
  - Intensidade global (0-100%)
  - Cor da luz (fator de multiplicação sobre os canais ativos)
  - Persistido como intensidade global no projeto

**IMPORTANTE: Nunca mexer no áudio para alterações de iluminação**

O áudio é usado exclusivamente para efeitos reativos automáticos.
- A captura de áudio configura a entrada (ex: Linha 2- MG-XU)
- Os efeitos (Banda, Pulso, Batida, Arco-íris, Perseguição) são gerados pelo app
- O usuário NÃO deve modificar parâmetros de áudio para mudar a iluminação manualmente
- Fazer isso causará comportamentos inesperados e pode corromper o patch

**Regras de Oro Relacionadas:**

1. **Áudio apenas para efeitos reativos** — O sistema de áudio captura bandas (LOW/MID/HI) e gera efeitos visuais automáticos. O usuário deve deixar o controle de áudio livre para o aplicativo gerar efeitos. Qualquer tentativa de mapear controles manuais ao áudio causará conflitos.

2. **Faders independentes** — Os faders de frequência (LOW/MID/HI) controlam intensidade de canais específicos, não o sinal de entrada de áudio. Eles são parâmetros de saída DMX, não de captura.

3. **Preservação do patch** — Qualquer alteração nos canais do PAR 4 (C1-C7) deve seguir a ordem validada: Dimmer, Não identificado, Programa, Não identificado, Vermelho, Verde, Estrobo. Alterações fora desta ordem invalidarão o projeto.

4. **Live levels vs. Faders** — Os `liveLevels` (0-100%) controlam a intensidade global persistida no projeto. Os faders de frequência são controles em tempo real que não substituem o live levels, mas o complementam.

---
### Papel "Programa" e mapa validado do PAR 4 - 29/12/2026

- **Correção de bug**: o papel de canal `"Programa"` foi adicionado à lista de funções do app (`roles` em `ShowWorkspace`). Os três exemplos validados (`par-led-mmt155-validado`, `par-led-degrad-espectro`, `par-led-degrad-novo`) usam esse papel no canal 3 do PAR 4, mas o app não o reconhecia — `openProject` rejeitava todos com "Projeto inválido ou patch sobreposto". Agora os exemplos abrem normalmente.
- **`defaults()` com mapa validado**: o PAR 4 passa a nascer com a ordem confirmada pela sonda (Dimmer / Não identificado / Programa / Não identificado / Vermelho / Verde / Estrobo) em vez da hipótese Dimmer-R-G-B-W. `prepareDemo` não sobrescreve mais os canais e seu aviso foi atualizado para o mapa validado.
- **`mapped()` relaxado**: passa a exigir ao menos um papel de cor (Vermelho/Verde/Azul/Branco) em vez de R+G+B obrigatórios. O PAR 4, que não tem Azul/Branco confirmados, volta a emitir pelos canais validados (Vermelho/Verde) no controle por cor e nos efeitos de áudio, em vez de ficar apagado.
- **Canal "Programa" travado em 0** no controle por cor (cores, cenas e efeitos de áudio) para não ativar o modo programa do aparelho; pode ser acionado por valores DMX diretos ou pela sonda. A nota do editor de canais foi atualizada.
- **CTest ampliado**: `par_profile_degrad_espectro` e `par_profile_degrad_novo` adicionados, cobrindo os três exemplos validados.
- **Verificação**: Debug e Release compilados no preset `vs2026`; CTest 7/7 nas duas configurações. A abertura dos exemplos dentro do app (Arquivo → Abrir) e a saída física do PAR 4 ainda requerem validação manual/em hardware — até aqui tudo foi verificado em simulação.
