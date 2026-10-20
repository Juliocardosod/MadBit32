# MadBit32 — Buddy motoqueiro, roqueiro e fã de anime para M5Cardputer

**MadBit32** é um firmware para o **M5Cardputer v1.0** (baseado na placa **Stamp-S3A / ESP32-S3**), projetado para transformar o dispositivo em um buddy autônomo, irônico e interativo, com estética de moto, rock e anime.

---

## 📸 1. Layout Visual & UI/UX

A interface foi projetada para otimizar o display IPS ST7789 de **240x135 pixels**:

*   **Tela principal:** sem menus ou atalhos visíveis; o buddy ocupa uma área ampliada (`144x96`), as frases aparecem centralizadas abaixo e os cantos superiores mostram temperatura com ícone de condição climática e o Wi-Fi quando conectado.
*   **Expressões:** 16 sprites pixel-art, em quatro grupos com quatro variações: ironia, música, barulho e curiosidade. A variação é sorteada sem repetir a última do mesmo grupo.
*   **Comportamento:** rotinas independentes reagem a eventos do dispositivo. A primeira mede o nível do som ambiente e troca a expressão entre silêncio e barulho.
*   **Idade do Buddy:** permanece jovem acima de 30% de bateria, ganha marcas entre 21–30%, envelhece mais entre 11–20% e vira esqueletinho até 10%. A fala muda ao entrar ou sair do estágio de esqueletinho.

---

## ⌨️ 2. Mapeamento de Teclas & Apps

O controle de navegação e disparo de aplicativos é feito exclusivamente via teclado do Cardputer:

| Tecla / Atalho | Módulo / Ação | Descrição |
| :--- | :--- | :--- |
| **Setas `↑` / `↓`** | Navegação | Move a seleção no menu. |
| **`ENTER`** | Abrir | Entra no menu ou abre a opção selecionada. |
| **Tecla `` ` ``** | Voltar | Usa a tecla que tem ESC na camada Fn, sem pressionar Fn. |
| **`;` / `,` / `.` / `/`** | Navegar | Usam as teclas que têm ↑ / ← / ↓ / → na camada Fn, sem pressionar Fn. |
| **`S`** / **`TAB`** | Status | Abre o painel de métricas do sistema. |
| **Setas `←` / `→`** | Configurações | Ajusta o brilho da tela. |

---

## 🛠️ 3. Arquitetura do Sistema & Dependências

*   **Framework:** Arduino / PlatformIO
*   **Placa Target:** `m5stack-stamps3` (ESP32-S3)
*   **Ecossistema Core:** `M5Cardputer` (com gerenciamento nativo de energia e periféricos).

### Apps nativos

Pomodoro Brutal, Oráculo do Rock e Afinador FFT são telas nativas do firmware Arduino e estão disponíveis no menu do Cardputer. O Pomodoro oferece ciclos de foco de 25 minutos e pausa de 5 minutos; o Oráculo sorteia respostas sem repetição imediata; o Afinador estima a nota e o desvio em cents usando o microfone integrado. Ao abrir o Afinador, a rotina de detecção de barulho pausa para liberar o microfone.

O menu oferece configuração de **Wi-Fi e rede**. A tela Wi-Fi busca redes próximas; ao selecionar uma rede protegida, o Buddy pede a senha, mostra os caracteres durante a digitação e aguarda a conexão por até 20 segundos. Após conectar, SSID e senha são salvos na memória NVS para reconexão depois de reiniciar ou perder o sinal. A senha não fica disponível como campo de configuração. Essa tela também configura a cidade, que por padrão é São Paulo, SP. A temperatura vem da Open-Meteo quando há Wi-Fi e atualiza a cada 15 minutos.

### Google Agenda

O Cardputer não recebe a senha Google. Um Web App protegido por chave, hospedado no Google Apps Script, lê os eventos do dia da agenda padrão. URL e chave ficam em `include/CalendarConfig.h`; ativação e intervalo podem ser alterados no menu **Google Agenda**. A tela **Eventos de hoje** lista os compromissos. Na tela principal, um sino aparece abaixo do Wi-Fi quando há eventos. Durante um evento com horário marcado, o título alterna com as frases do Buddy.

1. Crie um projeto em [script.google.com](https://script.google.com/) e cole `google_calendar/Code.gs` no editor.
2. Em **Project Settings > Script properties**, adicione `CALENDAR_DEVICE_KEY` com uma chave aleatória longa, somente letras e números. Guarde-a.
3. Execute `authorizeCalendar` no editor e aceite a permissão de leitura do Google Agenda.
4. Em **Deploy > New deployment > Web app**, selecione **Execute as me** e **Who has access: Anyone**. Implante e copie a URL terminada em `/exec`.
5. No arquivo `include/CalendarConfig.h`, cole a URL `/exec` em `GOOGLE_CALENDAR_ENDPOINT` e a chave em `GOOGLE_CALENDAR_KEY`. Atualize a implantação do Web App para publicar o novo código. No Cardputer, use **Menu > Google Agenda** para ativar ou desativar os avisos e escolher o intervalo de 1 a 60 minutos. Por padrão, a integração começa ativada.

A URL é pública, mas o endpoint só retorna eventos quando a chave confere. Trate essa chave como senha e regenere-a na propriedade do script se ela for exposta. O aviso cobre eventos com horário definido; eventos de dia inteiro não geram alerta.

### Diretorio do Projeto (`src/`)

```
src/
└── main.cpp                         # Loop, telas e leitura do teclado
include/
├── StateMachine.h                   # Estados e navegação da interface
├── KeyboardControls.h               # Compatibilidade entre mapas de teclas M5
├── routines/
│   ├── Routine.h                    # Contrato e eventos das rotinas
│   ├── RoutineManager.h             # Registro e atualização sem alocação dinâmica
│   ├── SoundLevelClassifier.h       # Limiares, histerese e debounce do som
│   └── AmbientNoiseRoutine.h        # Leitura local do microfone
└── personality/
    ├── Bitmaps.h                    # Sprites XBitmap do buddy
    ├── FaceSelector.h               # Sorteio de variações por reação
    ├── PhraseSelector.h              # Falas irônicas por reação, sem repetir em sequência
    └── BatteryAge.h                 # Estágios de idade ligados à bateria
```

As reações trocam a expressão sem substituir a fala a cada evento. Cada frase fica visível por 5 segundos; a próxima aparece após um intervalo aleatório de 45 segundos a 2 minutos, sem repetir a última frase do mesmo grupo. O banco inclui falas para ironia, música, barulho, silêncio, curiosidade e estágio de esqueletinho, com referências originais a Ozzy, Dio e Black Sabbath.

A rotina de som usa o microfone integrado, sem rede e sem salvar gravações. Ela compara o nível RMS de blocos curtos com limiares de silêncio e barulho; duas leituras consecutivas confirmam uma mudança para evitar oscilações. Os limiares iniciais são referências e podem precisar de ajuste conforme o ambiente e a unidade.

O envelhecimento usa o percentual de bateria e consulta a leitura a cada 15 segundos. Os limites ficam centralizados em `include/personality/BatteryAge.h` para ajuste posterior.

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

- [ ] Adicionar busca de redes Wi-Fi e Scanner BLE.
- [x] Detectar silêncio/barulho pelo microfone e acionar reações locais.
- [ ] Implementar os dois modos de operação do buddy.
- [x] Implementar Pomodoro Brutal, Oráculo do Rock e Afinador FFT como apps nativos do firmware Cardputer.
