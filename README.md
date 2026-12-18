<p align="center">
  <img width="300" src="resources/img/selene_logo.png" alt="Selene" />
</p>

# Selene

**Selene** é um cliente de game streaming para **Nintendo Switch 1** (Horizon OS nativo,
homebrew `.nro`), focado em **imagem bonita e sem lag** mesmo com o Wi-Fi limitado do Switch.
É um fork do [Moonlight-Switch](https://github.com/XITRIX/Moonlight-Switch) de XITRIX e
funciona com [Apollo](https://github.com/ClassicOldSong/Apollo) e
[Sunshine](https://github.com/LizardByte/Sunshine).

Criado por [Ezerkk](https://github.com/Ezerkk).

*[English summary below.](#english)*

> [!NOTE]
> **Em desenvolvimento.** Já tem o benchmark embutido, o teclado na tela **ABNT2**
> (compacto e completo), os filtros de imagem e as opções de latência e de rede; a próxima etapa
> é a integração com o Apollo.

## Já no Selene

- **Benchmark de 60 s** na aba **Desempenho** do menu do jogo: FPS, perda na rede, ping, sinal Wi-Fi,
  tempos de recepção/decodificação/desenho e os clocks do console, salvos em
  `sdmc:/switch/Selene/benchmarks/` para comparar ajustes. Veja [docs/benchmark.md](docs/benchmark.md).
- **Teclado ABNT2** na tela, compacto e completo, com `Ç`, acentos e AltGr. O Windows do PC
  precisa usar o teclado Português (Brasil ABNT2). Veja [docs/teclado.md](docs/teclado.md).
- **Redução de imagem** (Bilinear / Suave / Nítida) para stream maior que a tela, como 1080p no
  portátil, e **faixa de cor completa**. Veja [docs/imagem.md](docs/imagem.md).
- **Latência** em três níveis, com troca no meio do jogo, menos quadros pulados e **tamanho do pacote**
  configurável para Wi-Fi com perda. Veja [docs/latencia.md](docs/latencia.md).

## O que vem por aí

- **Integração com o Apollo:** display virtual na resolução do Switch, área de transferência e
  comandos do servidor.
- **Presets** para portátil, dock no Wi-Fi e dock no cabo, e um guia de configuração em pt-BR.

## Instalação

1. Baixe o `Selene.nro` mais recente em [Releases](https://github.com/Ezerkk/Selene/releases).
2. Coloque em `sdmc:/switch/Selene/Selene.nro`.
3. Abra o hbmenu por **Title Redirection** (segurando **R** ao abrir um jogo) para ter RAM cheia.
4. Abra o Selene.

O Selene guarda hosts e configurações em `sdmc:/switch/Selene/`, separado do Moonlight-Switch:
os dois podem ficar instalados juntos.

## Overclock

O Selene **não** faz overclock. Se você usa sys-clk ou similar, é por sua conta e risco.

> [!WARNING]
> Overclock é por sua conta e risco. O Selene não se responsabiliza por aquecimento ou danos
> ao console, inclusive por falta de limpeza ou manutenção do aparelho.

## Créditos

O Selene só existe graças a estes projetos e pessoas:

- [XITRIX](https://github.com/XITRIX) e contribuidores — [Moonlight-Switch](https://github.com/XITRIX/Moonlight-Switch), a base deste projeto
- [Moonlight](https://github.com/moonlight-stream) — Cameron Gutman, Diego Waxemberg, Aaron Neyer, Andrew Hennessy
- [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c) — moonlight-stream
- [ClassicOldSong](https://github.com/ClassicOldSong) — [Artemis](https://github.com/ClassicOldSong/moonlight-android) e [Apollo](https://github.com/ClassicOldSong/Apollo)
- [antoinebou12](https://github.com/antoinebou12) e contribuidores — [Artemis-Switch](https://github.com/antoinebou12/Artemis-Switch)
- natinusala, xfangfang e XITRIX — [borealis](https://github.com/XITRIX/borealis)
- fincs — [deko3d](https://github.com/devkitPro/deko3d)
- [devkitPro](https://devkitpro.org) e [libnx](https://github.com/switchbrew/libnx)
- [FFmpeg](https://ffmpeg.org)

O README original do Moonlight-Switch está em [docs/README-Moonlight-Switch.md](docs/README-Moonlight-Switch.md).

## Licença

[GPLv3](LICENSE), a mesma do Moonlight-Switch. O código-fonte de cada release fica neste repositório.

---

## English

**Selene** is a game streaming client for the **Nintendo Switch 1** (native Horizon OS, homebrew
`.nro`), focused on a sharp, lag-free picture over the Switch's limited Wi-Fi. It is a fork of
[Moonlight-Switch](https://github.com/XITRIX/Moonlight-Switch) by XITRIX, made by
[Ezerkk](https://github.com/Ezerkk), and works with Apollo and Sunshine hosts.

It is **in development**. Already in: its own name and data folder (`sdmc:/switch/Selene/`), a
60 s in-stream benchmark with JSON/CSV export, and a Brazilian ABNT2 on-screen keyboard (compact
and full-size; the host PC must use the Windows "Portuguese (Brazil ABNT2)" keyboard), and image
options: Smooth / Sharp downscaling for streams larger than the screen (1080p in handheld) and full
color range, plus latency levels that change while streaming and a packet size option for Wi-Fi with
packet loss. Planned: Apollo virtual display integration and presets.

Install `Selene.nro` from [Releases](https://github.com/Ezerkk/Selene/releases) to
`sdmc:/switch/Selene/Selene.nro` and launch hbmenu through Title Redirection.

Selene does not overclock your console. Overclocking is at your own risk; Selene is not responsible
for overheating or damage.

See [Créditos](#créditos) for credits. Licensed under [GPLv3](LICENSE).
