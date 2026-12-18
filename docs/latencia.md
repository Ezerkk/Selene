# Latência e travadinhas no Selene

O Selene guarda alguns quadros do vídeo numa fila antes de mostrar. A fila esconde os atrasos do Wi-Fi,
mas cada quadro guardado faz a imagem chegar uns 17 ms mais tarde (a 60 fps).

## Opção Latência

Fica em **Configurações → Configurações de stream** e no **menu do jogo**, em Opções. No menu do jogo a
troca vale na hora, então dá para comparar jogando.

| Nível | Quadros de reserva | Para quem |
|---|---|---|
| **Estável** (padrão) | 2 | Qualquer rede; é o que menos trava |
| **Equilibrada** | 1 | Wi-Fi bom, quer resposta mais rápida |
| **Baixa** | 0 | Wi-Fi muito bom ou cabo; qualquer atraso da rede aparece na tela |

Comece no Estável e desça um nível por vez. Se a imagem começar a dar travadinhas, volte um nível.
A aba **Desempenho** mostra o tempo da chegada até o desenho em cada nível ([benchmark](benchmark.md)).

## Tamanho do pacote

Também nas Configurações, e vale na próxima conexão. O padrão é 1392. Se o benchmark mostrar **perda na
rede**, teste 1200 e depois 1024. Sem perda, deixe no padrão: pacotes menores só aumentam o trabalho da
rede. Fora da rede local o tamanho é escolhido sozinho.

## O que fica fora do Selene

- **PC:** o jogo precisa manter o mesmo FPS do stream. Se o PC cai de 60, o Switch repete quadros.
- **Sunshine/Apollo:** deixe a criptografia na rede local desligada (é o padrão). Ela dá mais trabalho
  ao Switch.
- **Rede:** Wi-Fi de 5 GHz, perto do roteador, e o PC ligado por cabo.
- **TV:** no dock, ligue o **modo jogo** da TV. Sem ele, muitas TVs atrasam a imagem bem mais que a fila
  do Selene.
