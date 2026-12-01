# ASCII Flora 3D

Aplicativo desktop interativo para Windows escrito em **C++17 puro (Win32 + GDI)**, sem dependências externas, que renderiza flores 3D procedurais em arte ASCII colorida com transições fluidas, partículas e controle livre de câmera.

## Recursos

- **12 opções de flores 3D:** Lírio, Rosa, Lótus, Girassol, Tulipa, Orquídea, Sakura, Margarida, Dália, Arranjo de Maria-sem-vergonha, Lavanda e Hibisco *(+ um easter egg escondido na interface)*.
- **Ultra leve e fluido:** renderização direta em pixel buffer (DIBSection) com fonte bitmap 5×7 embutida, executável final de ~150–250 KB e consumo mínimo de CPU/RAM a 60 FPS.
- **4 níveis de detalhe (`D`):** alterna dinamicamente entre `Baixo`, `Medio`, `Alto` e `Ultra` sem piscar durante a rotação.
- **Botânica completa (`F`):** caule, receptáculo, cálice e folhas ancoradas com crescimento sequencial (opcionalmente ocultáveis).
- **Transições contínuas:** troca suave entre flores via vórtice de partículas, crossfade de paletas de cor (`Brasa`, `Sakura`, `Ciano`, `Dourado`) e câmera com inércia.

## Controles

| Ação | Controle |
| :--- | :--- |
| Rotacionar em 3D | Arrastar com o botão esquerdo do mouse |
| Zoom | Scroll do mouse |
| Resetar câmera | Duplo clique na tela |
| Selecionar flor | Teclas `1`–`9`, `0`, `-`, `=` ou botões do painel |
| Pausar / Reproduzir abertura | `Espaço` |
| Reiniciar animação | `R` |
| Auto-rotação | `A` |
| Trocar paleta de cores | `C` |
| Alterar nível de detalhe | `D` |
| Mostrar / Ocultar caule e folhas | `F` |
| Ocultar / Mostrar interface | `H` |
| Sair | `Esc` |

## Como compilar no Windows

### Com MinGW-w64 (`g++`)

```bat
g++ -std=c++17 -O3 -s -mwindows ascii_flower.cpp -lgdi32 -luser32 -o AsciiFlora3D.exe
```

### Com Visual Studio (`cl`)

```bat
cl /std:c++17 /O2 /EHsc ascii_flower.cpp user32.lib gdi32.lib /Fe:AsciiFlora3D.exe /link /SUBSYSTEM:WINDOWS
```

## Estrutura do projeto

- `ascii_flower.cpp` — Código-fonte completo e autocontido do aplicativo.
- `README.md` — Documentação do projeto.
