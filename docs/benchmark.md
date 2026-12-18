# Benchmark do Selene

O Selene mede o stream durante o jogo por 60 segundos e salva o resultado no cartão SD, para
comparar ajustes (resolução, bitrate, codec, rede 2,4/5 GHz, portátil ou dock).

## Como rodar

1. Comece o stream e entre na cena que você quer medir. Use sempre a mesma cena para comparar.
2. Abra o menu do jogo e vá na aba **Desempenho**.
3. Toque em **Iniciar benchmark (60 s)**. O menu fecha sozinho.
4. Jogue normalmente. No canto da tela aparece `Benchmark: 23/60 s`.
   - Só conta o tempo com o jogo na tela: abrir o menu ou ir para o HOME pausa a contagem.
   - Sair do stream no meio, ou o stream reconectar (queda de conexão, trocar entre dock e portátil),
     cancela o benchmark com um aviso e nada é salvo.
5. Depois de 60 s aparece "Benchmark salvo". O resultado fica na aba **Desempenho**.

## Onde ficam os arquivos

`sdmc:/switch/Selene/benchmarks/`

- `selene-AAAAMMDD-HHMMSS.json`: todos os detalhes de uma execução.
- `benchmarks.csv`: uma linha por execução, para comparar tudo numa planilha.

Os arquivos não guardam nome do PC, endereço de rede nem nome do jogo.

Desde a v0.3.0 os arquivos também guardam os **ajustes de imagem** ligados no começo do teste
(bloco `image` no JSON; colunas `downscale`, `upscaling`, `rcas`, `rcas_strength`, `dithering`,
`dithering_strength` e `color_range` no fim do CSV) e o tempo de GPU (`gpu_render_ms_mean` e
`gpu_render_ms_p99` no CSV). Um `benchmarks.csv` de versão anterior, com outras colunas, é
renomeado para `benchmarks-schema1.csv` ou `benchmarks-schema2.csv` (nada se perde) e um novo começa.

Desde a v0.4.0 (`schema` 3) os arquivos também guardam o nível de **Latência** escolhido no começo do
teste (`latency_mode`: `stable`, `balanced` ou `low`), o tempo da chegada até o desenho
(`frame_latency_ms`) e os quadros repetidos (`queue_repeated_frames`).

**Ao comparar com arquivos antigos:** até a v0.3.0, o FPS do PC, o recebido e o decodificado saíam
cerca de 2 acima do real. Num stream perto de 60 fps (de 54 a 61, ou até 48 quando o FPS cai no meio),
`queue_underflows` agora só conta quando a imagem para por 2 quadros ou mais (antes, qualquer fila vazia
contava), e isso também entra na nota. Com o stream parado por mais de 1 segundo, esses três FPS contam como 0.

## Como comparar

- **Google Planilhas:** Arquivo → Importar → envie o `benchmarks.csv`.
- **Excel:** Dados → De Texto/CSV → escolha o arquivo → delimitador **vírgula**.
- Ou mande os arquivos para o agente (Claude/Antigravity) comparar.

## O que cada número quer dizer

| Campo | O que é | Melhor quando |
|---|---|---|
| Nota de estabilidade | Resumo de 0 a 100 (FPS, perda, tempos e fila) | mais alto |
| FPS mostrado (média / pior 1%) | Quadros que chegaram à tela | perto do FPS do stream |
| FPS do PC | Quadros que o PC enviou | perto do FPS do stream; se for menor, o gargalo está no PC |
| Perda na rede | Quadros perdidos no Wi-Fi | perto de 0% |
| Recepção, decodificação, desenho (P99) | Tempo de cada etapa nos piores 1% dos momentos | mais baixo |
| Chegada até o desenho (média / P99) | Do primeiro pacote do quadro chegar até o Switch desenhar o quadro; inclui a espera na fila. Não inclui o PC, o caminho na rede nem a tela | mais baixo |
| Quadros repetidos (`queue_repeated_frames`, só no arquivo) | Vezes em que a tela mostrou o mesmo quadro de novo. É normal quando o PC manda menos de 60 por segundo, e não tira nota | mais baixo |
| Ping | Ida e volta até o PC | mais baixo e estável |
| Sinal Wi-Fi | Barras de 0 a 3 (o pior momento) | 3 |
| Tempo de GPU (`gpu_render_ms`) | Quanto a GPU leva para desenhar cada quadro do vídeo, filtros incluídos | mais baixo; compare com e sem um filtro para ver o custo dele |
| CPU / GPU / Memória | Clocks no fim do teste (só leitura) | servem para separar testes com e sem overclock |

## Regras para um teste justo

- Use **overclock desligado** nos testes que vão decidir os padrões do Selene. Testes com
  overclock valem, mas ficam marcados pelos clocks no arquivo.
- Deixe a **janela de debug desligada** (Configurações → Mostrar janela de debug): ela grava log no
  cartão SD e pesa no resultado. A aba avisa quando ela está ligada.
- Mesmo jogo, mesma cena, mesma distância do roteador.
- Não troque o nível de Latência no meio do teste: o arquivo guarda o nível do começo.
