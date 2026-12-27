# Regras de desenvolvimento

- Atualizar o README ao concluir cada entrega relevante e revisar sua precisão durante a compilação e os testes.
- Inspecionar o projeto e preservar alterações existentes.
- Manter núcleo independente de Qt e de hardware.
- Validar versões com a documentação oficial e consultar experiências da comunidade.
- Compilar e executar os testes pertinentes após mudanças relevantes.
- Registrar falhas e distinguir simulação de validação física.
- Manter o callback de áudio livre de bloqueios e operações de disco ou rede.
- Iniciar a saída desarmada e oferecer parada segura.

## Referências

- https://doc.qt.io/qt-6.10/supported-platforms.html
- https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-community?view=vs-2026
- https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html
- https://forum.qt.io/topic/164841/building-qt-applications-with-msvc2022/4
- https://github.com/miurahr/aqtinstall

