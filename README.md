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

Para preparar a saída, abra Art-Net, selecione um canal de intensidade de 1 a 512 em cada universo e autorize o envio. O aplicativo solicita confirmação antes de transmitir. Depois, arme o controle local para enviar ArtDMX a 25 Hz. Os demais canais dos dois universos são enviados com valor zero. Use apenas universos reservados para o S0LE. A parada segura envia um quadro zero quando houve envio.

Os canais são salvos localmente. A autorização de saída começa desativada a cada execução. O estado UDP indica envio local e não confirma recepção pelo equipamento. A configuração física da interface, o modo de seus conectores e a comunicação com a luminária ainda não foram validados. RDM não está implementado.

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
