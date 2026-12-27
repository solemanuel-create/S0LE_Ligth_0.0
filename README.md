# S0LE_Ligth_0.0

Aplicativo desktop de iluminação. A primeira entrega contém um núcleo de estado de intensidade, uma janela Qt e testes do núcleo.

## Dependências

Windows x64, Visual Studio 2026 com desenvolvimento desktop em C++, MSVC v143, SDK Windows e CMake 4.2 ou superior. Instale Qt 6 Widgets para MSVC 2022 x64. Consulte a matriz de plataformas do Qt antes de alterar versões.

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
