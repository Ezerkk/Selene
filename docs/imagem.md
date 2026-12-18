# Imagem no Selene

Guia dos ajustes de imagem e do que fazer com cada problema que aparece no stream.

## Onde ficam

- **Configurações → Ajustes de imagem:** Dithering, Melhorar resoluções baixas (FSR1), Nitidez RCAS,
  **Redução de imagem** e **Faixa de cor**.
- **Menu do jogo → Opções:** os mesmos, menos a Faixa de cor (ela só vale na próxima conexão).

## Redução de imagem

Usada quando o stream é **maior que a tela**: 1080p no portátil (tela 720p) ou 1440p no dock.
Com stream do tamanho da tela (720p no portátil, 1080p no dock) ela não faz nada e não custa nada.

| Opção | O que faz |
|---|---|
| **Bilinear** | O jeito de sempre: rápido, mas pula detalhes e deixa bordas finas cintilando. |
| **Suave** | Cada ponto da tela é a média exata da área do stream que ele cobre. Tira a cintilação; fica um pouco macio. |
| **Nítida** (padrão) | Filtro Catmull-Rom ajustado para redução. Tira a cintilação e mantém mais nitidez; pode deixar um contorno leve em bordas fortes. |

A **Nitidez RCAS** roda depois da redução: com a **Suave**, ela devolve a nitidez sem trazer a
cintilação de volta. Vem desligada em instalações novas. A troca no menu do jogo vale na hora.

## Faixa de cor

- **Limitada** (padrão): o PC manda cor de 16 a 235, como sempre foi.
- **Completa**: o PC manda cor de 0 a 255, com pretos mais pretos e mais detalhe nas sombras.

Vale na **próxima conexão**. Se com **Completa** os pretos ficarem acinzentados ou a imagem
parecer lavada, o seu PC não aceitou o pedido: volte para **Limitada**.

## Blocos de compressão em movimento

Isso vem da compressão do vídeo no PC, não de um filtro do Switch:

- Use **HEVC** (Configurações → codec) no lugar de H.264: menos blocos no mesmo bitrate.
- Suba o **bitrate** até onde o seu Wi-Fi aguenta. Se a perda na rede subir no benchmark, volte um
  pouco.
- **720p × 1080p no portátil:** 720p tem menos blocos no mesmo bitrate (são 2,25× menos pixels),
  mas fica mais macio; 1080p com **Suave** ou **Nítida** fica mais nítido, com mais blocos se o
  bitrate for baixo.

## Lag

Fica para os próximos marcos do Selene: opções de rede para o Wi-Fi do Switch e uma fila de
quadros de baixa latência.

## Como comparar

Rode o [benchmark](benchmark.md) de 60 s com cada opção, na mesma cena e sem overclock:

- **`gpu_render_ms`** mostra quanto a GPU leva para desenhar cada quadro, filtros incluídos.
  A diferença entre duas rodadas é o custo do filtro.
- O **FPS mostrado** não deve cair.
- O arquivo grava quais ajustes de imagem estavam ligados (bloco `image`).
