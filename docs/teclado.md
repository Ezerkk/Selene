# Teclado ABNT2 do Selene

O teclado na tela do Selene tem o layout **Português (ABNT2)**, nos modos **compacto** e
**completo**, com `Ç`, acentos e os símbolos do AltGr.

## Como funciona

O Selene manda para o PC a **posição** de cada tecla, como um teclado físico. Quem decide qual
caractere sai é o **Windows do PC**. Por isso o PC precisa estar com o teclado
**Português (Brasil ABNT2)**: aí a tecla ao lado do L vira `Ç`, o `´` vira acento etc.

## 1. Deixe o Windows do PC em ABNT2

1. No PC, abra **Configurações → Hora e idioma → Idioma e região**.
2. Em **Português (Brasil)**, clique em **⋯ → Opções de idioma**.
3. Em **Teclados**, adicione **Português (Brasil ABNT2)** (se ainda não estiver lá) e use esse.
   Se você tem outros teclados instalados, o `Win + Espaço` alterna entre eles.

Se o seu teclado físico do PC já é ABNT2 e digita `Ç` certinho, provavelmente já está tudo certo.

## 2. Escolha o layout no Selene

- **Configurações → Teclado → Layout do teclado → Português (ABNT2)**, ou
- durante o jogo, no teclado **completo**, pelo botão do globo (canto de baixo, à esquerda).

Com o Selene em português, o ABNT2 já vem escolhido. A escolha fica salva.
O **Tipo de teclado** (compacto ou completo) e **Vibrar ao digitar** (ligado por padrão) ficam
na mesma seção; **Vibrar ao digitar** também aparece no menu do jogo, na aba de opções.

## Compacto

```
 Q  W  E  R  T  Y  U  I  O  P  ´
 A  S  D  F  G  H  J  K  L  Ç  ~
 ⇧  Z  X  C  V  B  N  M  ,  .  ⌫
 123   Win   [   espaço   ]   Ctrl   Enter
```

- **123** abre números, F1–F12 e símbolos (`' " ¨ / ? \ | ; : [ ] { } - _ = +`).
- Na página **123**, a tecla **AltGr** (a última da linha de baixo) mostra os símbolos do AltGr
  (`¹ ² ³ £ ¢ ¬ §`).

## Completo

Igual a um teclado ABNT2 de verdade, incluindo a tecla `\ |` à esquerda do Z e a `/ ?` ao lado
do Shift direito. O botão do globo troca o idioma ali mesmo.

## Acentos

São **acentos mortos**, como no PC: aperte o acento e depois a letra.

| Para | Aperte |
|---|---|
| á é í ó ú | `´` e depois a letra |
| à | Shift + `´` (vira `` ` ``) e depois `a` |
| ã õ | `~` e depois a letra |
| â ê ô | Shift + `~` (vira `^`) e depois a letra |
| ü | Shift + `6` (vira `¨`) e depois `u` |
| o acento sozinho | o acento e depois **espaço** |

## AltGr (teclado completo)

Ligue o **AltGr** (linha de baixo). As teclas passam a mostrar o símbolo do AltGr; aperte a tecla
e desligue o AltGr de novo.

| Tecla | AltGr |
|---|---|
| 1 2 3 4 5 6 | ¹ ² ³ £ ¢ ¬ |
| = | § |
| Q W E | / ? ° |
| [ ] | ª º |
| C | ₢ (o rótulo na tela mostra `Cr$`) |
| / ? | ° |

Ao trocar de página (letras ↔ 123) ou de layout, o AltGr é desligado sozinho, para não ficar
"apertado" no PC.

## Limitações

- Testado com o **Apollo** em **Windows**. Linux e macOS no PC dependem do layout de teclado
  configurado lá.
- O teclado **USB** ligado ao Switch não usa este layout.
- Os outros idiomas do teclado (English, Русский, Français, Deutsch, Español, 한국어) continuam
  como no Moonlight-Switch.
