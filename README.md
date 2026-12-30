# S0LE_Ligth_0.0

Aplicativo desktop de iluminação profissional para Windows x64, construído com C++20, Qt 6.8.3 Widgets e CMake. O núcleo `sole_core` é independente de Qt e de hardware, com lógica de iluminação, DMX e áudio testável separadamente.

## Prioridades Atuais (Sprint Executiva)

O roteiro está organizado em 6 prioridades executivas, focadas na autonomia do iluminador profissional:

### P1 - Interface e Autonomia do Iluminador (MAXIMA)
- Legibilidade humana primeira: menus, rótulos, tooltips em português; sem jargão técnico desnecessário na UI principal
- Tema cyberpunk minimalista consistente: #05080d com acentos ciano #00e5ff e magenta #ff2ea6
- Barra superior FlowLayout: quebra linha em janelas estreitas; larguras escaladas pela fonte adaptativa
- Revisão dos menus reais (Arquivo, Configurações, Espetáculo, Exibir e Ajuda) e do botão flutuante Painéis: agrupamento lógico, rótulos claros, atalhos visíveis e tooltips explicativos
- Eliminar redundâncias e manter o guia F1 coerente com as ações realmente disponíveis

### P2 - Equipamentos e Fixtures
- Editor Fixtures e patch com modelos iniciais (PAR LED RGBW 7ch, MMT155 9ch, Moving Head genérico), duplicação e validação de sobreposições
- Busca do patch por nome, endereço DMX ou número de canais; alocação automática de faixa livre ao adicionar, duplicar ou importar perfil
- Inspector e editor de perfis com coluna "Reação" por canal (Efeito/Low/Mid/HI/Mix); mapa do patch pré-visualizado durante a edição
- Sonda DMX manual segura (já implementada)

### P3 - Áudio Reativo Avançada
- Banda ao vivo WASAPI (Yamaha MG-XU): medidores LOW/MID/HI; configuração central de ganho
- Arquivo externo MP3/WAV: Timeline/Cues BPM/Cues; waveform; Tap Tempo; Snap ao beat
- 14 efeitos parametrizados via motor combineEffectLayers (até 5 camadas, Aditivo/Substitutivo/Máximo)
- Seguir áudio toggle (já implementado); Painel Áudio limpo (sem FFT desnecessária)

### P3 - Entrada MIDI (WinMM)
- Enumera entradas MIDI que o Windows reporta e permite selecionar e abrir uma delas no painel de áudio.
- MIDI Learn associa mensagens Control Change e Note On/Off ao nível mestre, ganho geral, ganhos LOW/MID/HI, suavização ou limiar de strobe.
- Mapeamentos ficam nas preferências globais do aplicativo via QSettings; não são armazenados no projeto `.s0le.json`.
- O APC Key 25 pode ser usado como controlador MIDI genérico. Não há perfil automático, mapeamento de pads para cenas, saída/feedback MIDI nem suporte especial ao APC Key 40.
- O callback WinMM apenas coloca mensagens numa fila; a aplicação dos controles ocorre na thread da interface.
- A enumeração do Windows confirma a presença do dispositivo, mas a entrada física deve ser validada movendo controles com o Learn ativo.

### P3 - Saídas Físicas e Segurança
- Art-Net UDP (Lumikit PRO 2 RDM): universo 0 → XLR 0; status ao vivo "Composição enviada — N canais ativos"
- Parada segura sempre acessível: zera sonda, desarma saída, encerra overrides
- USB Open-DMX via FTDI D2XX (src/infrastructure): transmissão em worker, saída desarmada por padrão e cadência de quadro de 25 ms; falhas de driver/enumeração são apresentadas ao operador
- Faders por aparelho: 0–100%, `liveLevels` persistido no projeto; intensidade mestre padrão 80%, nunca 0 ao armar

### P5 - Timeline, Cenas e Projetos
- Timeline/Cues: BPM, Loop, Play/Pause/Stop, timestamp e duração por cue; cues referenciam cenas
- Persistência {audioFile,bpm,snapToBeat,cues}; backup automático (5 mais recentes)
- Título mostra projeto, estado da saída e captura a cada 250 ms
- Exemplos validated: abrem sem erro; examples/ contém apenas arquivos 5/5 fixtures

### P6 - Qualidade, Testes e Documentação
- CTest inclui `effects_stress` (14 tipos, 3 modos, 15000 ciclos e entradas temporais/parâmetros extremos), áudio, núcleo de intensidade e validação isolada de importação de perfis
- Estado validado: 11/11 em Debug e Release; ASan MSVC habilitado por `SOLE_ENABLE_ASAN=ON` também passou 11/11; smoke de janela Release abre/fecha normalmente, mas a inspeção UI Automation está bloqueada por crashes que ainda exigem diagnóstico.
- Build validado preset vs2026 (MSVC v145, CMake 4.2+, Qt 6.8.3 MSVC 2022 x64)
- README atualizado a cada entrega com registro datado; física vs. simulação declarada

## Dependências

Windows x64, Visual Studio 2026 com desenvolvimento desktop em C++, MSVC v145, SDK Windows e CMake 4.2 ou superior.
Instale Qt 6 Widgets para MSVC 2022 x64. Consulte a matriz de plataformas do Qt antes de alterar versões.
CMAKE_PREFIX_PATH deve apontar para a instalação Qt contendo bin e lib, ex.: C:/Qt/6.8.3/msvc2022_64.

## Compilação

```powershell
cmake --preset vs2026 -D "CMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64"
cmake --build --preset debug
ctest --preset debug
```

Para compilar apenas o núcleo: `cmake --preset vs2026 -D "CMAKE_PREFIX_PATH=..." -D SOLE_BUILD_UI=OFF`
Para Release: `cmake --build --preset release`

## Estado Atual do Aplicativo

### Interface do Usuário (OTIMIZAR/APRIMORAR)
⚠️ **Interface requerida otimização e aprimoramento** - Segue abaixo as áreas que precisam de atenção prioritária:

**Áreas que precisam de melhoria immediata:**
- **Legibilidade aprimorada**: Contraste branco sobre preto otimizado em todos os módulos; tipografia Courier New escalada adequadamente; eliminação de texto cortado em janelas reduzidas
- **FlowLayout na barra superior**: Ajuste fino de quebra de linha; larguras de combos/rótulos consistentes; AdjustToContents para não elidir itens importantes
- **Redenção de menus**: Revisão completa em português (Arquivo, Espetáculo, Painéis, Efeitos, Ajuda); rótulos claros; atalhos visíveis; tooltips explicativos; ícones coerentes; separadores onde apropriado
- **Eliminar redundâncias**: Cada botão deve ter função única e clara; remover cópias de funcionalidade entre menus e painéis
- **Ajuda → Guia de uso (F1)**: Refletir todas as mudanças atuais; 6 seções mínimas documentadas; atualizado para cada entrega relevante

**Status das funcionalidades implementadas:**
- ✅ Tema cyberpunk minimalista base (#05080d, ciano #00e5ff, magenta #ff2ea6)
- ✅ Tipografia adaptativa (Courier New, escalada por altura da tela)
- ✅ Sonda DMX manual com fluxo seguro (saída desarmada, valores baixos primeiro)
- ✅ Áudio reativo LOW/MID/HI com medidores
- ✅ "Seguir áudio" toggle (marcado/desmarcado explícito)
- ✅ Art-Net UDP com status ao vivo
- ✅ Parada segura sempre acessível
- ✅ 3 arquivos examples validated (5/5 fixtures cada)
- ✅ Ordens de canais PAR 4 validadas (C1=Dimmer, C2=Não identificado, C3=Programa, C4=Não identificado, C5=Vermelho, C6=Verde, C7=Estrobo)

### Regras de Ouro (OBGATÓRIAS em toda alteração)

1. **Zero crash em live** — fail-safe em todo tick/saída; exceções isoladas; estado seguro (preto); nunca bloquear a UI
2. **Latência previsível** — captura e DMX em 40 ms fixos; sem alocações pesadas no caminho de áudio; callback de áudio nunca toca disco, rede ou locks
3. **Saída desarmada por padrão** — toda execução começa desarmada; parada segura acessível; nada transmitido sem autorização explícita
4. **Recuperação de falhas** — erro de dispositivo gera mensagem clara e retorno ao estado seguro; reconexão USB/rede tolerada
5. **Hardware modesto primeiro** — otimizar para i5-4200U/8 GB/GT 740M; sem GPU pesada; sem frameworks pesados; UI 2D leve (Qt/QPainter apenas)
6. **Núcleo independente de Qt/hardware** — lógica de iluminação, DMX e áudio em `sole_core`, testável por CTest; sem dependência direta de UI
7. **README sempre atualizado** — cada entrega registra o que mudou, o que foi validado fisicamente vs. apenas simulado, e problemas conhecidos
8. **Validação física ≠ simulação** — declarar explicitamente o que foi confirmado em hardware real e o que é hipótese (ex.: ordem de canais do PAR4)
9. **Coerência contundente** — toda mudança é coerente com o propósito do app, contundente (resolve o problema de verdade) e efetiva (validada por CTest + inspeção visual). Nada de complexidade que não sirva ao iluminador.
10. **Legibilidade humana primeiro** — menus, rótulos, tooltips e painéis legíveis e claros para humanos; sem jargão técnico desnecessário na UI principal

## Compilação e Testes

```powershell
cmake --preset vs2026 -D "CMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64"
cmake --build --preset debug
ctest --preset debug
# Para Release:
cmake --build --preset release
ctest --preset release
```

Para compilar apenas o núcleo e seus testes (sem UI):
```powershell
cmake --preset vs2026 -D "CMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64" -D SOLE_BUILD_UI=OFF
cmake --build --preset debug
ctest --preset debug
```

## Documentação por Entrega

Cada entrega relevante deve:
1. Atualizar este README com registro datado do que mudou
2. Declarar o que foi validado fisicamente vs. apenas simulado
3. Documentar limitações conhecidas (RDM, OSC, ArtPoll e protocolos USB alternativos pendentes; MIDI disponível apenas como entrada genérica com Learn dos parâmetros listados)
4. Registrar a conformidade com as 10 Regras de Ouro

### Registro de Entregas

- **27/12/2026**: Estrutura inicial C++20, CMake e Qt Widgets criada; testes do estado de intensidade registrados no CTest
- **28/12/2026**: Tema cyberpunk implementado; tipografia adaptativa; sonda DMX manual fluxo seguro
- **29/12/2026**: Áudio reativo LOW/MID/HI configurado; menus estrutura iniciais; README com 35+ seções
- **30/12/2026**: Interface cyberpunk finalizada; CTest 7/7 aprovado (Debug/Release); .gitignore atualizado (nul artifact)
- **30/12/2026**: Guia F1 atualizado com uso e limites reais do MIDI Learn WinMM; pads Note On/Off tratados como controle momentâneo. Entrada física do APC ainda não validada.
- **30/12/2026**: Ícone vetorial do produto gerado em sete tamanhos por Qt/QPainter, aplicado à janela, barra de tarefas e marca da interface; removida dependência do caminho local `C:/Users/FELIPE/Pictures/Logo-S0le.png`.
- **30/12/2026**: Ícone `.ico` com tamanhos 16–256 px incorporado como recurso Win32 ao executável; recurso `RT_GROUP_ICON` confirmado nos artefatos Debug e Release; permanece também o QIcon runtime.
- **30/12/2026**: Tema dos diálogos unificado no stylesheet global (janelas, grupos, tabelas, listas, abas e textos); removido override visual exclusivo da janela de efeitos; tabelas de patch, cenas, cues e inspector com linhas alternadas.
- **30/12/2026**: Menus receberam tooltips de orientação; removida atualização duplicada ao abrir projeto recente e agora um arquivo ausente gera aviso claro. O guia F1 foi alinhado aos menus e aos recursos de efeitos realmente expostos na interface.
- **30/12/2026**: Editor de patch ganhou busca por nome, endereço ou quantidade de canais; seleção de fixture baseada em ID permanece correta após filtrar. Adicionar, duplicar e importar agora compartilham alocação de faixa DMX livre, com mensagem explícita quando não há espaço.
- **30/12/2026**: Editor de perfil mostra o mapa de canais e a faixa DMX atualizados em tempo real; aponta endereço fora do universo ou sobreposição com fixture existente antes de salvar. Essa é uma validação local de patch, não uma confirmação física do mapa do aparelho.
- **30/12/2026**: Inspector reorganizado em grade 2×2 para ações de alinhamento/distribuição e colunas DMX dimensionadas para reduzir overflow. Em 1600×900, UI Automation confirmou o estado desarmado/saídas inativas e que as ações de alinhamento e cabeçalhos da tabela cabem nos limites da janela após o ajuste; o controle inferior de valores DMX fica na área rolável. Captura visual não pôde ser inspecionada nesta sessão; 800×550 e DPI alto seguem pendentes.
- **30/12/2026**: Guia F1 corrigido para apontar o efeito de áudio à seção certa, explicar que a cor manual pausa o seguimento global e corrigir o texto do checklist de ativação da saída.
- **30/12/2026**: Importação de perfil valida objeto JSON, assinatura/versão S0LE, nome, limite de canais e campos de cada canal; perfis incompatíveis ou canais inválidos agora são rejeitados com indicação clara, sem conversão silenciosa para função/reação padrão.
- **30/12/2026**: Validação do perfil foi extraída para um parser testável fora da janela e conectada ao importador; os testes cobrem JSON inválido, formato/versão, nome, canais, limites inclusivos dos valores e preservação do resultado após falha em parsing parcial. Build Debug/Release e CTest 11/11 em ambos passaram; nenhuma saída física foi exercitada.
- **30/12/2026**: Faixa de faders agora permite rolagem horizontal quando a quantidade de aparelhos excede a largura disponível; vertical continua sem rolagem e os botões de seleção recebem o estilo interativo correto. Alteração de layout/estilo, sem validação física de saída.
- **30/12/2026**: Catálogo de funções de canal centralizado e compartilhado entre patch, validação do projeto, importação de perfis e testes, removendo listas duplicadas que poderiam divergir.
- **30/12/2026**: Efeitos temporais protegidos contra overflow ao converter timestamps de época para índices/matizes; saída limitada agora trata parâmetros não finitos sem conversão float/int inválida. `effects_stress` verifica equivalência de fase para timestamps de época versus tempo reduzido pelo período e cobre extremos de `int64_t`/parâmetros. Referências: [regra C++ de conversão float-integral](https://eel.is/c++draft/conv.fpint) e [discussão comunitária Stack Overflow sobre conversões double→inteiro fora do intervalo](https://stackoverflow.com/questions/25857843/how-do-i-convert-an-arbitrary-double-to-an-integer-while-avoiding-undefined-beha). Build e CTest em Debug/Release; DMX físico não foi testado.
- **30/12/2026**: Duração de cue realiza fade linear por canal até a cena referenciada; duração zero aplica a cena imediatamente. Em loops, o fade concluído não carrega sua origem temporal para a próxima iteração; quando um WAV reinicia, o look corrente vira a origem dos próximos cues. A interpolação por canal reside no núcleo independente de Qt/hardware. `timeline_math` e `effects_stress` passaram com MSVC AddressSanitizer; Build Debug/Release e CTest 11/11 passaram. Referência comunitária: [QLC+ issue #2152](https://github.com/mcallegari/qlcplus/issues/2152), que registra a expectativa de não inventar fade quando nenhum foi configurado; nesta timeline o valor explícito de duração governa o comportamento. Testes automatizados/simulados; não foi feita reprodução WAV nem acionado equipamento nesta validação.
- **30/12/2026**: Fase 5 — o transmissor Open-DMX agenda quadros em um ciclo de 25 ms contado desde o início do quadro anterior, incluindo o tempo de envio, sem acumular quadros atrasados. Falhas D2XX ao enumerar a interface deixam de parecer “nenhum dispositivo” sem explicação: a tela mostra o erro reportado pelo driver ou orienta conferir conexão/driver quando não há dispositivo. `liveLevels` continua persistido por fixture e os faders escalam cores, valores DMX diretos e reação de áudio; ao abrir projeto, saída e armamento continuam desativados. Referência comunitária: [loop Open DMX USB do QLC+](https://github.com/mcallegari/qlcplus/blob/master/plugins/dmxusb/src/enttecdmxusbopen.cpp), que mede duração do ciclo e dorme apenas pelo tempo restante. A documentação oficial FTDI D2XX foi solicitada, mas o servidor retornou HTTP 403 nesta sessão; ver [página oficial de D2XX](https://ftdichip.com/drivers/d2xx-drivers/). Build e CTest são validação local/simulada, não verificam temporização nem emissão USB físicas; nenhum dispositivo foi acionado.
- **30/12/2026**: Fase 6 e diagnóstico de persistência — abertura de projeto rejeita JSON/Timeline inválidos, cues sem cena existente, timestamps/durações fracionários ou fora do intervalo e cenas duplicadas, sem alterar a sessão; cues são ordenados estavelmente. Renomear cenas atualiza seus cues e nomes duplicados são bloqueados. O salvamento interrompe a substituição se não conseguir criar backup, verifica gravação integral e informa falha ao remover backups antigos. Build Debug/Release e CTest 12/12 em cada configuração passaram. O fechamento ordenado foi inspecionado, não automatizado; não houve I/O físico.
- **30/12/2026**: Fase 7 — compilação Debug/Release no VS2026 e CTest **11/11 em cada configuração**; build Debug com MSVC ASan e CTest **11/11** também passaram. A integração CMake do ASan foi ajustada para não passar `/fsanitize=address` ao `link.exe` (que emitia LNK4044); a instrumentação permanece habilitada na compilação conforme a [documentação Microsoft ASan](https://learn.microsoft.com/en-us/cpp/sanitizers/asan?view=msvc-180). Smoke test sem consulta aos providers UIA observou janela Release responsiva e fechada normalmente via WM_CLOSE. A consulta UI Automation via `AutomationElement.FromHandle` coincidiu com APPCRASH no Debug (`Qt6Cored.dll`, `0x80000003`, offset `0xFB204`) e no Release (`Qt6Widgets.dll`, `0xC0000005`, offset `0x3E616`); nenhum stack/dump disponível para atribuir causa. Referências: [Qt Accessibility](https://doc.qt.io/qt-6/accessible.html) e [Microsoft AutomationElement.FromHandle](https://learn.microsoft.com/en-us/dotnet/api/system.windows.automation.automationelement.fromhandle). Status desta fase permanece parcial até investigação em debugger; nenhum controle operacional foi clicado e nenhum hardware acionado.

### Próximas Entregas (Sprint Executiva)

- **FASE 1 (parcial)**: Ícone multi-resolução runtime e recurso `.ico` do executável entregues; estilos centralizados; grade 2×2 e colunas compactas no inspector. Inspeção visual manual, 800×550 e DPI alto ainda pendentes.
- **FASE 2 (parcial)**: Tooltips e revisão de caminhos dos cinco menus reais, remoção de atualização redundante e correção do guia F1 sobre efeitos; inspeção visual dos menus e revisão completa de redundâncias ainda pendentes.
- **FASE 3 (parcial)**: Modelos iniciais, importação/exportação, reação por canal, busca, alocação automática e pré-visualização ao vivo do mapa/faixa DMX entregues; validação visual e confirmação física dos perfis seguem pendentes.
- **FASE 4 (implementação principal entregue; validação física pendente)**: Timeline/Cues com BPM, Tap Tempo, Snap, Loop e transporte; 14 efeitos parametrizados; guard SEH e log `%TEMP%\sole-tick.log`. Testes de lógica/efeitos passam; reprodução/saída e comportamento em live ainda precisam de validação física.
- **FASE 5 (implementação entregue; validação física pendente)**: USB Open-DMX via FTDI D2XX, faders por aparelho 0–100% persistidos em `liveLevels` e diagnóstico explícito de falha/ausência do driver e interface. Build/CTest validam código e simulação; operação USB com interface real ainda precisa ser confirmada.
- **FASE 6 (implementação entregue; validação interativa pendente)**: Persistência de `audioFile`, BPM, Snap e cues; leitura transacional validada contra JSON/Timeline inválidos, referências quebradas e faixas numéricas; backup e gravação com erros explícitos; fechamento ordenado com confirmação de alterações, parada de áudio, desarmamento, blackout e encerramento de USB. CTest 12/12 em Debug/Release; testes não cobrem interação UI nem corte abrupto do processo.
- **FASE 7 (parcial; UI Automation bloqueada por crash)**: Build VS2026 e CTest 11/11 em Debug/Release, além de CTest 11/11 com MSVC AddressSanitizer, aprovados. Smoke sem UIA confirmou janela Release ativa e fechamento normal. Ao consultar a janela via UI Automation, eventos do Windows registraram APPCRASH: Debug `Qt6Cored.dll`, `0x80000003`, offset `0xFB204`; Release `Qt6Widgets.dll`, `0xC0000005`, offset `0x3E616`. A relação com a consulta é temporal, não causa raiz confirmada; faltam dumps/símbolos Qt para capturar stack. Não clicar em controles nem testar dispositivos até investigar em debugger isolado.

## Manutenção deste documento

Revisar o README ao concluir cada entrega relevante e sempre que mudarem as dependências, os comandos de compilação ou o estado dos módulos. Sempre que adicionar nova funcionalidade, registrar:
- O que foi alterado
- Por que a mudança foi necessária (coerência contundente)
- O que foi validado fisicamente vs. simulado
- Conformidade com as Regras de Ouro

### Build validado em 27/12/2026

- Visual Studio 2026, MSVC v145 (19.52.37032), CMake 4.3.1 e Windows SDK 10.0.26100.0.
- Qt 6.8.3 MSVC 2022 x64, compilado e ligado com v145 neste ambiente.
- Debug e Release compilados com sucesso. CTest passou 1/1 em ambas as configurações.
- Executáveis em `build/vs2026-v145/Debug` e `build/vs2026-v145/Release`.
- O preset `vs2026` usa v145. Defina `CMAKE_PREFIX_PATH` para a instalação local do Qt ao configurar.
- A execução da janela e o hardware físico ainda precisam de validação.

### Ícone da aplicação

- O ícone da janela, barra de tarefas e marca da interface é desenhado por Qt/QPainter em sete tamanhos (16–256 px); a versão `.ico` equivalente é compilada como recurso Win32 dentro do executável, para uso pelo Explorer.
- O asset do projeto está em `src/ui/s0le.ico`, referenciado por `src/ui/app-icon.rc`; não depende de arquivos pessoais ou caminhos absolutos do desenvolvedor. QtGui/Qt Widgets existentes bastam para o ícone em runtime.
- Validação: builds Debug/Release concluídos; `RT_GROUP_ICON` foi encontrado nos dois executáveis; CTest 10/10 em ambas as configurações. A aparência no Explorer/DPI ainda requer inspeção visual após atualizar seu cache de ícones.

### Tema unificado dos diálogos

- Diálogos padrão, mensagens, seletores, grupos, listas, tabelas e abas agora usam a paleta global em vez de superfícies claras/do sistema. O stylesheet específico de `EffectsWindow` foi removido para evitar divergência; todas as tabelas principais ativam linhas alternadas para leitura de canais e cues.
- Validação automática: build e CTest em Debug/Release. **Inspeção visual** em 1600×900, 800×550 e DPI alto ainda não realizada; verificar cortes/contraste nos diálogos longos antes de declarar a fase concluída.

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

### Ajuda e Validação - 29/12/2026

**Menu de Ajuda do Aplicativo**

O aplicativo inclui **Ajuda → Guia de uso** (F1), com segurança, patch, áudio, MIDI Learn WinMM, efeitos, cenas, saídas, faders, planta, projetos e diagnóstico. A seção MIDI descreve os parâmetros Learn disponíveis, persistência global e limites atuais (sem mapeamento de cenas/pads ou saída MIDI). RDM e OSC seguem não implementados.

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

6. Após testar cada canal, clique em Apagar tudo para limpar a sonda.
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

### Sonda DMX manual no app - 28/12/2026 (noite) - Atualizado para identificação coherente

**Objetivo da Sonda:** Permitir ao iluminador identificar fisicamente cada parâmetro (C1–C7+) de qualquer aparelho conectado, sem transmitir dados ao resto do espetáculo. Modo de manutenção: a saída permanece desarmada.

**Painel flutuante "Sonda"** (botão "Sonda" no topo ou Painéis → Sonda):
- Mesmo padrão visual dos Faders: seletor de aparelho do projeto ou modo Manual
- **Seletor de aparelho:** Lista fixtures do projeto (endereço automático) ou "Manual — endereço 1–512"
- **Modo Manual:** Digite endereço 1–512 + até 24 canais
- **Valor de teste:** Slider 0–255 (ou digite valor direto)
- **Botões por canal:** C1–C16 (aparecem automaticamente conforme a quantidade de canais do aparelho)
- **"Todos os canais":** Aplica o valor atual a todos os canais selecionados
- **"Apagar tudo":** Zera todos os canais selecionados (valor 0)
- **Sequência automática:** Cycle por etapas configuráveis (2–15 s por etapa)
  - Modo 0: Canal sozinho (um de cada vez)
  - Modo 1: Todos menos o canal (exclui um canal por vez)
  - Modo 2: Todos acesos (todos os canais no valor atual)
- **Tempo por etapa:** Configurável de 2 a 15 segundos

**Funcionamento — Sem risco:**
- A sonda é um estado do `ShowWorkspace` (`setProbeFrame`/`clearProbe`) que ambos os caminhos de saída respeitam — **USB DMX e Art-Net**
- Funciona **sem armar** o controle (modo de manutenção)
- O último quadro é mantido até a próxima ação
- Fechar o painel ou "Parada segura" limpa a sonda com segurança
- Nunca transmite dados sem autorização explícita

**Identificação de parâmetros por aparelho** (referência física validada em 28/12/2026):

| Aparelho | Canais | Observação |
|----------|--------|-----------|
| **PAR 4 (d049) RGBW** | C1=Dimmer, C2=Não identificado, C3=Programa, C4=Não identificado, C5=Vermelho, C6=Verde, C7=Estrobo | Use a sonda para confirmar: C5(Vermelho) reage a LOW áudio, C6(Verde) reage a MID, C7(Estrobo) reage com sequência |
| **PAR 1,2 (MMT155)** | C1=Dimmer, C2–C9=RGBW, C7=Estrobo | Confirmar canais visuais com sonda |
| **PAR 3,5 (RGB)** | C1=Dimmer, C2–C4=RGB | Validar ordem física |

**Guia de uso passo a passo:**

1. **Selecionar aparelho:** Escolha no seletor projeto ou digite endereço manual (1–512)
2. **Confirmar quantidade de canais:** O app mostrará C1–C{count} automaticamente
3. **Aplicar valor teste:** Use o slider 0–255 em cada canal isoladamente
4. **Observar o aparelho:** Anote qual canal acende/affecta cada parâmetro
5. **Usar sequência automática:** Se não souber qual canal faz o quê, use o modo "Todos menos o canal" ou "Canal sozinho" com tempo de 3–5s para identificar
6. **Gravar o mapa:** Após sondagem, salve o projeto com o mapa validado para cada espetáculo

**Botões críticos durante a sonda:**

| Botão | Função | Quando usar |
|-------|--------|-------------|
| **Isolar canal** | Clica em C1, C2, … para aplicar valor apenas a esse canal | Testar cada parâmetro individualmente |
| **Todos os canais** | Aplica valor atual a todos os canais selecionados | Testar efeito conjunto |
| **Apagar tudo** | Zera todos os canais (valor 0) | Segurança — desligar todos os parâmetros |
| **Iniciar sequência** | Cycle automático por etapas (2–15s) | Identificar canais quando não souber por onde começar |

**Status da sonda:** Always displayed no painel — mostra "Sonda inativa", "Sonda ativa — ENDEREÇO @valor · CH", ou mensagens da sequência em andamento.

**Integração com áudio:**
- A sonda pode ser usada **enquanto** o áudio está seguindo (`Seguir áudio` marcado)
- Use a sonda para identificar parâmetros sem interromper a reação de áudio
- Após validar o mapa, salve o projeto e o áudio continuará reativo conforme cada canal

**Atalhos úteis:**
- `F1` ou `Ajuda` → Abre tutoriais completos
- `Parada segura` → Zera imediatamente a sonda e desarma saída
- `Esc` → Fecha painel da sonda rapidamente

**Lembrete de regras de ouro:**
1. Sonda nunca armazena dados permanentemente — é um estado temporário
2. Sempre comece com valores baixos (64 ou menos) ao sondar aparelhos novos
3. Se o aparelho reagir indesejadamente, use "Apagar tudo" imediatamente
4. Projetos salvos após sondagem possuem o mapa de canais validado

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

Os intervalos resultam dos endereços e quantidades informados. O mapa de canais segue a validação física pela sonda: MiniMen MMT155 com Dimmer/R/G/B/W e Estrobo no canal 7; PAR 4 com Dimmer, Programa (C3, mantido em 0 no controle por cor), Vermelho (C5), Verde (C6) e Estrobo (C7); PARs 3 e 5 com Dimmer/R/G/B nos canais 1–4. Canais não identificados ficam sem função.

Em Fixtures e patch, edite os perfis e use a sonda manual para observar cada canal. Comece com valores baixos.

Durante a sondagem do perfil provisório, apenas o canal escolhido é acionado. Alguns aparelhos exigem dimmer e obturador abertos para produzir luz. Consulte o manual ou identifique esses canais antes de prosseguir. Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa se ocorrer uma reação indesejada.

Após validar o mapa, selecione o dispositivo correto no botão USB DMX (ou Dispositivos, para perfis), ative a saída e arme com intensidade baixa. LOW controla vermelho, MID azul e HI violeta. Use Parada segura para desarmar e zerar a saída. Salve uma cópia do projeto com o mapa validado para cada espetáculo.

### Patch SL3000 dos cinco PARs — atualização de 27/12/2026

- Patch inicial, `sole::parPlan`, `examples/yamaha-sl3000-demo.s0le.json` e `examples/par-led-mmt155-validado.s0le.json` configurados para PAR 1 d001 RGBW/9, PAR 2 d017 RGBW/9, PAR 3 d033 RGB/7, PAR 4 d049 RGBW/7 e PAR 5 d065 RGB/7.
- O exemplo validado agora atribui Dimmer/R/G/B/W aos canais 1–5 do PAR 4 RGBW e deixa os canais restantes não identificados. PARs 3 e 5 usam Dimmer/R/G/B nos canais 1–4. A ordem interna dos PARs 3–5 continua sendo hipótese até confirmação pela sonda. (Mapa do PAR 4 superado em 29/12 — ver registro final.)
- O canal 7 dos MiniMen MMT155 (PARs 1 e 2) foi registrado como Estrobo provável com valor aberto 0. O papel Estrobo passou a existir no editor de canais e é mantido travado durante a sondagem.
- Foram adicionadas as cenas `SONDA PAR4 A / Dimmer 1` e `SONDA PAR4 B / Dimmer 5` com valores DMX diretos para isolar o PAR 4 em d049 enquanto os demais PARs ficam apagados.
- `sole_par_profile_tests` passou a validar os cinco endereços, as quantidades de canais e os perfis RGB/RGBW de 7 canais, além das três cenas cobrindo todos os fixtures.
- Release e Debug compilados em `build/par-validation-20261227`; CTest 5/5 aprovado nas duas configurações. O aplicativo Release foi aberto para validação visual com a saída desarmada.

### Saída Art-Net Lumikit e efeitos de áudio — atualização de 27/12/2026 (noite)

- **Art-Net validado fisicamente**: destino `192.168.0.30:6454`, universo 0 → XLR 0 da Lumikit PRO 2 RDM. O botão "Sonda Art-Net (3s)" do painel envia um quadro de teste fixo (todos os PARs acesos) sem depender de projeto, cor, intensidade ou armamento — usado para isolar falhas. O painel exibe ao vivo "Composição enviada — N canais ativos".
- **Validação física**: a sonda pelo app acendeu PARs 1, 2, 3 e 5. PAR 1 e 2 confirmados em branco. O PAR 4 (d049) continua sem resposta — endereço/modo pendente, investigação adiada.
- **Sincronização de áudio funcionando** via Art-Net: entrada `Linha (2- MG-XU)`, controle armado, intensidade > 0. Mapa de cores: graves → vermelho, médios → azul, agudos → violeta.
- **Quatro efeitos sonoros por fixture** (campo "Efeito de áudio" em Propriedades, persistido no JSON por fixture): Bandas (padrão), Pulso, Batida e Arco-íris. Percução usa a ordem dos aparelhos no patch. Todos atuam só por cores DMX. (Hoje são cinco: Perseguição foi adicionada depois.)
- **Correções de robustez**: `defaults()` passou a gerar patch com papéis de canal válidos (antes criava tudo "Não identificado" e o quadro saía zerado); ganho de áudio 4× no mapeamento áudio → cor para níveis baixos produzirem luz visível.
- **Coerência de UI**: rodapé vivo mostra ÁUDIO/ART-NET/USB DMX em tempo real; painel Art-Net com controle único Ativar/Desativar (o checkbox "Autorizar" redundante foi removido após dessincronia observada); botões do topo renomeados para "Dispositivos" e "USB DMX"; `sendArt` calcula o quadro uma única vez e só atualiza o status quando o texto muda.
- **Novo exemplo**: `examples/par-led-mmt155-validado.s0le.json` (projeto de áudio com os 5 PARs e efeitos atribuídos).

### Investigação de crash em Release

- Dumps históricos de `sole_app.exe` registram violações de acesso `0xc0000005`, incluindo leituras de endereço inválido. Os símbolos e binários correspondentes não estão disponíveis; não é possível mapear essas falhas com segurança para as fontes atuais.
- Uma análise anterior atribuiu o crash ao loop de áudio de `ShowWorkspace::tickImpl()`, mas essa conclusão não é sustentada pelos dumps examinados posteriormente. O log `%TEMP%\\sole-tick.log` não confirmou a hipótese; o guard SEH do tick permanece apenas como fail-safe, não como correção da causa.
- A revisão do encerramento encontrou um callback de `QObject::destroyed` ligado à janela principal que capturava estado local de `main`, potencialmente já fora do tempo de vida durante a destruição dos widgets após o event loop. O callback foi removido e o shutdown agora para explicitamente a sequência da sonda. Esse defeito de tempo de vida foi corrigido, mas não foi reproduzido sob instrumentação nem confirmado como causa dos dumps históricos. Fechar a investigação exige reproduzir com o binário/PDB correspondentes ou capturar novo dump instrumentado.
- **Verificação atual**: Debug e Release compilados; CTest 10/10 em ambas as configurações. Não foi feito novo teste de fechar o app: já havia uma instância Release em execução e ela foi preservada.

### Faders por aparelho e visual cyberpunk - 28/12/2026

- **Faders (estilo QLC+)**: novo painel flutuante **Faders** (botão "Faders" no topo ou Painéis → Faders). Um fader vertical 0–100% por aparelho do patch, com nome/endereço clicável que seleciona o fixture na planta e no painel Propriedades. O nível escala a saída do aparelho em todos os modos: cores manuais, valores DMX diretos e efeitos de áudio. Persistido no projeto como `liveLevels` (níveis ≠ 100%). A intensidade global continua sendo o master de saída.
- **Visual cyberpunk minimalista**: tema escuro quase-preto (`#05080d`), acento ciano `#00e5ff` e magenta `#ff2ea6` no botão Parada segura, cantos retos, bordas finas. Tipografia de máquina de escrever (Courier New) em toda a interface. Painéis flutuantes translúcidos mantidos, agora com borda ciano e fundo mais escuro. Sliders verticais dos faders e horizontais de intensidade no mesmo estilo. Placa de composição redesenhada com grade e feixes na mesma paleta.
- **Desempenho**: nenhuma camada de desfoque ou sombra GPU foi adicionada — apenas cores translúcidas e estilos Qt, adequado à GT 740M / i5-4200U da máquina de referência.
- Verificação: Release e Debug compilados, CTest 5/5 nas duas configurações. Os cinco faders foram confirmados na interface via automação (UIA) após abrir o painel.

### Inventário de interfaces de iluminação

O painel Interfaces consulta dispositivos locais a cada 6 segundos. Exibe portas seriais, dispositivos USB/HID com nomes de iluminação e perfis associados. A opção Mostrar outros dispositivos USB/HID permite selecionar dispositivos cujo nome não informa a função.

O nome do driver pode sugerir SL3000, ENTTEC, DMXKing, Lumikit ou DMX. Uma sugestão exige conferência do modelo. É possível salvar vários perfis locais por identificador de instância e remover associações individualmente. A associação anterior do SL3000 é preservada.

O perfil de rede Lumikit PRO 2 RDM em 192.168.0.30 continua disponível no painel Art-Net, com universos 0 e 1. Ele é exibido como configurado, sem confirmação de presença ou recepção pela interface.

A enumeração USB não determina sozinha o protocolo de uma interface genérica. Os adaptadores de saída USB ainda precisam ser implementados e validados por modelo. RDM também permanece pendente. O envio Art-Net depende da autorização explícita no painel.

Debug e Release compilados, CTest 2/2 aprovado. O painel foi aberto e exibiu a associação SL3000 existente na COM3.

### Sincronização de áudio e prévia dos cinco PAR LEDs

Em Painéis → Áudio, selecione a entrada Linha (2- MG-XU) da Yamaha MG10XUF e inicie a sincronização local. O aplicativo prefere automaticamente o nome correspondente quando disponível. A captura usa WASAPI compartilhado e não grava arquivos.

- **LOW**, 20–250 Hz, controla vermelho.
- **MID**, 250–2000 Hz, controla azul.
- **HI**, 2000–12000 Hz, controla violeta, combinando vermelho e azul na prévia.

Os medidores mostram níveis normalizados com suavização. A prévia usa uma mistura aditiva das bandas. A seleção de entrada pode ser atualizada pelo painel.

O painel Fixtures mostra o patch configurado para o SL3000: PAR 1 = d001 (9 canais RGBW), PAR 2 = d017 (9 RGBW), PAR 3 = d033 (7 RGB), PAR 4 = d049 (7 RGBW) e PAR 5 = d065 (7 RGB). O PAR 4 já tem mapa validado pela sonda; a ordem dos canais dos PARs 3 e 5 segue hipótese até confirmação física. A prévia de áudio não transmite esses valores ao SL3000 ou ao Art-Net; a saída física usa o patch somente após autorização e controle armado.

Referências

- https://data.yamaha.com/files/download/other_assets/9/1149669/mg10xuf_en_om_b0.pdf
- https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi
- https://github.com/mcallegari/qlcplus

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

### Papel "Programa" e mapa validado do PAR 4 - 29/12/2026

- **Correção de bug**: o papel de canal `"Programa"` foi adicionado à lista de funções do app (`roles` em `ShowWorkspace`). Os três exemplos validados (`par-led-mmt155-validado`, `par-led-degrad-espectro`, `par-led-degrad-novo`) usam esse papel no canal 3 do PAR 4, mas o app não o reconhecia — `openProject` rejeitava todos com "Projeto inválido ou patch sobreposto". Agora os exemplos abrem normalmente.
- **`defaults()` com mapa validado**: o PAR 4 passa a nascer com a ordem confirmada pela sonda (Dimmer / Não identificado / Programa / Não identificado / Vermelho / Verde / Estrobo) em vez da hipótese Dimmer-R-G-B-W. `prepareDemo` não sobrescreve mais os canais e seu aviso foi atualizado para o mapa validado.
- **`mapped()` relaxado**: passa a exigir ao menos um papel de cor (Vermelho/Verde/Azul/Branco) em vez de R+G+B obrigatórios. O PAR 4, que não tem Azul/Branco confirmados, volta a emitir pelos canais validados (Vermelho/Verde) no controle por cor e nos efeitos de áudio, em vez de ficar apagado.
- **Canal "Programa" travado em 0** no controle por cor (cores, cenas e efeitos de áudio) para não ativar o modo programa do aparelho; pode ser acionado por valores DMX diretos ou pela sonda. A nota do editor de canais foi atualizada.
- **CTest ampliado**: `par_profile_degrad_espectro` e `par_profile_degrad_novo` adicionados, cobrindo os três exemplos validados.
- **Verificação**: Debug e Release compilados no preset `vs2026`; CTest 7/7 nas duas configurações. A abertura dos exemplos dentro do app (Arquivo → Abrir) e a saída física do PAR 4 ainda requerem validação manual/em hardware — até aqui tudo foi verificado em simulação.

### Robustez do tick e diagnóstico do crash - 29/12/2026

- **Log persistente de fault**: `tickFault` agora também grava em `%TEMP%\sole-tick.log` (timestamp + registradores), cobrindo o caso do app aberto sem console — antes o diagnóstico se perdia em `stderr`. Falhas são raras (≤5 + a cada 200), sem custo no caminho normal.
- **Correção de leitura fora do vetor**: o seletor de alvo da sonda usava o índice gravado no refresh do combo para indexar `visualFixtures()` sem limite — com o projeto aberto/editado e o painel visível, o índice podia ficar inválido. Agora há checagem de limites.
- **`faderLevels_` sem órfãos**: `removeVisual` e a remoção no editor de patch não limpavam o nível do fader; `setFaderLevel` agora ignora ids inexistentes e as remoções limpam o mapa.
- **Causa raiz do crash de heap**: não confirmada — a auditoria estática não encontrou escrita fora de limites no caminho do tick e o código mudou desde o incidente de 28/12. O fail-safe SEH permanece; o novo log permite capturar o fault real na próxima ocorrência.
- **Verificação**: Debug e Release compilados; CTest 7/7 nas duas configurações. Validação em live pendente.

### Investigação do crash de heap - continuação - 29/12/2026

- **Churn de heap eliminado no caminho do tick**: `frame()` copiava o `std::vector<int>` de `rawOverrides_` por fixture a cada chamada (tick de 40 ms + envios Art-Net). Agora usa `constFind` sem cópia — menos pressão de alocação exatamente onde o fault foi observado.
- **Código do incidente revisado**: o loop de áudio do `tickImpl` na versão que crashou (27/12) é essencialmente idêntico ao atual — a causa raiz provavelmente estava em código já alterado desde então ou era externa (Qt/driver de áudio). Estado de fixtures confirmado single-threaded; threads de áudio/DMX só acessam atômicos/mutex.
- **Observação**: o guard `__try/__except` captura qualquer exceção SEH, incluindo C++ — em caso de fault, destrutores de objetos locais do tick não rodam (vazamento pontual, aceitável dado que faults são raros e o estado fica seguro).
- **Verificação**: Debug e Release compilados; CTest 7/7 nas duas configurações.

### Novos efeitos de áudio: Degradê e Grave agudo - 30/12/2026

- **`audioEffects` ganhou dois efeitos** (índices 5 e 6, acrescentados ao fim para não quebrar projetos existentes): `"Degradê"` e `"Grave agudo"`.
- **Degradê**: gradiente espacial entre os fixtures que usam o efeito — o primeiro acende vermelho `(255,20,25)` e o último azul claro `(70,185,255)`, com interpolação linear pela posição na lista. A intensidade segue a mistura das três bandas. Pensado para pares como PAR 1/2.
- **Grave agudo**: reage apenas à banda LOW com ganho ~3× maior que a Batida (satura em ~8,5% do nível), cor âmbar-avermelhada (`r=v, g=0.4v`). Pensado para wash lights que devem "saltar" nos graves.
- **Projeto exemplo atualizado**: `par-led-degrad-espectro.s0le.json` agora atribui Degradê aos PARs 1 e 2 e Grave agudo ao PAR 4; PARs 3 e 5 permanecem em "Bandas".
- **Verificação**: Debug e Release compilados; 5/5 suítes de teste passando nas duas configurações. A resposta sonora real depende de captura WASAPI + áudio tocando — validação física pendente.

### Janela de Efeitos Reativos + motor parametrizado - 30/12/2026

- **Motor de efeitos v2**: cada fixture agora tem uma pilha de até 5 `EffectLayer {type, FxParams}` combinadas por modo (Aditivo/Substitutivo/Máximo), com `fxGain` (fator 0–100%) e `fxTint` (tonalidade) por fixture. JSON grava `effects`+`combine`+`fxGain`+`tint` e mantém `effect` legado para compatibilidade.
- **7 novos efeitos** (14 no total): Respiração, Gradiente temporal (2 cores, linear/senoidal), Strobe rítmico, Aurora, Fogo, Plasma e Equalizador — todos determinísticos e sem estado, avaliados por `combineEffectLayers` em `audio-effects.cpp`.
- **Janela flutuante "S0LE_Ligth — Efeitos Reativos"** (Espetáculo → Efeitos reativos… ou Painéis → Efeitos): biblioteca com checkbox Ativo (máx. 5, aviso ao tentar o 6º), parâmetros por efeito (sliders), preview ao vivo com as bandas atuais, seleção de fixtures de destino, combinação/tonalidade/fator na aba Cores e presets nomeados persistidos em QSettings.
- **Guia de uso**: seção 6 reescrita documentando a janela e os 14 efeitos com parâmetros e exemplos práticos.
- **Verificação**: Debug e Release compilados; 5/5 suítes de teste passando nas duas configurações; janela aberta e projeto exemplo carregado em smoke test. Varredura/Círculo (pan/tilt) ficam pendentes — exigem papéis de canal Pan/Tilt que ainda não existem no patch.

### Ajustes de UX: tema escuro, menu Efeitos e PARs 1/2 em Gradiente - 30/12/2026

- **Janela Efeitos Reativos com tema escuro**: fundo preto (#070c12), texto branco, sliders/abas/listas estilizados — coerente com o visual do app.
- **Menu "Efeitos" na barra de menus**: acesso direto a "Efeitos reativos…" e "Faders por aparelho…" (além do Painéis ▾ e do menu Espetáculo).
- **PARs 1 e 2 do exemplo em Gradiente temporal**: ambos com o efeito Gradiente (tipo 8), Cor A=vermelho → Cor B=azul claro, parâmetros idênticos — transição suave sincronizada ao áudio em vez do degradê espacial (que deixava um PAR vermelho e outro azul).
- **Verificação**: Debug e Release compilados; 5/5 testes nas duas configurações; projeto reaberto no app confirmando "Gradiente" no inspector e o menu Efeitos na barra.

### Dimmer sincrono, Gradiente vai-e-volta e PAR 4 afinado - 30/12/2026

- **Dimmer segue a cor no modo "seguir áudio"**: em `frame()`, quando `audioFollow_` está ativo, o canal Dimmer passa a receber a luminância da cor (max R/G/B) em vez de apenas 0/255 — os dimmers dos PARs agora acompanham a intensidade do efeito reativo. Cenas/valores manuais (`audioFollow_` desligado) mantêm o comportamento 0/255 anterior.
- **Gradiente modo "Vai e volta" (mode=2)**: transição ping-pong suave entre Cor A e Cor B — novo modo na janela de efeitos e no motor.
- **Exemplo afinado para uso real**: PARs 1/2 em Gradiente vermelho `(255,0,0)` → azul `(51,153,255)`, speed 0.5, modo vai-e-volta, parâmetros idênticos; PAR 4 em Grave agudo com `bassGain=7` e `sensitivity=1.2` (mais range dinâmico para o dimmer sincrônico com os LOWs); PARs 3/5 permanecem em Bandas.
- **Nota de uso**: os efeitos reativos só aparecem com o áudio capturando — painel Áudio → "Iniciar sincronização local" — e saída armada.
- **Verificação**: Debug e Release compilados; 5/5 testes nas duas configurações; projeto reaberto confirmando Gradiente no inspector.

### Correcao: efeitos reativos nao podem ficar mudos - 30/12/2026

- **Causa**: qualquer interacao manual (cor do fixture, cena, valores DMX) desligava `audioFollow_` permanentemente; com audio capturando, as cores reativas deixavam de ser calculadas e a saida ficava preta sem aviso.
- **Comportamento atual**: o menu `Espetáculo → Seguir áudio` controla explicitamente se captura/efeitos reativos comandam a saída. O estado é exibido no título; cenas/valores manuais podem permanecer ativos mesmo com captura rodando. Iniciar captura e encerrar playback retomam o seguimento. Overrides DMX da sonda continuam tendo precedência em `frame()`.
- **Verificacao**: Debug e Release compilados; 7/7 testes nas duas configuracoes.

### Captura de audio sobrevive a troca de projeto - 30/12/2026

- **Problema**: abrir um projeto chamava `selectAudio_`, que parava a captura WASAPI sem reiniciar — o modo reativo ficava mudo ate o usuario clicar "Iniciar sincronizacao" de novo.
- **Correcao**: se a entrada efetiva apos a troca e a mesma que estava capturando, a sincronizacao e retomada automaticamente. Entrada diferente ou projeto sem audio salvo mantem a captura desligada (estado inicial seguro).
- **Verificacao**: sole_app compilado em Release e Debug.

### Correcao: sonda travava a saida em quadro zerado - 30/12/2026

- **Causa**: `setProbeFrame()` liga `probeActive_` e `frame()` passa a retornar somente o quadro da sonda. O botao "Apagar tudo" enviava quadro zerado mantendo `probeActive_` ativo, e fechar o painel pelo botao Sonda/Paineis nao chamava `clearProbe()` — a saida ficava preta para sempre, com o espetaculo "ARMADO" e audio rodando.
- **Correcao**: fechar o painel da sonda (botao Sonda ou X) agora executa `seqStop()` + `clearProbe()`, devolvendo o controle ao espetaculo; `defaults()` tambem limpa o estado de sonda.
- **Recuperacao imediata em versoes antigas**: clicar em "Parada segura" uma vez limpa a sonda presa.
- **Verificacao**: sole_app compilado em Release.

### Reversao do dimmer sincrono - 30/12/2026

- O dimmer volta ao comportamento original (`lit ? 255 : 0`) apos relato de saida sem reacao. O efeito visual de "dimmer respirando" pode ser reintroduzido depois com validacao fisica.
- Importante: usar sempre `build/vs2026-v145/Release/sole_app.exe` — copias antigas (`sole_app_check.exe` de builds anteriores, Debug desatualizado) nao tem as correcoes. `sole_app_check.exe` foi atualizado para a mesma build.

### Correcao: Armar com intensidade 0 apagava tudo - 30/12/2026

- **Causa**: `LightingState::intensity_` iniciava em 0 e nao persistia. Ao armar, `outputPercent()` retornava 0 e o master dos efeitos zerava todas as cores — a planta desarmada mostrava cores (master=1), mas ao armar tudo apagava. Explica "funciona na parada, para no Armar".
- **Correcao**: intensidade padrao passa a 80%. O slider continua permitindo 0% manual.
- **Verificacao**: sole_app compilado em Release e Debug.

### Janela de Efeitos Reativos removida da interface - 30/12/2026

- Por decisao do usuario, o acesso a janela flutuante de efeitos foi removido (menu "Efeitos", item "Efeitos reativos" no Espetaculo e modulo "Efeitos" em Paineis). Os arquivos `effects-window.*` permanecem no codigo para reativacao futura; o motor de camadas e a persistencia JSON seguem ativos — o inspector "Efeito de audio" continua funcionando por fixture.
- Mantidas as correcoes: intensidade padrao 80%, saida da sonda ao fechar painel, retomada de audio ao abrir projeto, dimmer original.

### Motor de efeitos revertido ao switch original - 30/12/2026

- `tickImpl` voltava a usar o switch hardcoded original (gain=4.0, casos 0-6, Bandas no default) sobre `primaryEffect()` — identico ao commit anterior a refatoracao dos efeitos parametrizados. Tipos 7-13 caiam no default Bandas ate nova validacao.
- Exemplo `par-led-degrad-espectro`: PAR1/2 = Degrade (5), PAR3/5 = Bandas (0), PAR4 = Grave agudo (6) — config das 1:23 que funcionava.
- Mantidas as correcoes: intensidade padrao 80%, sonda liberada ao fechar, retomada de audio, dimmer original, janela de efeitos fora da interface.

### Unificacao do motor ativo de efeitos - 29/12/2026

- `tickImpl` passou a consumir `combineEffectLayers`, eliminando o switch legado que fazia todos os tipos 7-13 cair em Bandas.
- O ganho por fixture (`fxGain`) e a tonalidade (`fxTint`) agora sao aplicados no calculo ativo do tick; combinacao, pilha de camadas e limite de cinco efeitos permanecem centralizados no motor parametrizado.
- O efeito Batida deixa de usar uma implementacao separada no tick. O crash historico ainda exige uma sessao real de estresse no Visual Studio/ASan para confirmar a causa raiz; o guard SEH existente permanece como defesa, mas nao substitui a correção da origem.
- Nova suite CTest `effects_stress`: exercita 14 tipos de efeito, tres modos de combinacao e 15000 ciclos equivalentes a ticks em 40 ms.
- Verificacao: Debug e Release compilados; CTest 8/8 passou em ambas as configuracoes.
- Pendencias desta etapa: estresse com audio real e edicao de patch por dez minutos, PageHeap/ASan/WinDbg e validacao fisica dos efeitos.

### Diagnostico de crash e estresse ASan - 29/12/2026

- Foram encontrados dumps anteriores de `sole_app.exe` em `%LOCALAPPDATA%\CrashDumps` e nos diretorios temporarios de Procdump. Dois destes mostram `0xC0000005` de leitura em `sole_app.exe`, mas os builds/PDB nao correspondem de forma confiavel aos dumps. Portanto, stack trace e causa raiz nao foram confirmados.
- O teste `effects_stress` passou em MSVC ASan Debug depois de provisionar manualmente o runtime de AddressSanitizer e as DLLs Qt. Esta foi a validacao do motor isolado, nao uma sessao live com captura WASAPI ou interface fisica.
- A configuracao de ASan agora pode ser ativada opcionalmente por `SOLE_ENABLE_ASAN=ON`; a build normal permanece sem sanitizacao.

### Gerenciamento de projetos - 29/12/2026

- Salvar como adiciona automaticamente a extensao `.s0le.json` quando o usuario omite o sufixo.
- Antes de sobrescrever um projeto, o app cria um backup junto ao arquivo no formato `<projeto>.s0le.json.bak-<timestamp>` e mantem os cinco backups mais recentes.
- Projetos abertos e salvos com sucesso passam a constar em Arquivo -> Projetos recentes. Entradas inexistentes sao removidas automaticamente.
- A abertura pelo menu recente usa o mesmo fluxo de validacao e confirmacao de alteracoes pendentes da abertura por arquivo.
- Ao fechar, o app solicita salvar alteracoes, desarma o controle, encerra os overrides e a sonda, envia parada Art-Net quando confirmada, interrompe a captura WASAPI e fecha a interface USB.
- O titulo da janela agora mostra projeto, estado da saida e estado da captura de audio a cada 250 ms.
- Validacao fisica desta rotina e recuperacao de backups permanecem pendentes.

### Fixtures, perfis e ocupação DMX - 29/12/2026

- O editor de Fixtures e patch ganhou modelos iniciais para PAR LED RGBW 7 canais, PAR LED RGB 7 canais, MiniMen MMT155 9 canais e Moving Head generico.
- O modelo PAR LED RGBW 7 canais preserva o mapa fisico validado do PAR4: C1 Dimmer, C2 Não identificado, C3 Programa, C4 Não identificado, C5 Vermelho, C6 Verde e C7 Estrobo.
- Perfis podem ser exportados e importados como JSON separado do projeto nativo. O formato nativo continua exclusivamente `.s0le.json`.
- O diálogo informa a ocupação atual do universo DMX e continua bloqueando endereços fora de 1-512 e sobreposições.
- Importação valida o JSON, normaliza funções desconhecidas e encontra automaticamente um endereço livre antes de abrir o editor.
- Os modelos RGB 7 canais e Moving Head genérico são hipóteses até confirmação pela sonda; nenhuma dedução adicional é declarada como validada.
- Verificação: Debug, Release e ASan compilaram; CTest passou 8/8 em todas as configuracoes.
- Pendências físicas: importação/exportação em uso real, 15 PARs/105 canais, seleção múltipla avançada e validação RDM.

### Configuração central de áudio e cores - 29/12/2026

- A análise LOW/MID/HI ganhou configuração central no núcleo: ganho por banda, ganho geral, suavização, limiar de strobe, AGC opcional, escala Linear/Raiz quadrada e intensidade Calm/Normal/Intense.
- O painel Áudio expõe estes controles sem mostrar FFT ou parâmetros técnicos desnecessários na interface principal.
- LOW/MID/HI possuem color picker, campo HEX e presets Cyberpunk, Warm Stage, Neon e Minimal. Nenhuma cor é obrigatória para o processamento de áudio.
- Todas as configurações são persistidas no campo `audioConfig` do projeto `.s0le.json` e também em `QSettings` como configuração global.
- Ao iniciar a captura WASAPI, o único objeto `AudioBands` recebe uma cópia da configuração; não há captura ou configuração duplicada.
- O AGC está desativado por padrão. Os limites de ganho são 0,5-8,0 por banda e até 4,0 para o ganho geral.
- Verificação: Debug, Release e ASan compilaram; CTest passou 8/8 em todas as configurações.
- Validação física pendente: reação real de WASAPI, histerese, dispositivos Yamaha, percepção de cores e estresse prolongado com áudio.

### Reação de Áudio por Fixture - 30/12/2026 (Nova Funcionalidade)

Cada canal de cada fixture agora pode ter sua própria fonte de reação de áudio, permitindo comportamentos independentes por canal:

- **Efeito do fixture (padrão)**: O canal segue o efeito global ativo na janela de efeitos. Não envia banda de áudio DMX diretamente.
- **LOW**: O canal recebe apenas a banda baixa (20–250 Hz) do áudio capturado. Mapeia DMX: Low → 64 (vermelho fraco), nível normalizado.
- **MID**: O canal recebe apenas a banda média (250–2000 Hz) do áudio capturado. Mapeia DMX: Mid → 128 (verde).
- **HI**: O canal recebe apenas a banda aguda (2000–12000 Hz) do áudio capturado. Mapeia DMX: High → 191 (violeta).
- **Mix LOW/MID/HI**: O canal recebe a mistura aditiva de todas as três bandas (LOW+MID+HI). Mapeia DMX: Mix → 128 (combinado).

**Como configurar:**

1. Abra o editor de **Fixtures e patch** (menu Espetáculo → Fixtures e patch).
2. Selecione o fixture desejado.
3. Clique em um canal (C1–C7) para abir o painel de propriedades.
4. No campo "Reação", escolha entre: Efeito do fixture, LOW, MID, HI ou Mix.
5. A seleção é persistida no projeto `.s0le.json` por canal individual.
6. Quando "Seguir áudio" estiver ativo no painel Áudio, os canais com LOW/MID/HI/Mix enviarão o nível normalizado da banda respectiva ao respectivo canal DMX.

**Observações importantes:**

- A escolha de reação é **independente por canal**: o PAR 4 pode ter C3 = Programa, C5 = LOW, C6 = MID, C7 = HI, cada um reagindo de forma diferente.
- O modo **Efeito do fixture** mantém o comportamento anterior (nenhum dado DMX de áudio enviado para esse canal).
- Os canais com LOW/MID/HI/Mix funcionam **apenas quando** a captura WASAPI está ativa e "Seguir áudio" está marcado.
- Cenas manuais e valores DMX diretos têm precedência sobre a reação de áudio quando `audioFollow_` está desligado.
- A configuração é salva por canal e persistida no projeto — projetos antigos mantêm o efeito do fixture padrão.
- O painel de reação aparece na tabela do inspector e no editor de perfis (coluna "Reação" adicionada em 30/12/2026).
- Os níveis são mapeados diretamente: Low→64, Mid→128, High→191, Mix→128 (valores normalizados baseados nos testes `sole_audio_tests.exe`).

### Grade DMX e seleção múltipla - 29/12/2026

- A planta 2D ganhou um toggle para `Modo Grade DMX`, desenhando referências dos canais 1-512 sobre a área existente sem enviar dados adicionais.
- `Ctrl+clique` permite selecionar vários fixtures na planta e arrastá-los como conjunto.
- O inspector ganhou ações para alinhar verticalmente ou horizontalmente e distribuir horizontalmente ou verticalmente fixtures selecionados.
- Alinhamento e distribuição atualizam as posições persistidas X/Y do projeto existente.
- O modo continua baseado em Qt/QPainter, sem dependência gráfica pesada ou OpenGL.
- Pendências: snap configurável, pan/zoom dedicados, paleta de filtros/camadas e palco 3D com fallback gráfico.
- Verificação: Debug, Release e ASan compilaram; CTest passou 8/8 em todas as configurações.

### Timeline e cues básicos - 29/12/2026

- A ação Espetáculo -> Timeline / Cues abre um editor com BPM, Loop, Play, Pause, Stop, timestamp e duração por cue.
- Cada cue referencia uma cena existente e é executado quando o relógio da timeline alcança seu timestamp.
- Os cues podem ser adicionados, editados, removidos e ordenados por tempo.
- Projetos persistem `{audioFile,bpm,snapToBeat,cues}` na raiz `.s0le.json`; `snapToBeat` é opcional e ausente/desligado em projetos legados.
- MP3/WAV podem ser selecionados como referência externa. WAV RIFF PCM 8/16/24/32-bit e IEEE float 32-bit mostra waveform por 512 picos; análise e reprodução leem em workers, com buffer circular limitado, sem I/O de disco na thread que abastece WASAPI.
- Play reproduz WAV mono/estéreo pela saída padrão do Windows em modo compartilhado; WASAPI faz conversão de formato quando suportada. Cues usam o cursor estimado do buffer de renderização; Pause, Stop e Loop controlam a reprodução. Edição dos cues fica bloqueada enquanto a sequência roda para manter consistente o vetor de disparos.
- MP3 permanece apenas como referência. A reprodução WAV não alimenta a análise LOW/MID/HI da captura WASAPI; são caminhos independentes. Saída DMX permanece sujeita ao armamento explícito existente.
- WAV incompatível, dispositivo de saída indisponível e erro WASAPI são apresentados como status/erro, não como sucesso. WAV multicanal (>2 canais) não é suportado nesta etapa. BPM automático, tracks por fixture/grupo, seek e snap em subdivisões configuráveis seguem pendentes; o snap atual é somente ao beat mais próximo.
- Tap Tempo estima o BPM pela mediana de até oito intervalos entre 250 e 2000 ms. Snap ao beat é opcional, começa desligado e quantiza o timestamp ao beat mais próximo ao salvar ou arrastar um cue; projetos antigos sem `snapToBeat` continuam com snap desativado. Os controles ficam bloqueados durante playback.
- Os painéis flutuantes e as principais janelas de operação agora rolam quando o conteúdo excede a tela; o cabeçalho de cada painel permanece visível e o arraste é limitado ao monitor ativo. Janelas iniciais são dimensionadas pela área útil. O caminho completo de projetos recentes continua disponível no tooltip mesmo quando o rótulo do menu é elidido.
- A waveform apresenta grade de beats calculada do BPM configurado (ciano), marcadores de cues arrastáveis (magenta) e cursor de playback (branco). Arrastar move o timestamp; com Snap habilitado o cue é quantizado ao beat mais próximo. Edição fica bloqueada durante playback. A escala considera a duração do áudio e dos cues. A grade não é análise de batida do conteúdo sonoro.
- O BPM obtido por Tap Tempo não é detecção automática do áudio e não fornece fase/beat tracking. WAV incompatível e erros WASAPI continuam reportados explicitamente.
- Validação física relatada pelo operador em 29/12/2026: sincronismo de áudio com cinco PAR LEDs funcionou excelentemente. É um relato do operador, não uma medição reproduzida nesta sessão, e não valida por si só o novo arraste de cues.
- Build Debug atualizado e CTest 10/10 passaram; Release foi compilada em diretório alternativo porque a instância normal estava em uso, e CTest Release 10/10 passou. Inspeção UI Automation encontrou os controles principais sem estado offscreen em 1600×900 e uma barra vertical no dock em 800×550. Não foi feita captura visual legível nem aberta a Timeline atualizada; a instância separada passou a reportar saída armada/áudio ativo, então não interagi com ações de operação nem enviei comandos a interfaces físicas. Um resize externo da instância Debug terminou em APPCRASH Qt6Cored.dll/0x80000003; como o teste usou SetWindowPos e não interação normal do operador, a causa permanece indeterminada e exige investigação separada.
- Referências: [Microsoft — rendering a stream](https://learn.microsoft.com/en-us/windows/win32/coreaudio/rendering-a-stream), [Microsoft — IAudioClient::Initialize](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-initialize), [miniaudio no GitHub](https://github.com/mackron/miniaudio) e seu [manual de playback/callback](https://miniaud.io/docs/manual/), além do [BeatTracker no QLC+ (GitHub)](https://github.com/mcallegari/qlcplus/tree/master/engine/audio/src). O BeatTracker do QLC+ demonstra uma abordagem de análise de áudio mais completa; esta etapa não copia sua implementação e não adiciona detecção automática. Miniaudio oferece licença Unlicense/MIT No Attribution; não foi adicionado porque o caminho WASAPI nativo evita outra dependência e a Qt Multimedia não está instalada no Qt 6.8.3 configurado.
