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

### Verificação do ambiente em 27/12/2026

- Visual Studio Community 2026 18.13.2 registrado como completo.
- MSVC v145 e CMake não foram encontrados como componentes instalados.
- A tentativa de adicionar os componentes foi recusada pelo instalador porque outra instância estava aberta.
- Build Debug e Release e testes continuam pendentes. Qt e Python ainda não foram validados neste ambiente.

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

Referências de organização e fluxo de trabalho

- https://github.com/mcallegari/qlcplus

### Planta interativa e composição

A visualização local é uma planta 2D editável. Clique em um aparelho para selecioná-lo e arraste para reposicioná-lo. O painel Propriedades permite adicionar, duplicar e excluir aparelhos, alterar nome, endereço, número de canais, posição e direção. Use Aplicar propriedades para confirmar a edição. Em Exibir, reabra o painel se ele estiver oculto.

Cor de prévia / controle altera a cor do aparelho selecionado. A tabela permite informar valores DMX de 0 a 255 e aplicar valores diretos. As funções dos canais são editadas em Editar perfis e funções. Valores diretos exigem controle armado e intensidade acima de zero para transmissão física. A saída Art-Net e a USB usam o patch da composição. Autorize cada saída explicitamente.

O projeto salva posições e direção, patch, cenas e valores manuais. A planta é uma representação esquemática, sem simulação fotométrica ou renderização 3D. A direção visual não movimenta um aparelho físico. A disponibilidade de cores físicas depende do mapeamento dos canais.

Referências de interação

- https://www.capture.se/Manual/en-UK/2024/DesignViews.html
- https://www.capture.se/Manual/en-UK/2024/FixturesTab.html
- https://www.capture.se/Manual/en-UK/2024/EditMenu.html

### Espaço de trabalho de espetáculo

O menu superior reúne Arquivo, Configurações, Espetáculo e Ajuda. Arquivo permite criar, abrir e salvar projetos `.s0le.json`, incluindo patch, funções dos canais, cenas e a entrada de áudio escolhida. A entrada salva depende dos dispositivos disponíveis no computador.

O patch inicial contém os cinco PARs ligados ao SL3000: PAR 1 MiniMen MMT155 RGBW em d001 (9 canais), PAR 2 MiniMen MMT155 RGBW em d017 (9 canais), PAR 3 RGB em d033 (7 canais), PAR 4 RGBW em d049 (7 canais) e PAR 5 RGB em d065 (7 canais). As funções dos canais começam sem identificação até a sonda.

Em Espetáculo → Fixtures e patch, adicione, edite, duplique ou copie funções entre perfis de igual tamanho. O editor verifica sobreposição de endereços. A sonda manual aplica um canal por até 3 segundos e permite registrar a função observada. Ative antes a interface em Configurações → Saída DMX USB. Canais desconhecidos podem acionar estrobo ou programas. Observe as luminárias e interrompa o teste se necessário.

Em Espetáculo → Cenas, escolha cores por aparelho, salve e execute cenas. Para a saída física, autorize a interface e arme o controle com intensidade acima de zero. Em Configurações → Entrada de áudio, selecione uma entrada de captura ou um retorno local WASAPI — para a Yamaha MG-XU use "Entrada / Linha (2- MG-XU)". A seleção pode variar por espetáculo. Ajuda → Guia de uso explica o fluxo, traz instruções por interface (SL3000 USB, Lumikit PRO 2 RDM Art-Net e USB DMX genéricas) e um checklist de diagnóstico para "nada acontece".

Não foi localizada uma tabela DMX confiável do MiniMen MMT155. O software não identifica a cor emitida sem observação humana. A sonda e os perfis ainda exigem validação física por canal.

Referências consultadas

- https://docs.qlcplus.org/v5/fixture-definition-editor
- https://github.com/mcallegari/qlcplus-docs/blob/main/pages/11.fixture-definition-editor/03.channels/default.v5.md
- https://www.freestylersupport.com/wiki/fixture_creator%3Abefore_making_a_fixture
- https://help2.malighting.com/grandMA2/en/help/key_adv_fixture_anatomy.html
- https://help2.malighting.com/grandMA2/en/help/key_cs_what_are.html

### Saída USB Open DMX e validação visual

A SourLight informa que o SL3000 é compatível com ENTTEC Open DMX. O aplicativo inclui um adaptador Windows D2XX que enumera dispositivos FTDI por número de série e transmite quadros DMX com 250 kbit/s, 8N2, break e mark after break. O driver D2XX precisa estar instalado. A presença de um FTDI não identifica por si só o modelo da interface.

Em Painéis → Fixtures, use Testar prévia visual para percorrer os cinco PARs em vermelho, azul e violeta. A sequência dura 30 segundos. A parada segura interrompe o teste e desativa a saída física.

Em Configurar saída e canais, Testar sinal USB transmite quadros zerados por 15 segundos, sem exigir o mapeamento dos PARs. Observe o LED da interface durante o teste. O resultado confirma a escrita pelo driver quando não há erro, mas a presença do sinal elétrico exige observação no equipamento.

Em Configurar saída e canais, selecione o FTDI correspondente ao SL3000. Informe o modo do PAR 3 e os canais relativos de RGB, branco e dimmer de cada aparelho conforme seus manuais. Zero indica canal não usado. Depois autorize a saída física. O teste visual passa a enviar os quadros pelo USB. Com a entrada Yamaha em captura e o controle armado com intensidade acima de zero, a saída acompanha as bandas de áudio. Canais sem mapeamento são zerados.

A compilação Release e os testes automatizados foram executados. A prévia foi observada na janela e o aplicativo enumerou um FT232R. A emissão física e a sincronização das luminárias ainda exigem verificação com os canais corretos e a cadeia DMX conectada.

Referências

- https://www.sourlight.com.br/sl3000
- https://docs.qlcplus.org/v4/plugins/dmx-usb
- https://github.com/mcallegari/qlcplus/blob/master/plugins/dmxusb/src/enttecdmxusbopen.cpp
- https://github.com/mcallegari/qlcplus-docs/blob/main/pages/08.virtual-console/chapter.v4.md
- https://www.etcconnect.com/eos-experience/
- https://github.com/KDAB/KDDockWidgets

### Detecção USB do SL3000

O painel USB consulta as portas presentes a cada 3 segundos. Um dispositivo com SL3000 no nome é reconhecido automaticamente. Portas FTDI VID 0403 / PID 6001 aparecem como candidatas, pois esse identificador é compartilhado por outros dispositivos.

Na máquina de desenvolvimento, a porta USB Serial COM3 foi associada ao SL3000 pelo painel. A associação é armazenada nas configurações locais do usuário e reutilizada pelo identificador de instância ao reconectar. Use o painel para remover ou alterar a associação.

Debug e Release compilados, CTest 1/1 aprovado em ambas as configurações. A identificação do driver e a associação foram verificadas na interface. A reconexão física ainda precisa ser verificada. A saída DMX e o protocolo específico do SL3000 continuam pendentes.

Referência do fabricante https://sourlight.com.br/sl3000

### Perfil Lumikit PRO 2 RDM

O painel Art-Net usa o destino 192.168.0.30, porta UDP 6454, com os universos 0 e 1. Esses valores correspondem ao perfil solicitado. A documentação da Lumikit indica os mesmos universos e IP como padrão de fábrica para a PRO 2 RDM.

Para preparar a saída, abra Configurações → Saída Art-Net… ou o botão Art-Net, escolha os universos e clique em Ativar saída Art-Net. O aplicativo solicita confirmação antes de transmitir. Depois, arme o controle local para enviar ArtDMX a 25 Hz. Os demais canais dos universos selecionados são enviados com valor zero. Use apenas universos reservados para o S0LE. Desativar saída Art-Net ou a parada segura envia um quadro zero quando houve envio.

Os canais são salvos localmente. A autorização de saída começa desativada a cada execução. O estado UDP indica envio local e não confirma recepção pelo equipamento. RDM não está implementado.

Validação física em 27/12/2026: sonda ArtDMX no universo 0 acendeu os PARLEDs 1, 2, 3 e 5 (endereços 1, 17, 33 e 65) com a Lumikit PRO 2 RDM em 192.168.0.30, modo "Saída DMX: conector 0; entrada DMX: conector 1", universo de saída 0. O campo Length do pacote ArtDmx é transmitido high-byte-first conforme a especificação. A sincronização de áudio (graves→vermelho, médios→azul, agudos→violeta) foi validada fisicamente via Art-Net com ganho de software 4× sobre os níveis das bandas. O mapeamento de canais do PAR 4 (d049) segue pendente — a varredura de endereços não o encontrou nas faixas livres próximas.

O patch padrão de projeto novo agora atribui os papéis de canal já validados (Dimmer/R/G/B/Branco, Estrobo no canal 7 dos MiniMen MMT155), pois canais "Não identificado" impediam qualquer saída. O painel Art-Net exibe a contagem de canais ativos do quadro transmitido, e o botão Sonda Art-Net envia um quadro de teste fixo por 3 segundos.

### Efeitos de áudio por fixture

Cada aparelho pode receber um efeito sonoro próprio no painel Propriedades, campo "Efeito de áudio". A escolha é salva no projeto por fixture. Com a captura de áudio ativa e o controle armado, os efeitos reagem às bandas LOW/MID/HI com ganho 4×:

- **Bandas** — padrão: graves→vermelho, médios→azul, agudos→violeta.
- **Pulso** — brilho geral segue a energia total, em tom violeta.
- **Batida** — flashes vermelhos sincronizados com os graves.
- **Arco-íris** — matiz roda continuamente enquanto o brilho segue médios+agudos.
- **Perseguição** — os aparelhos acendem em sequência, com intensidade ligada a graves+médios.

Todos os efeitos atuam somente por cores DMX, sem escrever canais de estrobo ou funções não mapeadas.

Debug e Release compilados. CTest aprovado 2/2 nas duas configurações, incluindo a estrutura dos pacotes ArtDMX.

Referências

- https://www.lumikit.com.br/wiki/interfaces/pro-2-rdm/configuracao
- https://www.lumikit.com.br/wiki/interfaces/pro-2-rdm/configuracao/reset
- https://art-net.org.uk/art-net-specification/

Art-Net™ Designed by and Copyright Artistic Licence.

### Inventário de interfaces de iluminação

O painel Interfaces consulta dispositivos locais a cada 6 segundos. Exibe portas seriais, dispositivos USB/HID com nomes de iluminação e perfis associados. A opção Mostrar outros dispositivos USB/HID permite selecionar dispositivos cujo nome não informa a função.

O nome do driver pode sugerir SL3000, ENTTEC, DMXKing, Lumikit ou DMX. Uma sugestão exige conferência do modelo. É possível salvar vários perfis locais por identificador de instância e remover associações individualmente. A associação anterior do SL3000 é preservada.

O perfil de rede Lumikit PRO 2 RDM em 192.168.0.30 continua disponível no painel Art-Net, com universos 0 e 1. Ele é exibido como configurado, sem confirmação de presença ou recepção pela interface.

A enumeração USB não determina sozinha o protocolo de uma interface genérica. Os adaptadores de saída USB ainda precisam ser implementados e validados por modelo. RDM também permanece pendente. O envio ArtDMX depende da autorização explícita no painel.

Debug e Release compilados, CTest 2/2 aprovado. O painel foi aberto e exibiu a associação SL3000 existente na COM3.

Referências de arquitetura

- https://github.com/mcallegari/qlcplus-docs/blob/main/pages/10.plugins/02.dmx-usb/default.v4.md
- https://github.com/mcallegari/qlcplus/blob/master/plugins/dmxusb/src/dmxinterface.h
- https://learn.microsoft.com/en-us/windows-hardware/drivers/install/enumerating-installed-device-interface-classes

### Sincronização de áudio e prévia dos cinco PAR LEDs

Em Painéis → Áudio, selecione a entrada Linha (2- MG-XU) da Yamaha MG10XUF e inicie a sincronização local. O aplicativo prefere automaticamente o nome correspondente quando disponível. A captura usa WASAPI compartilhado e não grava arquivos.

- LOW, 20–250 Hz, controla vermelho.
- MID, 250–2000 Hz, controla azul.
- HI, 2000–12000 Hz, controla violeta, combinando vermelho e azul na prévia.

Os medidores mostram níveis normalizados com suavização. A prévia usa uma mistura aditiva das bandas. A seleção de entrada pode ser atualizada pelo painel.

O painel Fixtures mostra o patch configurado para o SL3000: PAR 1 = d001 (9 canais RGBW), PAR 2 = d017 (9 RGBW), PAR 3 = d033 (7 RGB), PAR 4 = d049 (7 RGBW) e PAR 5 = d065 (7 RGB). A ordem dos canais ainda precisa ser confirmada pela sonda antes da saída física. A prévia de áudio não transmite esses valores ao SL3000 ou ao Art-Net; a saída física usa o patch somente após autorização e controle armado.

Referências

- https://data.yamaha.com/files/download/other_assets/9/1149669/mg10xuf_en_om_b0.pdf
- https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi
- https://github.com/mcallegari/qlcplus


### Demonstração SL3000 e Yamaha — cinco PARs

Abra **Espetáculo → Preparar demonstração Yamaha / 5 PARs** ou o arquivo
`examples/yamaha-sl3000-demo.s0le.json`. O aplicativo mantém a saída física desativada ao preparar a demonstração.
O menu tenta selecionar a entrada MG-XU de número 2 e iniciar a captura. Confira o dispositivo e os medidores de áudio.

| PAR | Endereço | Intervalo | Perfil informado |
| --- | --- | --- | --- |
| 1 | 001 | 001–009 | MiniMen MMT155, RGBW, 9 canais |
| 2 | 017 | 017–025 | MiniMen MMT155, RGBW, 9 canais |
| 3 | 033 | 033–039 | RGB, 7 canais |
| 4 | 049 | 049–055 | RGBW, 7 canais |
| 5 | 065 | 065–071 | RGB, 7 canais |

Os intervalos resultam dos endereços e quantidades informados. A ordem interna dos canais não pode ser calculada
apenas pela quantidade. O perfil de demonstração usa como hipótese dimmer no canal 1, R no 2, G no 3, B no 4
e W no 5 dos RGBW; nos RGB, o canal 5 não recebe branco. Os demais ficam sem função identificada. Esta ordem não foi confirmada pelo fabricante.
Em Fixtures e patch, edite os perfis e use a sonda manual para observar cada canal. Comece com valores baixos.
Durante a sondagem do perfil provisório, apenas o canal escolhido é acionado. Alguns aparelhos exigem
dimmer e obturador abertos para produzir luz. Consulte o manual ou identifique esses canais antes de prosseguir.
Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa se ocorrer uma reação indesejada.

Após validar o mapa, selecione o dispositivo correto no botão USB DMX (ou Dispositivos, para perfis), ative a saída e arme com intensidade baixa.
LOW controla vermelho, MID azul e HI violeta. Use Parada segura para desarmar e zerar a saída.
Salve uma cópia do projeto com o mapa validado para cada espetáculo.

### Patch SL3000 dos cinco PARs

O projeto de exemplo `examples/par-led-mmt155-validado.s0le.json` registra o patch informado para os
cinco PARs ligados ao SL3000: PAR 1 em **d001–009** e PAR 2 em **d017–025** (MiniMen MMT155 RGBW, 9 canais
cada), PAR 3 em **d033–039** (RGB, 7 canais), PAR 4 em **d049–055** (RGBW, 7 canais) e PAR 5 em
**d065–071** (RGB, 7 canais), com `provisionalDemo: false` para permitir a abertura do dimmer na sonda
e a entrada Yamaha MG-XU configurada. Os endereços físicos foram corrigidos após o teste com valores
diretos e a conferência no menu dos aparelhos. O PAR 1 (d001) não estava no patch inicial e por isso não
acendia; o aparelho tratado como PAR 1 no patch inicial (017) é o PAR 2 físico, o tratado como PAR 2
(033) é o PAR 3 físico, o tratado como PAR 3 (049) é o PAR 4 físico e o tratado como PAR 4 (065) é o PAR 5
físico. A tabela da demonstração acima permanece como registro da hipótese inicial, não como patch validado:

| Canal relativo | Função | Valor aberto | Situação |
| --- | --- | --- | --- |
| 1 | Dimmer | 0 | confirmado fisicamente |
| 2 | Vermelho | 0 | confirmado fisicamente |
| 3 | Verde | 0 | confirmado fisicamente |
| 4 | Azul | 0 | confirmado fisicamente |
| 5 | Branco | 0 | confirmado fisicamente |
| 6 | Não identificado | 0 | sem efeito observado na sonda (valor 32) |
| 7 | Estrobo | 0 | aproximação: "pisca, provável estrobo"; travado em 0 para não acionar estrobo |
| 8–9 | Não identificado | 0 | sem efeito observado |

O PAR 2 usa o mesmo perfil do PAR 1 (duplicação pelo botão "Copiar funções de outro perfil" ou pelo
arquivo de exemplo salvo). Não foi encontrada uma tabela DMX oficial do MMT155 em consulta online;
o canal 7 está registrado como Estrobo e continua como aproximação até confirmação física com luz acesa.

Para os PARs 3 e 5 (RGB, 7 canais), o exemplo usa Dimmer, Vermelho, Verde e Azul nos canais 1–4 e deixa
os canais 5–7 como `Não identificado`. Para o PAR 4 (RGBW, 7 canais), usa Dimmer, Vermelho, Verde, Azul
e Branco nos canais 1–5 e deixa os canais 6–7 como `Não identificado`. Essas atribuições são a hipótese
inicial para os aparelhos genéricos e devem ser confirmadas pela sonda antes de confiar em cenas ou
respostas de áudio.

Ao sondar canais de efeito, a sonda manual abre apenas o dimmer e mantém R/G/B/W e o estrobo em zero.
Sem luz acesa, um estrobo não pode ser visto; para confirmar o canal 7, use "Aplicar valores DMX" com uma cor de baixa
intensidade acesa, varie apenas o canal relativo 7 e finalize com **Parada segura** (desarma e zera todos
os canais). Canais sem função devem permanecer em `Não identificado` com valor aberto 0.

O teste automatizado `sole_par_profile_tests` (`ctest -R par_profile`) valida o patch sem sobreposição,
os endereços d001/d017/d033/d049/d065, os perfis de 9 canais dos MiniMen MMT155, os perfis RGB/RGBW de
7 canais dos PARs 3–5, a duplicação PAR 1 → PAR 2, `provisionalDemo: false`, as três cenas e a entrada
de áudio configurada. Compilação Release e Debug e CTest 5/5 aprovados em ambas as configurações.

**Validação física vs. simulação:** a interface SL3000 foi ativada no app (`SL3000 ●`, `Open DMX ativo`).
Os canais 1–5 (Dimmer/R/G/B/W) e a ausência de efeito em 6/8–9 foram conferidos pela observação do
usuário; o canal 7 foi registrado como Estrobo provável e permanece travado em 0, pois a sonda manual
mantém R/G/B/W e o estrobo em zero e torna o estrobo invisível durante a sondagem comum. Na validação de áudio reativo com a entrada `Linha (2- MG-XU)`,
intensidade de 10% e controle armado, os medidores LOW/MID responderam (ex.: LOW=2, MID=7, HI=0) e o
usuário observou reação física das luminárias em azul (faixa MID → canal 4), incluindo PAR 1 e PAR 2
em determinado momento e PAR 2/3 reagindo. Em seguida o PAR 1 deixou de responder e apenas o PAR 2
continuou reagindo antes da parada. A investigação resolveu a divergência de endereços: o usuário
informou os cinco PARs ligados ao SL3000 em d001, d017, d033, d049 e d065. O patch inicial, os exemplos
e o teste foram corrigidos para esses endereços e para os modos RGB/RGBW informados. Para os PARs 3–5,
a ordem interna dos canais permanece hipótese até a sonda física; a confirmação final do PAR 1 em d001
com dimmer + vermelho fraco ainda depende da observação do usuário.
A validação de áudio foi encerrada com **Parada segura** (desarmado, quadro zero, captura parada e
medidores em 0); a prévia e os medidores na janela são apenas monitoramento local, não prova de emissão física.

### Patch SL3000 dos cinco PARs — atualização de 27/12/2026

- Patch inicial, `sole::parPlan`, `examples/yamaha-sl3000-demo.s0le.json` e
  `examples/par-led-mmt155-validado.s0le.json` configurados para PAR 1 d001 RGBW/9, PAR 2 d017 RGBW/9,
  PAR 3 d033 RGB/7, PAR 4 d049 RGBW/7 e PAR 5 d065 RGB/7.
- O exemplo validado agora atribui Dimmer/R/G/B/W aos canais 1–5 do PAR 4 RGBW e deixa os canais
  restantes não identificados. PARs 3 e 5 usam Dimmer/R/G/B nos canais 1–4. A ordem interna dos PARs
  3–5 continua sendo hipótese até confirmação pela sonda.
- O canal 7 dos MiniMen MMT155 (PARs 1 e 2) foi registrado como Estrobo provável com valor aberto 0.
  O papel Estrobo passou a existir no editor de canais e é mantido travado durante a sondagem.
- Foram adicionadas as cenas `SONDA PAR4 A / Dimmer 1` e `SONDA PAR4 B / Dimmer 5` com valores DMX
  diretos para isolar o PAR 4 em d049 enquanto os demais PARs ficam apagados.
- `sole_par_profile_tests` passou a validar os cinco endereços, as quantidades de canais e os perfis
  RGB/RGBW de 7 canais, além das três cenas cobrindo todos os fixtures.
- Release e Debug compilados em `build/par-validation-20261227`; CTest 5/5 aprovado nas duas
  configurações. O aplicativo Release foi aberto para validação visual com a saída desarmada.

### Saída Art-Net Lumikit e efeitos de áudio — atualização de 27/12/2026 (noite)

- **Art-Net validado fisicamente**: destino `192.168.0.30:6454`, universo 0 → XLR 0 da Lumikit
  PRO 2 RDM. O botão **"Sonda Art-Net (3s)"** do painel envia um quadro de teste fixo (todos os
  PARs acesos) sem depender de projeto, cor, intensidade ou armamento — usado para isolar falhas.
  O painel exibe ao vivo "Composição enviada — N canais ativos".
- **Validação física**: a sonda pelo app acendeu PARs 1, 2, 3 e 5. PAR 1 e 2 confirmados em branco.
  O PAR 4 (d049) continua sem resposta — endereço/modo pendente, investigação adiada.
- **Sincronização de áudio funcionando** via Art-Net: entrada `Linha (2- MG-XU)`, controle armado,
  intensidade > 0. Mapa de cores: graves → vermelho, médios → azul, agudos → violeta.
- **Quatro efeitos sonoros por fixture** (campo "Efeito de áudio" em Propriedades, persistido no
  JSON por fixture): Bandas (padrão), Pulso, Batida e Arco-íris. Percuição usa a ordem dos
  aparelhos no patch. Todos atuam só por cores DMX.
- **Correções de robustez**: `defaults()` passou a gerar patch com papéis de canal válidos
  (antes criava tudo "Não identificado" e o quadro saía zerado); ganho de áudio 4× no mapeamento
  áudio → cor para níveis baixos produzirem luz visível.
- **Coerência de UI**: rodapé vivo mostra ÁUDIO/ART-NET/USB DMX em tempo real; painel Art-Net
  com controle único Ativar/Desativar (o checkbox "Autorizar" redundante foi removido após
  dessincronia observada); botões do topo renomeados para "Dispositivos" e "USB DMX"; `sendArt`
  calcula o quadro uma única vez e só atualiza o status quando o texto muda.
- **Novo exemplo**: `examples/show-audio-5pars.s0le.json` (projeto de áudio com os 5 PARs e
  efeitos atribuídos).

### Problema conhecido: crash ao iniciar captura de áudio após abrir projeto

- **Sintoma**: `sole_app.exe` fechava com violação de acesso `0xc0000005`.
- **Diagnóstico (28/12)**: dump analisado com dbghelp — a falha ocorre dentro de
  `ShowWorkspace::tickImpl()`, no loop do "seguir áudio", sempre no fixture com efeito
  **Batida** (case 2). O registrador aponta para uma leitura de ponteiro inválido
  (`0x1a2bc…`, região de heap não comprometida), consistente com um `QString` de fixture
  corrompido ou dado adjacente sobrescrito. ASan não reproduziu (layout de heap diferente).
- **Mitigação aplicada**: `tick()` agora executa `tickImpl()` dentro de um guard SEH
  (`__try/__except`). Na primeira falha, o seguimento de áudio é desligado
  (`audioFollow_ = false`) e os quadros seguintes usam o caminho estático — o processo
  **não morre** e a saída física fica em estado seguro. O fault é registrado em
  `stderr`/`%TEMP%\tick.log` com registradores completos para análise.
- **Status**: a corrupção de heap original ainda está sob investigação. O fail-safe
  garante estabilidade em live, mas o efeito de áudio fica desativado até reabrir o
  projeto ou religar "Seguir áudio" se o defeito se repetir. Suspeitas restantes:
  escrita fora dos limites em código de UI ou biblioteca Qt durante edição de patch.

### Faders por aparelho e visual cyberpunk — 28/12/2026

- **Faders (estilo QLC+)**: novo painel flutuante **Faders** (botão "Faders" no topo ou
  Painéis → Faders). Um fader vertical 0–100% por aparelho do patch, com nome/endereço
  clicável que seleciona o fixture na planta e no painel Propriedades. O nível escala a
  saída do aparelho em todos os modos: cores manuais, valores DMX diretos e efeitos de
  áudio. Persistido no projeto como `liveLevels` (níveis ≠ 100%). A intensidade global
  continua sendo o master de saída.
- **Visual cyberpunk minimalista**: tema escuro quase-preto (`#05080d`), acento ciano
  `#00e5ff` e magenta `#ff2ea6` no botão Parada segura, cantos retos, bordas finas.
  Tipografia de máquina de escrever (Courier New) em toda a interface. Painéis
  flutuantes translúcidos mantidos, agora com borda ciano e fundo mais escuro. Sliders
  verticais dos faders e horizontais de intensidade no mesmo estilo. Placa de
  composição redesenhada com grade e feixes na mesma paleta.
- **Desempenho**: nenhuma camada de desfoque ou sombra GPU foi adicionada — apenas cores
  translúcidas e estilos Qt, adequado à GT 740M / i5-4200U da máquina de referência.
- Verificação: Release e Debug compilados, CTest 5/5 nas duas configurações. Os cinco
  faders foram confirmados na interface via automação (UIA) após abrir o painel.

### Hardware de referência e regras de ouro — 28/12/2026

**Máquina de referência do artista (FELIPE):**

| Componente | Especificação |
| --- | --- |
| Processador | Intel Core i5-4200U @ 1,60 GHz |
| RAM | 8 GB |
| Armazenamento | HDD WD 750 GB |
| Vídeo | NVIDIA GeForce GT 740M (2 GB) + Intel HD |
| SO | Windows 10/11 x64 |

**Regras de ouro para desenvolvimento voltado a iluminador profissional:**

1. **Zero crash em live** — o espectro não perdoa. Todo caminho de tick/saída tem
   fail-safe: exceções isoladas, estado seguro (preto) e nunca bloquear a UI.
2. **Latência previsível** — captura e DMX em cadência fixa (40 ms), sem alocações
   pesadas no caminho de áudio; o callback de áudio nunca toca disco, rede ou locks.
3. **Saída desarmada por padrão** — toda execução começa com controle desarmado e
   parada segura acessível; nada é transmitido sem autorização explícita.
4. **Recuperação de falhas** — erros de dispositivo geram mensagem clara e retorno ao
   estado seguro; reconexão de USB/rede é tolerada.
5. **Hardware modesto primeiro** — otimizar para i5-4200U/8 GB/GT 740M: sem efeitos GPU
   pesados, sem frameworks pesados, UI 2D leve.
6. **Núcleo independente de Qt/hardware** — lógica de iluminação, DMX e áudio vive em
   `sole_core` sem dependência de UI, testável por CTest.
7. **README sempre atualizado** — cada entrega relevante registra o que mudou, o que
   foi validado fisicamente vs. apenas simulado, e problemas conhecidos.
8. **Validação física ≠ simulação** — declarar explicitamente o que foi confirmado em
   hardware real e o que ainda é hipótese (ex.: ordem de canais do PAR4).

### Tutorial de ajuda e sonda do PAR 4 — 28/12/2026 (tarde)

- **Ajuda → Guia reescrito como tutorial completo** ("Ajuda / tutorial Ligth_S0Le.0.1"):
  visão geral do app, os 3 ingredientes do espetáculo (patch, fonte de luz, saída armada),
  **passo a passo coerente para programar os parâmetros de cada aparelho** (cadastrar →
  identificar canais → posicionar → efeito → cenas → faders → saída → armar), referência
  de cada botão do topo, intensidade/armar/parada, painel de áudio e os 5 efeitos sonoros
  explicados, cenas, saídas USB DMX e Art-Net (como reconhecer e configurar cada
  interface), faders, planta/propriedades, checklist "nada acontece", formato do projeto
  e limitações conhecidas.
- **Sonda física do PAR 4 (RL genérico, d049)**: responde no endereço 49–55.
  - Todos os 7 canais em 255 → todos os LEDs a 100% e estrobo multicolor (modo programa).
  - **Canais 1–6 em 255 + canal 7 em 0 → vermelho estável** (config confirmada fisicamente).
  - Canal 7 isolado provoca estrobo/programa — marcado como `Estrobo` (idle 0) no projeto.
  - A hipótese de mapa do PAR 3 (Dimmer/R/G/B nos canais 1–4) foi **testada e descartada**.
  - Cena `PAR4 / Vermelho` salva no projeto de exemplo com os valores confirmados.
  - **Pendente**: identificação individual dos canais 1–6 (qual é dimmer/R/G/B/W) —
    o vermelho funciona como bloco, mas cores individuais ainda não confirmadas.
  - Observação: após power cycle do aparelho, a mesma configuração passou a exibir
    verde+vermelho e depois azul — indício de modo de programa interno interferindo
    na leitura DMX. A confirmação final dos canais exige nova rodada de sonda.

### Sonda DMX manual no app — 28/12/2026 (noite)

- **Novo painel flutuante "Sonda"** (botão Sonda no topo ou Painéis → Sonda), mesmo
  padrão visual dos Faders: seletor de aparelho do projeto (endereço e canais
  automáticos) ou modo Manual (endereço 1–512 + até 24 canais), valor de teste
  0–255, botões por canal (C1–C16), "Todos os canais", "Apagar tudo" e
  **sequência automática** (canal sozinho / todos menos o canal / todos acesos)
  com tempo por etapa configurável (2–15 s).
- A sonda é um estado do `ShowWorkspace` (`setProbeFrame`/`clearProbe`) que ambos
  os caminhos de saída respeitam — **USB DMX e Art-Net** — e funciona **sem armar**
  o controle (modo de manutenção). O último quadro é mantido até a próxima ação;
  fechar o painel ou "Parada segura" limpa a sonda com segurança.
- Substitui o antigo pulso de 3 s escondido no editor de perfis (mantido para USB).
  Guia de ajuda e teste `par_profile` atualizados (canal 7 do PAR 4 = Estrobo).

### Tipografia adaptativa — 28/12/2026 (noite)

- Fonte base em pontos escalada pela altura da tela (referência 768 px, faixa
  0,9–1,5×) e todos os tamanhos do stylesheet passam pelo mesmo fator — a UI
  cresce em telas maiores e mantém legibilidade em telas menores, respeitando
  o DPI do Windows. Tamanhos base levemente aumentados (texto 14 px, destaques
  28 px, marca 32 px).
- **Correção de legibilidade**: barra superior de botões migrada para
  `FlowLayout` (quebra linha em janelas estreitas em vez de cortar texto),
  larguras fixas de combos/rótulos escaladas pela mesma fatra e
  `AdjustToContents` nos combos para não elidir itens.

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
E C H O   e s t �   a t i v a d o .  
 # # #   F a d e r s   d e   F r e q u � � n c i a   e   C o n t r o l e   d e   C o r   -   2 8 / 1 2 / 2 0 2 6   ( A t u a l i z a � � � � o )  
  
 * * N o v o s   c o n t r o l e s   d e   f a d e r   a d i c i o n a d o s : * *  
  
 -   * * F a d e r   L O W * * :   C o n t r o l a   a p e n a s   a   i n t e n s i d a d e   d a   f r e q u � � n c i a   b a i x a   ( g r a v e s )  
     -   E s c a l a   0 - 1 0 0 %   a p l i c a d a   a o   c a n a l   d e   V e r m e l h o   d o   f i x t u r e  
     -   A f e t a   a p e n a s   o   c a n a l   C 5   ( V e r m e l h o )   d o   P A R   4   e   c a n a i s   c o r r e s p o n d e n t e s   d o s   P A R s   3   e   5  
      
 -   * * F a d e r   M I D * * :   C o n t r o l a   a p e n a s   a   i n t e n s i d a d e   d a   f r e q u � � n c i a   m � � d i a  
     -   E s c a l a   0 - 1 0 0 %   a p l i c a d a   a o   c a n a l   d e   V e r d e   d o   f i x t u r e  
     -   A f e t a   a p e n a s   o   c a n a l   C 6   ( V e r d e )   d o   P A R   4   e   c a n a i s   c o r r e s p o n d e n t e s  
  
 -   * * F a d e r   H I * * :   C o n t r o l a   a p e n a s   a   i n t e n s i d a d e   d a   f r e q u � � n c i a   a g u d a  
     -   E s c a l a   0 - 1 0 0 %   a p l i c a d a   a o   c a n a l   d e   A z u l   d o   f i x t u r e  
     -   A f e t a   a p e n a s   o   c a n a l   C 4   ( A z u l )   d o   P A R   4   e   c a n a i s   c o r r e s p o n d e n t e s  
  
 -   * * F a d e r   d e   C o r   p o r   F i x t u r e * * :   O p � � � � o   n o   m e n u   l a t e r a l   p a r a   m u d a r   a   c o r   d e   c a d a   a p a r e l h o   i n d i v i d u a l m e n t e  
     -   S e l e t o r   d e   c o r   p a r a   c a d a   f i x t u r e   n o   p a t c h  
     -   P e r s i s t i d o   n o   p r o j e t o   c o m o   v a l o r e s   D M X   d i r e t o s  
     -   F u n c i o n a   e m   c o n j u n t o   c o m   o s   f a d e r s   d e   f r e q u � � n c i a  
  
 -   * * F a d e r   M a s t e r   I n t e n s i d a d e   e   C o r * * :   F a d e r   � � n i c o   q u e   c o n t r o l a  
     -   I n t e n s i d a d e   g l o b a l   ( 0 - 1 0 0 % )  
     -   C o r   d a   l u z   ( f a t o r   d e   m u l t i p l i c a � � � � o   s o b r e   o s   c a n a i s   a t i v o s )  
     -   P e r s i s t i d o   c o m o   i n t e n s i d a d e   g l o b a l   n o   p r o j e t o  
  
 * * I M P O R T A N T E :   N u n c a   m e x e r   n o   � � u d i o   p a r a   a l t e r a � � � � e s   d e   i l u m i n a � � � � o * *  
  
 O   � � u d i o   � �   u s a d o   e x c l u s i v a m e n t e   p a r a   e f e i t o s   r e a t i v o s   a u t o m � � t i c o s .  
 -   A   c a p t u r a   d e   � � u d i o   c o n f i g u r a   a   e n t r a d a   ( e x :   L i n h a   2 -   M G - X U )  
 -   O s   e f e i t o s   ( B a n d a ,   P u l s o ,   B a t i d a ,   A r c o - � � r i s ,   P e r s e g u i � � � � o )   s � � o   g e r a d o s   p e l o   a p p  
 -   O   u s u � � r i o   N � �O   d e v e   m o d i f i c a r   p a r � � m e t r o s   d e   � � u d i o   p a r a   m u d a r   a   i l u m i n a � � � � o   m a n u a l m e n t e  
 -   F a z e r   i s s o   c a u s a r � �   c o m p o r t a m e n t o s   i n e s p e r a d o s   e   p o d e   c o r r o m p e r   o   p a t c h  
  
 * * R e g r a s   d e   O r o   R e l a c i o n a d a s : * *  
  
 1 .   * * � � u d i o   a p e n a s   p a r a   e f e i t o s   r e a t i v o s * *   � �    O   s i s t e m a   d e   � � u d i o   c a p t u r a   b a n d a s   ( L O W / M I D / H I )   e   g e r a   e f e i t o s   v i s u a i s   a u t o m � � t i c o s .   O   u s u � � r i o   d e v e   d e i x a r   o   c o n t r o l e   d e   � � u d i o   l i v r e   p a r a   o   a p l i c a t i v o   g e r a r   e f e i t o s .   Q u a l q u e r   t e n t a t i v a   d e   m a p e a r   c o n t r o l e s   m a n u a i s   a o   � � u d i o   c a u s a r � �   c o n f l i t o s .  
  
 2 .   * * F a d e r s   i n d e p e n d e n t e s * *   � �    O s   f a d e r s   d e   f r e q u � � n c i a   ( L O W / M I D / H I )   c o n t r o l a m   i n t e n s i d a d e   d e   c a n a i s   e s p e c � � f i c o s ,   n � � o   o   s i n a l   d e   e n t r a d a   d e   � � u d i o .   E l e s   s � � o   p a r � � m e t r o s   d e   s a � � d a   D M X ,   n � � o   d e   c a p t u r a .  
  
 3 .   * * P r e s e r v a � � � � o   d o   p a t c h * *   � �    Q u a l q u e r   a l t e r a � � � � o   n o s   c a n a i s   d o   P A R   4   ( C 1 - C 7 )   d e v e   s e g u i r   a   o r d e m   v a l i d a d a :   D i m m e r ,   N � � o   i d e n t i f i c a d o ,   P r o g r a m a ,   N � � o   i d e n t i f i c a d o ,   V e r m e l h o ,   V e r d e ,   E s t r o b o .   A l t e r a � � � � e s   f o r a   d e s t a   o r d e m   i n v a l i d a r � � o   o   p r o j e t o .  
  
 4 .   * * L i v e   l e v e l s   v s .   F a d e r s * *   � �    O s   ` l i v e L e v e l s `   ( 0 - 1 0 0 % )   c o n t r o l a m   a   i n t e n s i d a d e   g l o b a l   p e r s i s t i d a   n o   p r o j e t o .   O s   f a d e r s   d e   f r e q u � � n c i a   s � � o   c o n t r o l e s   e m   t e m p o   r e a l   q u e   n � � o   s u b s t i t u e m   o   l i v e   l e v e l s ,   m a s   o   c o m p l e m e n t a m .  
 