# Embarcados EEZ Studio + IA Demo

> [Português](#português) | [English](#english)
>
> Documentação de arquitetura / Architecture docs: [`docs/`](docs/README.md)

![Tela inicial da demo Embarcados](DisplayUI/splash.png)

---

## Português

Este repositório contém o firmware de demonstração apresentado no webinar do
Embarcados **"EEZ Studio e IA acelerando o desenvolvimento de interfaces
gráficas para Embarcados"**, realizado em 18/05/2026.

A demo mostra um fluxo prático para transformar uma interface gráfica criada no
EEZ Studio em uma aplicação LVGL integrada a firmware real no kit
**STM32U5G9J-DK2**. O projeto foi iniciado a partir do port oficial
[`lvgl/lv_port_stm32u5g9j-dk2`](https://github.com/lvgl/lv_port_stm32u5g9j-dk2)
e evoluiu para uma aplicação de demonstração com menus, estados de sistema,
sons, temas, variáveis dinâmicas e integração com serviços de firmware.

### Links da apresentação

- Artigo do webinar: [EEZ Studio e IA acelerando o desenvolvimento de interfaces gráficas para Embarcados](https://embarcados.com.br/webinar-eez-studio-e-ia-acelerando-o-desenvolvimento-de-interfaces-graficas-para-embarcados/)
- Site do Embarcados: [embarcados.com.br](https://embarcados.com.br/)
- Gravação no YouTube: [Webinar no canal Embarcados](https://www.youtube.com/watch?v=61cAq16ghrQ)

### Objetivo da demo

O objetivo é demonstrar como combinar **LVGL**, **EEZ Studio** e assistência por
IA para acelerar o desenvolvimento de interfaces gráficas embarcadas, mantendo
um caminho claro entre protótipo, simulador e hardware real.

A aplicação demonstra:

- criação visual de telas no EEZ Studio e exportação para LVGL;
- validação inicial no simulador do EEZ Studio;
- integração do código gerado com firmware FreeRTOS;
- separação entre código gerado e módulos de aplicação escritos à mão;
- uso do macro `EEZ_LVGL_SIMULATOR` para proteger dependências de hardware;
- menus traduzíveis, widgets, botões, sliders, tela de data/hora e painel de
  alarmes;
- integração com serviços de áudio, LED RGB, backlight, RTC e leitura de
  temperatura;
- revisão e adaptação do código gerado antes da integração no dispositivo.

### Hardware

| Item | Valor |
|---|---|
| Placa | STM32U5G9J-DK2 Discovery Kit |
| MCU | STM32U5G9ZJTxQ, Cortex-M33 |
| Flash | 4 MB internos |
| RAM | Aproximadamente 3 MB |
| Display | 800 x 480 RGB565, toque capacitivo GT911 |
| Áudio | Amplificador I2S MAX98360 via SAI1 |

### Ferramentas

- STM32CubeIDE para compilação e depuração;
- STM32CubeMX para configuração de periféricos via `EMBARCADOS.ioc`;
- STM32CubeProgrammer para gravação;
- FreeRTOS 10.4.6 com CMSIS-RTOS v2;
- LVGL como biblioteca gráfica;
- EEZ Studio para autoria das telas e exportação do código de UI.

### Como compilar e testar

1. Clone o repositório com submódulos recursivos ou inicialize-os depois do
   clone:

   ```sh
   git clone --recursive <url-do-repositorio>
   git submodule update --init --recursive
   ```

2. Abra `EMBARCADOS.ioc` no STM32CubeMX somente se precisar alterar
   periféricos ou regenerar a inicialização da HAL.
3. Abra o projeto no STM32CubeIDE.
4. Compile a configuração de depuração padrão.
5. Grave o firmware usando o ST-LINK integrado à placa DK2.
6. Para alterar a interface, abra `EmbarcadosUI.eez-project` no EEZ Studio,
   modifique telas, assets, variáveis e ações no projeto EEZ, e gere/exporte o
   código para `Application/ui/`.

### Simulação Docker no EEZ Studio

O projeto EEZ está configurado para usar o Docker Desktop no simulador LVGL
(`useDockerDesktop: true` em `EmbarcadosUI.eez-project`). Isso permite validar
a interface no desktop antes de compilar para a placa, sem HAL, FreeRTOS, BSP ou
drivers do STM32.

Para executar:

1. Instale e abra o Docker Desktop. Aguarde até ele indicar que o engine está
   em execução.
2. Abra `EmbarcadosUI.eez-project` no EEZ Studio.
3. No EEZ Studio, gere/exporte a UI se houver mudanças nas telas, variáveis,
   ações, imagens ou fontes.
4. Use o botão de executar/simular do EEZ Studio, o ícone de play na barra de
   ferramentas, para iniciar o simulador LVGL. Na primeira execução, o EEZ
   Studio pode levar mais tempo porque prepara ou baixa a imagem Docker usada
   pelo ambiente de simulação.

Durante essa execução, o código é compilado com `EEZ_LVGL_SIMULATOR`. Esse macro
ativa os stubs de `Application/ui/ui_hw_compat.h` para áudio, backlight e RTC, e
faz `Application/ui/ui.c` inicializar a cola da aplicação que normalmente roda
na tarefa LVGL do firmware. Assim, os botões, menus, tema, relógio e valores de
temperatura continuam funcionais no simulador.

Não há um `docker compose` ou `Dockerfile` para executar manualmente neste
repositório; o fluxo esperado é abrir o projeto no EEZ Studio e deixar o próprio
EEZ Studio controlar o Docker Desktop.

### Estrutura do repositório

| Caminho | Finalidade |
|---|---|
| `Core/` | Inicialização HAL gerada pelo CubeMX |
| `Application/Core/` | Código de aplicação fora da geração do CubeMX |
| `Application/ui/` | Export LVGL do EEZ Studio e módulos `app_*` / `ui_*` |
| `Services/` | Serviços FreeRTOS de áudio, LED, energia, temperatura e tempo |
| `Drivers/` | HAL, BSP e drivers locais usados pela demo |
| `Middlewares/` | FreeRTOS e wrapper CMSIS-RTOS2 |
| `DisplayUI/` | Assets de origem: imagens, áudio e fontes |
| `docs/` | Documentação de arquitetura |
| `tools/` | Scripts auxiliares |

### Observação sobre EEZ Studio

Os arquivos gerados pelo EEZ Studio devem ser tratados como artefatos de
geração. Mudanças em telas, widgets, variáveis, ações, assets, fontes ou nomes
de objetos devem ser feitas no `EmbarcadosUI.eez-project` e depois
geradas/exportadas para `Application/ui/`. Os módulos de integração escritos à
mão ficam ao redor desse código gerado, principalmente para conectar a UI aos
serviços de firmware e para manter a simulação sem dependências de hardware.

### Pinos para teste de desempenho

| Sinal | Pino | Conector |
|---|---|---|
| `VSYNC_FREQ` | PC0 | CN1 pino 14 |
| `RENDER_TIME` | PC10 | CN1 pino 16 |
| `FRAME_RATE` | PC11 | CN1 pino 18 |
| `MCU_ACTIVE` | PC12 | CN1 pino 20 |

---

## English

This repository contains the demo firmware presented in the Embarcados webinar
**"EEZ Studio e IA acelerando o desenvolvimento de interfaces gráficas para
Embarcados"**, published on May 18, 2026.

The demo shows a practical workflow for turning an EEZ Studio graphical
interface into an LVGL application integrated with real firmware on the
**STM32U5G9J-DK2** kit. The project started from the official
[`lvgl/lv_port_stm32u5g9j-dk2`](https://github.com/lvgl/lv_port_stm32u5g9j-dk2)
port and evolved into a presentation demo with menus, system states, sounds,
themes, dynamic variables, and firmware service integration.

### Presentation Links

- Webinar article: [EEZ Studio e IA acelerando o desenvolvimento de interfaces gráficas para Embarcados](https://embarcados.com.br/webinar-eez-studio-e-ia-acelerando-o-desenvolvimento-de-interfaces-graficas-para-embarcados/)
- Embarcados website: [embarcados.com.br](https://embarcados.com.br/)
- YouTube recording: [Webinar on the Embarcados channel](https://www.youtube.com/watch?v=61cAq16ghrQ)

### Demo Goal

The goal is to demonstrate how **LVGL**, **EEZ Studio**, and AI-assisted
development can accelerate embedded graphical interface work while keeping a
clear path from prototype, to simulator, to real hardware.

The application demonstrates:

- visual screen authoring in EEZ Studio and export to LVGL;
- early validation in the EEZ Studio simulator;
- integration of generated UI code with FreeRTOS firmware;
- separation between generated code and handwritten application modules;
- use of the `EEZ_LVGL_SIMULATOR` macro to guard hardware dependencies;
- translatable menus, widgets, buttons, sliders, date/time screen, and alarm
  panel;
- integration with audio, RGB LED, backlight, RTC, and temperature services;
- review and adaptation of generated code before device integration.

### Hardware

| Item | Value |
|---|---|
| Board | STM32U5G9J-DK2 Discovery Kit |
| MCU | STM32U5G9ZJTxQ, Cortex-M33 |
| Flash | 4 MB internal |
| RAM | Approximately 3 MB |
| Display | 800 x 480 RGB565, GT911 capacitive touch |
| Audio | MAX98360 I2S amplifier over SAI1 |

### Tools

- STM32CubeIDE for build and debug;
- STM32CubeMX for peripheral configuration through `EMBARCADOS.ioc`;
- STM32CubeProgrammer for flashing;
- FreeRTOS 10.4.6 with CMSIS-RTOS v2;
- LVGL as the graphics library;
- EEZ Studio for screen authoring and UI code export.

### How to Build and Test

1. Clone the repository with recursive submodules, or initialize them after
   cloning:

   ```sh
   git clone --recursive <repository-url>
   git submodule update --init --recursive
   ```

2. Open `EMBARCADOS.ioc` in STM32CubeMX only if you need to change peripherals
   or regenerate HAL initialization.
3. Open the project in STM32CubeIDE.
4. Build the default debug configuration.
5. Flash the firmware using the built-in ST-LINK on the DK2 board.
6. To change the interface, open `EmbarcadosUI.eez-project` in EEZ Studio,
   modify screens, assets, variables, and actions in the EEZ project, then
   generate/export the code to `Application/ui/`.

### Docker Simulation in EEZ Studio

The EEZ project is configured to use Docker Desktop for the LVGL simulator
(`useDockerDesktop: true` in `EmbarcadosUI.eez-project`). This lets you validate
the interface on the desktop before building for the board, without HAL,
FreeRTOS, BSP, or STM32 drivers.

To run it:

1. Install and start Docker Desktop. Wait until the Docker engine is running.
2. Open `EmbarcadosUI.eez-project` in EEZ Studio.
3. In EEZ Studio, generate/export the UI if screens, variables, actions, images,
   or fonts changed.
4. Use the EEZ Studio run/simulate button, the play icon in the toolbar, to
   start the LVGL simulator. The first run can take longer because EEZ Studio
   may prepare or pull the Docker image used by the simulation environment.

During this run, the code is compiled with `EEZ_LVGL_SIMULATOR`. That macro
enables the stubs in `Application/ui/ui_hw_compat.h` for audio, backlight, and
RTC, and makes `Application/ui/ui.c` initialize the application glue that
normally runs inside the firmware LVGL task. As a result, buttons, menus, theme,
clock, and temperature values remain functional in the simulator.

There is no `docker compose` file or repository-local `Dockerfile` to run
manually; the intended flow is to open the project in EEZ Studio and let EEZ
Studio control Docker Desktop.

### Repository Layout

| Path | Purpose |
|---|---|
| `Core/` | CubeMX-generated HAL initialization |
| `Application/Core/` | Application code outside CubeMX generation |
| `Application/ui/` | EEZ Studio LVGL export and `app_*` / `ui_*` modules |
| `Services/` | FreeRTOS services for audio, LED, power, temperature, and time |
| `Drivers/` | HAL, BSP, and local drivers used by the demo |
| `Middlewares/` | FreeRTOS and CMSIS-RTOS2 wrapper |
| `DisplayUI/` | Source assets: images, audio, and fonts |
| `docs/` | Architecture documentation |
| `tools/` | Helper scripts |

### EEZ Studio Note

Files generated by EEZ Studio should be treated as generated artifacts. Changes
to screens, widgets, variables, actions, assets, fonts, or object names should
be made in `EmbarcadosUI.eez-project` and then generated/exported to
`Application/ui/`. Handwritten integration modules sit around that generated
code, mainly to connect the UI to firmware services and keep simulation free of
hardware-only dependencies.

### Performance Test Pins

| Signal | Pin | Connector |
|---|---|---|
| `VSYNC_FREQ` | PC0 | CN1 pin 14 |
| `RENDER_TIME` | PC10 | CN1 pin 16 |
| `FRAME_RATE` | PC11 | CN1 pin 18 |
| `MCU_ACTIVE` | PC12 | CN1 pin 20 |
