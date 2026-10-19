# MadBit32 — Cyberpunk Companion Firmware for M5Cardputer

**MadBit32** é um firmware para o **M5Cardputer v1.0** (baseado na placa **Stamp-S3A / ESP32-S3**), projetado para transformar o dispositivo em um "Buddy" autônomo, sarcástico e interativo, combinando arte visual estilo pixel-art, síntese de áudio, injeção de texto via Bluetooth (GhostTyper) e navegação direta via teclado mecânico.

---

## 📸 1. Layout Visual & UI/UX

A interface foi projetada para otimizar o display IPS ST7789 de **240x135 pixels**:

*   **Layout Centralizado (Tela Principal):**
    *   **Avatar Pixel Art (64x64):** Posicionado no topo centro (`X=88`, `Y=22`).
    *   **Título do Sistema:** Topo superior esquerdo (`X=15`, `Y=10`).
    *   **Caixa de Balão/Status:** Ocupa a faixa inferior (`X=10`, `Y=90`, largura `220`, altura `35`), garantindo legendas e falas de linha única ou mensagens concisas sem sobrepor o avatar.
*   **Comportamento:** Sem showrooms ou trocas automáticas indesejadas. A interface permanece estável aguardando interações via hardware.

---

## ⌨️ 2. Mapeamento de Teclas & Apps

O controle de navegação e disparo de aplicativos é feito exclusivamente via teclado do Cardputer:

| Tecla / Atalho | Módulo / Ação | Descrição |
| :--- | :--- | :--- |
| **`G`** | **GhostTyper (BLE)** | Dispara injeção fantasma de texto via Bluetooth HID. |
| **`R`** | **Audio Riffs** | Toca um riff de rock/efeito retro através do buzzer interno. |
| **`S`** / **`TAB`** | **System Status** | Alterna entre a Tela Principal e o painel de métricas do sistema. |
| **`ENTER`** | **Quick Action** | Dispara uma interação aleatória de voz/som sarcástico. |
| **`SPACE`** | **Home Reset** | Retorna a interface imediatamente para o modo `ONLINE`. |

---

## 🛠️ 3. Arquitetura do Sistema & Dependências

*   **Framework:** Arduino / PlatformIO
*   **Placa Target:** `m5stack-stamps3` (ESP32-S3)
*   **Ecossistema Core:** `M5Cardputer` (com gerenciamento nativo de energia e periféricos).

### Diretorio do Projeto (`src/`)

```
src/
├── main.cpp                  # Loop principal, gerenciamento de estado e leitura do teclado
├── StateMachine.h / .cpp    # Controlador de estados da interface (TELA_PRINCIPAL, TELA_STATUS, etc.)
├── GhostTyper.h / .cpp      # Módulo BLE HID Keyboard para automação/injeção de keystrokes
├── AudioRiffs.h / .cpp      # Gerenciador de Riffs e síntese de áudio para o buzzer
└── personality/
    ├── Bitmaps.h             # Matrizes XBitmap 64x64 do avatar MadBit32
    └── PersonalityConfig.h   # Frases sarcásticas, personas e constantes globais
```

---

## ⚠️ 4. Regras Críticas de Hardware (Para Devs e IAs)

Para evitar os conhecidos problemas de **bootloop**, **ecrã piscando** ou **deadlock de barramento SPI/I2S**, siga rigorosamente os princípios abaixo:

1.  **Inicialização de Energia:**
    *   Sempre utilize `M5Cardputer.begin(cfg, true);` no `setup()`. O segundo parâmetro habilita o controle unificado de energia e evita resets no Stamp-S3.
2.  **Uso do Buzzer / Áudio:**
    *   **NUNCA** faça chamadas `pinMode(BUZZER_PIN, OUTPUT)` diretamente em pinos compartilhados (`G43`/`G44`). O acesso direto aos pinos digitais do buzzer causa travamentos no barramento compartilhado do teclado/I2S. Use os manipuladores da biblioteca M5.
3.  **Biblioteca de Vídeo:**
    *   Use **apenas** `M5Cardputer.Display` (Driver nativo `M5GFX`). Mantenha a biblioteca `TFT_eSPI` fora do projeto para evitar conflitos de inicialização do ST7789.
4.  **Tratamento de Teclado:**
    *   Sempre filtre a leitura do teclado com `M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()`. Ler `isPressed()` de forma contínua sem verificar `isChange()` causará reincidências contínuas e execução infinita de comandos.

---

## 🚀 5. Compilação e Flash

1. Abra o projeto no **VS Code** com a extensão **PlatformIO**.
2. Conecte o M5Cardputer via cabo USB-C.
3. Execute o upload:
   ```bash
   pio run --target upload
   ```
4. Abra o monitor serial (115200 baud) para depuração:
   ```bash
   pio device monitor
   ```

---

## 🔮 6. Roadmap / Próximos Passos

- [ ] Implementar menu interativo de seleção de redes Wi-Fi / Scanner BLE.
- [ ] Criar novos estados para o avatar no `Bitmaps.h` (ex: piscando, furioso, pensando).
- [ ] Adicionar suporte a armazenamento de payloads no cartão MicroSD.